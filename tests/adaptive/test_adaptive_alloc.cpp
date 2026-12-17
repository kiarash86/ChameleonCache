// Memory behaviour of AdaptiveCache::get, measured by replacing the global operator new.
// For every allocation that a GET (the one that asks for an evaluation) performs, exactly
// that allocation fails (std::bad_alloc). Then we check that
//   * if get() throws, the cache is exactly as before (all or nothing) and the same GET
//     works afterwards;
//   * if get() does not throw, it gave the right answer, and the evaluation was either
//     done completely or skipped completely (not counted, policy not changed);
//   * nothing leaked.
#include "helpers/check.hpp"
#include "cham/adaptive/adaptive_cache.hpp"

#include <cstdlib>
#include <new>
#include <string>
#include <vector>

namespace
{
long g_countdown=-1;            // < 0 : disarmed, otherwise throw when it reaches 0
std::size_t g_news=0;
std::size_t g_deletes=0;
}

void *operator new(std::size_t size)
{
    if(g_countdown>=0)
    {
        if(g_countdown==0)
        {
            g_countdown=-1;
            throw std::bad_alloc();
        }
        --g_countdown;
    }

    if(void *p=std::malloc(size==0?1:size))
    {
        ++g_news;
        return p;
    }

    throw std::bad_alloc();
}

void operator delete(void *p) noexcept
{
    if(p)
        ++g_deletes;
    std::free(p);
}

void operator delete(void *p,std::size_t) noexcept
{
    operator delete(p);
}

using namespace std;
using cham::adaptive::AdaptiveCache;
using cham::adaptive::AdaptiveConfig;
using cham::core::CacheStats;
using cham::core::Entry;
using cham::core::PolicyType;

//////////////////////////////////////////////////////////
// a string that never fits the small string buffer, so every copy allocates
static string longStr(const string &s)
{
    return s+string(40,'#');
}

//////////////////////////////////////////////////////////
// capacity 2, W=6, E=6, FIFO at the start. The window 1 2 1 3 1 2 makes LRU win,
// so the 6th GET evaluates and switches the policy (the most allocations).
static AdaptiveConfig config()
{
    AdaptiveConfig c;

    c.windowSize=6;
    c.interval=6;
    c.initialPolicy=PolicyType::FIFO;

    return c;
}

//////////////////////////////////////////////////////////
// everything the caller can see
struct Picture
{
    CacheStats stats;
    vector<Entry> entries;
    PolicyType active;
    uint64_t gets;
    uint64_t evaluations;
    uint64_t switches;
};

static Picture look(const AdaptiveCache &c)
{
    Picture p;

    p.stats=c.stats();
    p.entries=c.snapshot();
    p.active=c.activePolicy();
    p.gets=c.gets();
    p.evaluations=c.evaluations();
    p.switches=c.switches();

    return p;
}

static bool sameEntries(const vector<Entry> &a,const vector<Entry> &b)
{
    size_t i;

    if(a.size()!=b.size())
        return false;

    for(i=0;i<a.size();i++)
        if(a[i].key!=b[i].key || a[i].value!=b[i].value)
            return false;

    return true;
}

static bool sameCounters(const Picture &a,const Picture &b)
{
    return a.stats.hits==b.stats.hits && a.stats.misses==b.stats.misses &&
           a.stats.evictions==b.stats.evictions && a.active==b.active &&
           a.gets==b.gets && a.evaluations==b.evaluations && a.switches==b.switches;
}

//////////////////////////////////////////////////////////
// cache with keys 1 and 2 stored and the first five GETs of the window done
static void prepare(AdaptiveCache &c)
{
    const int keys[5]={1,2,1,3,1};
    int i;

    c.put(longStr("k1"),longStr("v1"));
    c.put(longStr("k2"),longStr("v2"));

    for(i=0;i<5;i++)
        c.get(longStr("k"+to_string(keys[i])));
}

//////////////////////////////////////////////////////////
// runs every failure position of the GET that asks for the evaluation
static void run(const string &last,int &thrown,int &skipped,int &done)
{
    Picture clean;
    int n;

    {
        // reference : the same steps without any failure
        AdaptiveCache c(2,config());
        optional<string> value;

        prepare(c);
        value=c.get(last);

        CHECK(value.has_value());
        CHECK(c.evaluations()==1);
        CHECK(c.switches()==1);
        CHECK(c.activePolicy()==PolicyType::LRU);
        clean=look(c);
    }

    for(n=0;n<1000;n++)
    {
        AdaptiveCache c(2,config());
        Picture before;
        optional<string> value;
        bool failed=false;

        prepare(c);
        before=look(c);

        g_countdown=n;
        try
        {
            value=c.get(last);
        }
        catch(const bad_alloc &)
        {
            failed=true;
        }
        const bool stillArmed=(g_countdown>=0);
        g_countdown=-1;

        if(stillArmed)                  // the GET needs fewer than n allocations : none failed
            CHECK(!failed);

        if(failed)
        {
            // all or nothing : exactly as before
            Picture after=look(c);

            CHECK(sameCounters(before,after));
            CHECK(sameEntries(before.entries,after.entries));
            thrown++;

            // and the same GET now works like in the reference
            value=c.get(last);
            CHECK(value.has_value());
            CHECK(sameCounters(clean,look(c)));
            CHECK(sameEntries(clean.entries,look(c).entries));
        }
        else
        {
            // the GET worked
            Picture after=look(c);

            CHECK(value.has_value());
            CHECK(after.gets==clean.gets);
            CHECK(after.stats.hits==clean.stats.hits);
            CHECK(after.stats.misses==clean.stats.misses);
            CHECK(sameEntries(clean.entries,after.entries));

            if(after.evaluations==before.evaluations)
            {
                // evaluation skipped as a whole : nothing counted, nothing changed
                CHECK(after.switches==before.switches);
                CHECK(after.active==before.active);
                CHECK(!c.lastEvaluation().has_value());
                skipped++;
            }
            else
            {
                // evaluation done as a whole : same as the reference
                CHECK(sameCounters(clean,after));
                CHECK(c.lastEvaluation().has_value());
                CHECK(c.lastEvaluation()->winner==PolicyType::LRU);
                done++;
            }
        }

        if(stillArmed)                  // this was the last round : every allocation was tried
            break;
    }
}

//////////////////////////////////////////////////////////
int main()
{
    const string last=longStr("k2");
    int thrown=0;
    int skipped=0;
    int done=0;

    const size_t newsBefore=g_news;
    const size_t deletesBefore=g_deletes;

    run(last,thrown,skipped,done);

    // each situation really happened, so the checks above were not empty
    CHECK(thrown>0);
    CHECK(skipped>0);
    CHECK(done>0);

    // everything allocated was freed (no leak, also after the failed operations)
    CHECK(g_news-newsBefore==g_deletes-deletesBefore);

    return 0;
}
