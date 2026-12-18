// tests of AdaptiveCache (window, evaluation time, switch, statistics)
#include "helpers/check.hpp"
#include "cham/adaptive/adaptive_cache.hpp"
#include "cham/core/cache_factory.hpp"

#include <cstdint>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;
using cham::adaptive::AdaptiveCache;
using cham::adaptive::AdaptiveConfig;
using cham::adaptive::EvaluationResult;
using cham::core::CacheFactory;
using cham::core::CacheStats;
using cham::core::ICache;
using cham::core::PolicyType;

//////////////////////////////////////////////////////////
static AdaptiveConfig makeConfig(size_t w,size_t e,PolicyType first=PolicyType::FIFO)
{
    AdaptiveConfig c;

    c.windowSize=w;
    c.interval=e;
    c.initialPolicy=first;

    return c;
}

//////////////////////////////////////////////////////////
// keys in snapshot order, newest first (the last one is the next victim)
static string keysOf(const ICache &c)
{
    string s;
    vector<cham::core::Entry> all;
    size_t i;

    all=c.snapshot();
    for(i=0;i<all.size();i++)
        s+=all[i].key;

    return s;
}

//////////////////////////////////////////////////////////
int main()
{
    int i;

    // start values
    {
        AdaptiveCache cache(3);

        CHECK(cache.policy()==PolicyType::ADAPTIVE);
        CHECK(cache.activePolicy()==PolicyType::FIFO);
        CHECK(cache.config().windowSize==100);
        CHECK(cache.config().interval==25);
        CHECK(cache.capacity()==3);


        CHECK(cache.empty());
        CHECK(!cache.stats().hitRate().has_value());     // N/A before the first GET
        CHECK(cache.switches()==0);
        CHECK(cache.evaluations()==0);
        CHECK(!cache.lastEvaluation().has_value());
    }

    //////////////////////////////////////////////////////
    // wrong arguments
    {
        CHECK_THROWS(AdaptiveCache(0),invalid_argument);
        CHECK_THROWS(AdaptiveCache(2,makeConfig(0,5)),invalid_argument);
        CHECK_THROWS(AdaptiveCache(2,makeConfig(5,0)),invalid_argument);
        CHECK_THROWS(AdaptiveCache(2,makeConfig(5,5,PolicyType::ADAPTIVE)),invalid_argument);
        CHECK_THROWS(AdaptiveCache(2,makeConfig(5,5,PolicyType::LFU)),invalid_argument);
    }

    //////////////////////////////////////////////////////
    // a wrong config is reported with its own message (it is checked before anything is built)
    {
        string message;

        try { AdaptiveCache cache(2,makeConfig(0,5)); }
        catch(const invalid_argument &e) { message=e.what(); }
        CHECK(message.find("window size")!=string::npos);

        message.clear();
        try { AdaptiveCache cache(2,makeConfig(5,0)); }
        catch(const invalid_argument &e) { message=e.what(); }
        CHECK(message.find("interval")!=string::npos);

        message.clear();
        try { AdaptiveCache cache(2,makeConfig(5,5,PolicyType::ADAPTIVE)); }
        catch(const invalid_argument &e) { message=e.what(); }
        CHECK(message.find("FIFO or LRU")!=string::npos);
    }

    ////////////////////////////////////////////////////////
    // first evaluation exactly at GET number W, the next ones every E
    {
        AdaptiveCache cache(2,makeConfig(4,2));

        for(i=1;i<=3;i++)
            cache.get("k"+to_string(i));
        CHECK(cache.evaluations()==0);          // GET 3 : too early

        cache.get("k4");
        CHECK(cache.evaluations()==1);          // GET 4 = W

        cache.get("k5");
        CHECK(cache.evaluations()==1);

        cache.get("k6");
        CHECK(cache.evaluations()==2);          // GET 6 = W+E

        cache.get("k7");
        CHECK(cache.evaluations()==2);

        cache.get("k8");
        CHECK(cache.evaluations()==3);          // GET 8 = W+2E
        CHECK(cache.gets()==8);
    }

    /////////////////////////////////////////////////////////////
    // default numbers : GET 100, then 125
    {
        AdaptiveCache cache(5);

        for(i=1;i<=99;i++)
            cache.get("k"+to_string(i));
        CHECK(cache.evaluations()==0);

        cache.get("k100");
        CHECK(cache.evaluations()==1);

        for(i=101;i<=124;i++)
            cache.get("k"+to_string(i));
        CHECK(cache.evaluations()==1);

        cache.get("k125");
        CHECK(cache.evaluations()==2);
    }

    //////////////////////////////////////////////////////
    // PUT and remove are not saved in the window
    {
        AdaptiveCache cache(2,makeConfig(3,3));

        for(i=0;i<50;i++)
        {
            cache.put("k"+to_string(i),"v");

            cache.remove("k"+to_string(i));
        }
        CHECK(cache.gets()==0);
        CHECK(cache.evaluations()==0);

        cache.get("a");
        cache.put("b","1");
        cache.get("b");
        cache.remove("b");
        CHECK(cache.evaluations()==0);          // only 2 gets so far

        cache.get("c");
        CHECK(cache.evaluations()==1);          // the third get (not the third operation)
    }

    //////////////////////////////////////////////////////
    // policy change : window 1 2 1 3 1 2, capacity 2, fifo at the start lru wins
    {
        AdaptiveCache cache(2,makeConfig(6,3));
        const char *keys[]={"1","2","1","3","1","2"};
        int calls=0;
        PolicyType oldSeen=PolicyType::ADAPTIVE;
        PolicyType newSeen=PolicyType::ADAPTIVE;

        cache.setSwitchCallback([&](PolicyType from,PolicyType to,const EvaluationResult &)
        {
            calls++;
            oldSeen=from;
            newSeen=to;
        });

        cache.put("1","a");
        cache.put("2","b");

        for(i=0;i<6;i++)
            cache.get(keys[i]);

        CHECK(cache.evaluations()==1);
        CHECK(cache.activePolicy()==PolicyType::LRU);
        CHECK(cache.switches()==1);
        CHECK(calls==1);
        CHECK(oldSeen==PolicyType::FIFO);
        CHECK(newSeen==PolicyType::LRU);

        CHECK(cache.lastEvaluation().has_value());
        CHECK(cache.lastEvaluation()->fifo.hits==1);
        CHECK(cache.lastEvaluation()->lru.hits==2);
        CHECK(cache.lastEvaluation()->winner==PolicyType::LRU);
    }

    //////////////////////////////////////////////////////
    // equal hits : the policy and the counter do not change
    {
        AdaptiveCache cache(2,makeConfig(4,2));
        int calls=0;

        cache.setSwitchCallback([&](PolicyType,PolicyType,const EvaluationResult &){ calls++; });

        for(i=0;i<12;i++)                       // all keys different : no hit anywhere
            cache.get("k"+to_string(i));

        CHECK(cache.evaluations()==5);          // GET 4,6,8,10,12
        CHECK(cache.activePolicy()==PolicyType::FIFO);
        CHECK(cache.switches()==0);
        CHECK(calls==0);
    }

    //////////////////////////////////////////////////////
    // LRU -> FIFO : capacity 2, window A B A C B
    {
        AdaptiveCache cache(2,makeConfig(5,5,PolicyType::LRU));
        const char *keys[]={"A","B","A","C","B"};

        for(i=0;i<5;i++)
            cache.get(keys[i]);

        CHECK(cache.activePolicy()==PolicyType::FIFO);
        CHECK(cache.switches()==1);
    }

    //////////////////////////////////////////////////////
    // statistics of the shadows never go into the real cache
    {
        AdaptiveCache cache(2,makeConfig(4,2));

        for(i=0;i<10;i++)                       // 10 gets, all misses, 4 evaluations
            cache.get("k"+to_string(i));

        CHECK(cache.evaluations()==4);
        CHECK(cache.stats().hits==0);
        CHECK(cache.stats().misses==10);
        CHECK(cache.stats().evictions==0);

        cache.put("x","1");
        cache.put("y","2");
        cache.put("z","3");                     // one real eviction

        CHECK(cache.stats().evictions==1);
        CHECK(cache.stats().requests()==10);
    }

    //////////////////////////////////////////////////////
    // before the first evaluation it works like a plain FIFO cache
    {
        AdaptiveCache cache(3,makeConfig(50,10));
        unique_ptr<ICache> plain=CacheFactory::create(PolicyType::FIFO,3);
        const char *keys[]={"A","B","C","A","D","B","E","A"};
        string k;

        for(i=0;i<8;i++)
        {
            k=keys[i];

            CHECK(cache.put(k,"v").evictedKey==plain->put(k,"v").evictedKey);
            CHECK(cache.get(k).has_value()==plain->get(k).has_value());
        }

        CHECK(keysOf(cache)==keysOf(*plain));
        CHECK(cache.stats().hits==plain->stats().hits);
        CHECK(cache.stats().misses==plain->stats().misses);
        CHECK(cache.stats().evictions==plain->stats().evictions);
    }

    //////////////////////////////////////////////////////
    // a policy change keeps entries, their order and the statistics
    {
        AdaptiveCache cache(3,makeConfig(6,6));
        const char *keys[]={"1","2","1","9","1","8"};
        string before;
        CacheStats s;

        cache.put("1","a");
        cache.put("2","b");
        cache.put("3","c");

        for(i=0;i<6;i++)
            cache.get(keys[i]);

        // capacity 3, window 1 2 1 9 1 8 : both shadows have 2 hits -> no switch
        CHECK(cache.evaluations()==1);
        CHECK(cache.switches()==0);
        CHECK(cache.activePolicy()==PolicyType::FIFO);

        before=keysOf(cache);
        s=cache.stats();

        cache.setPolicy(PolicyType::LRU);       // by hand

        CHECK(cache.activePolicy()==PolicyType::LRU);
        CHECK(keysOf(cache)==before);
        CHECK(cache.stats().hits==s.hits);
        CHECK(cache.stats().misses==s.misses);
        CHECK(cache.stats().evictions==s.evictions);
        CHECK(cache.switches()==0);             // a manual change is not counted
    }

    //////////////////////////////////////////////////////
    // setPolicy by hand
    {
        AdaptiveCache cache(2);

        cache.setPolicy(PolicyType::LRU);
        CHECK(cache.activePolicy()==PolicyType::LRU);
        CHECK(cache.policy()==PolicyType::ADAPTIVE);

        cache.setPolicy(PolicyType::LRU);       // same policy : nothing happens
        CHECK(cache.activePolicy()==PolicyType::LRU);

        CHECK_THROWS(cache.setPolicy(PolicyType::ADAPTIVE),invalid_argument);
        CHECK_THROWS(cache.setPolicy(PolicyType::LFU),invalid_argument);
        CHECK(cache.activePolicy()==PolicyType::LRU);
    }

    //////////////////////////////////////////////////////
    // after the change the new policy really works (LRU : a hit moves the key)
    {
        AdaptiveCache cache(3,makeConfig(6,6));

        cache.setPolicy(PolicyType::LRU);
        cache.put("A","1");


        cache.put("B","2");
        cache.put("C","3");
        cache.get("A");                         // order : A C B

        CHECK(cache.put("D","4").evictedKey.value()=="B");
        CHECK(keysOf(cache)=="DAC");
    }

    //////////////////////////////////////////////////////
    // clear starts from zero but keeps the policy
    {
        AdaptiveCache cache(2,makeConfig(3,3));

        cache.setPolicy(PolicyType::LRU);
        cache.put("A","1");
        for(i=0;i<5;i++)
            cache.get("A");
        CHECK(cache.evaluations()>0);

        cache.clear();

        CHECK(cache.empty());
        CHECK(cache.gets()==0);
        CHECK(cache.evaluations()==0);
        CHECK(cache.switches()==0);
        CHECK(!cache.lastEvaluation().has_value());
        CHECK(cache.stats().requests()==0);
        CHECK(cache.activePolicy()==PolicyType::LRU);

        cache.get("x");
        cache.get("y");
        CHECK(cache.evaluations()==0);          // the window is empty again

        cache.get("z");
        CHECK(cache.evaluations()==1);
    }

    //////////////////////////////////////////////////////
    // stats() is still a good reference after a switch
    {
        AdaptiveCache cache(2,makeConfig(5,5,PolicyType::LRU));
        const CacheStats &s=cache.stats();
        const char *keys[]={"A","B","A","C","B"};

        for(i=0;i<5;i++)
            cache.get(keys[i]);

        CHECK(cache.switches()==1);
        CHECK(s.misses==5);
        CHECK(s.requests()==5);
    }

    //////////////////////////////////////////////////////
    // long random run : counters follow the formula, size stays inside the capacity
    {
        const size_t W=20;

        const size_t E=7;
        AdaptiveCache cache(4,makeConfig(W,E));
        mt19937_64 rng(12345);
        uint64_t myGets=0;
        uint64_t what,expected;
        string key;

        for(i=0;i<5000;i++)
        {
            key="k"+to_string(rng()%9);
            what=rng()%5;

            if(what<3)
            {
                cache.get(key);

                myGets++;
            }
            else if(what==3)
                cache.put(key,"v");
            else
                cache.remove(key);

            CHECK(cache.size()<=cache.capacity());
            CHECK(cache.gets()==myGets);

            CHECK(cache.stats().requests()==myGets);

            expected=myGets<W ? 0 : (myGets-W)/E+1;

            CHECK(cache.evaluations()==expected);

            CHECK(cache.switches()<=cache.evaluations());
        }
    }

    return 0;
}
