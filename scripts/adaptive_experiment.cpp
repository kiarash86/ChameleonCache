// Experiment of the adaptive policy : FIFO vs LRU vs Adaptive, and the effect of W and E
//
// build and run (from the project folder):
//   g++ -std=c++17 -O2 -Iinclude scripts/adaptive_experiment.cpp src/adaptive/*.cpp -o adaptive_experiment
//   ./adaptive_experiment [seed] [capacity] [requests]
// or with CMake :  cmake --build build  and run  build/adaptive_experiment
//
// All numbers of the report must come from the output of this program.
// The requests are generated here (std::mt19937_64 with a seed), so the
// same seed gives the same numbers. Hit and Miss are counted only for GET,
// after a miss the key is put in the cache (cache-aside).
#include "cham/adaptive/adaptive_cache.hpp"
#include "cham/core/cache_factory.hpp"

#include <cstdint>
#include <iomanip>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include <vector>

using namespace std;
using namespace cham::adaptive;
using namespace cham::core;

//////////////////////////////////////////////////////////
// numbers of one run
struct Result
{
    uint64_t hits=0;
    uint64_t misses=0;
    uint64_t evictions=0;
    uint64_t evaluations=0;
    uint64_t switches=0;
};

//////////////////////////////////////////////////////////
// one evaluation of the adaptive cache
struct Event
{
    uint64_t gets;          // GET number when it happened
    uint64_t fifoHits;      // hits of the shadow FIFO
    uint64_t lruHits;       // hits of the shadow LRU
    PolicyType winner;
    bool switched;          // did the policy change?
};

//////////////////////////////////////////////////////////
// Repeated Hot Set : a few keys are asked again and again (70 percent),
// the others are noise from 40 different keys
static void addHotSet(vector<string> &v,size_t n,size_t hot,mt19937_64 &rng,const string &p)
{
    size_t i;

    for(i=0;i<n;i++)
    {
        if(rng()%100<70)
            v.push_back(p+"hot"+to_string(rng()%hot));
        else
            v.push_back(p+"cold"+to_string(rng()%40));
    }
}

//////////////////////////////////////////////////////////
// a walk on a ring of L keys : go forward (70 percent) or back (30 percent)
// with L = capacity + 1 this is bad for LRU and better for FIFO
static void addRingWalk(vector<string> &v,size_t n,size_t L,mt19937_64 &rng,const string &p)
{
    size_t i;
    size_t pos=0;

    for(i=0;i<n;i++)
    {
        v.push_back(p+to_string(pos));

        if(rng()%100<70)
            pos=(pos+1)%L;
        else
            pos=(pos+L-1)%L;
    }
}

//////////////////////////////////////////////////////////
static vector<string> repeatedHotSet(size_t n,size_t capacity,uint64_t seed)
{
    vector<string> v;
    mt19937_64 rng(seed);
    size_t hot;

    hot=capacity/2;
    if(hot<2)
        hot=2;

    addHotSet(v,n,hot,rng,"A");
    return v;
}

//////////////////////////////////////////////////////////
// Hot Set, then Scan (every key only once, more keys than the capacity), then Hot Set again
static vector<string> sequentialScan(size_t n,size_t capacity)
{
    vector<string> v;
    size_t part,i;
    size_t hot;

    hot=capacity/2;
    if(hot<2)
        hot=2;

    part=n/3;

    for(i=0;i<part;i++)
        v.push_back("hot"+to_string(i%hot));

    for(i=0;i<part;i++)
        v.push_back("scan"+to_string(i));

    for(i=0;i<n-2*part;i++)
        v.push_back("hot"+to_string(i%hot));

    return v;
}

//////////////////////////////////////////////////////////
// Changing Hot Set : 4 parts, every part has new keys
//   part 1 : hot set (LRU is better)   part 2 : ring walk (FIFO is better)
//   part 3 : hot set again             part 4 : ring walk again
static vector<string> changingHotSet(size_t n,size_t capacity,uint64_t seed)
{
    vector<string> v;
    mt19937_64 rng(seed);
    size_t part;
    size_t hot;

    hot=capacity/2;
    if(hot<2)
        hot=2;

    part=n/4;

    addHotSet(v,part,hot,rng,"A");
    addRingWalk(v,part,capacity+1,rng,"B");
    addHotSet(v,part,hot,rng,"C");
    addRingWalk(v,n-3*part,capacity+1,rng,"D");

    return v;
}

//////////////////////////////////////////////////////////
// a plain FIFO or LRU cache
static Result runPlain(PolicyType policy,size_t capacity,const vector<string> &seq)
{
    unique_ptr<ICache> cache;
    Result r;
    size_t i;

    cache=CacheFactory::create(policy,capacity);

    for(i=0;i<seq.size();i++)
    {
        if(!cache->get(seq[i]).has_value())
            cache->put(seq[i],"1");
    }

    r.hits=cache->stats().hits;
    r.misses=cache->stats().misses;
    r.evictions=cache->stats().evictions;

    return r;
}

//////////////////////////////////////////////////////////
// the adaptive cache, every evaluation can be saved in events
static Result runAdaptive(size_t capacity,size_t w,size_t e,const vector<string> &seq,
                          vector<Event> *events)
{
    AdaptiveConfig config;
    Result r;
    Event ev;
    PolicyType before;
    uint64_t seen=0;
    size_t i;

    config.windowSize=w;
    config.interval=e;

    AdaptiveCache cache(capacity,config);

    for(i=0;i<seq.size();i++)
    {
        before=cache.activePolicy();

        if(!cache.get(seq[i]).has_value())
            cache.put(seq[i],"1");

        if(cache.evaluations()!=seen)           // an evaluation was done in this GET
        {
            seen=cache.evaluations();

            if(events!=nullptr)
            {
                ev.gets=cache.gets();
                ev.fifoHits=cache.lastEvaluation()->fifo.hits;
                ev.lruHits=cache.lastEvaluation()->lru.hits;
                ev.winner=cache.lastEvaluation()->winner;
                ev.switched=(cache.activePolicy()!=before);
                events->push_back(ev);
            }
        }
    }

    r.hits=cache.stats().hits;
    r.misses=cache.stats().misses;
    r.evictions=cache.stats().evictions;
    r.evaluations=cache.evaluations();
    r.switches=cache.switches();

    return r;
}

//////////////////////////////////////////////////////////
static double hitRate(const Result &r)
{
    uint64_t total=r.hits+r.misses;

    if(total==0)
        return 0.0;

    return 100.0*static_cast<double>(r.hits)/static_cast<double>(total);
}

//////////////////////////////////////////////////////////
static string nameOf(PolicyType p)
{
    if(p==PolicyType::FIFO)
        return "FIFO";

    if(p==PolicyType::LRU)
        return "LRU";

    return "?";
}

//////////////////////////////////////////////////////////
static void printHeader()
{
    cout<<left<<setw(18)<<"workload"<<' '<<setw(9)<<"mode"<<right
        <<' '<<setw(7)<<"hits"<<' '<<setw(7)<<"misses"<<' '<<setw(8)<<"hit%"
        <<' '<<setw(9)<<"evictions"<<' '<<setw(12)<<"evaluations"
        <<' '<<setw(9)<<"switches"<<endl;
}

//////////////////////////////////////////////////////////
static void printRow(const string &workload,const string &mode,const Result &r,bool adaptive)
{
    cout<<left<<setw(18)<<workload<<' '<<setw(9)<<mode<<right
        <<' '<<setw(7)<<r.hits<<' '<<setw(7)<<r.misses
        <<' '<<setw(8)<<fixed<<setprecision(2)<<hitRate(r)
        <<' '<<setw(9)<<r.evictions;

    if(adaptive)
        cout<<' '<<setw(12)<<r.evaluations<<' '<<setw(9)<<r.switches;
    else
        cout<<' '<<setw(12)<<"-"<<' '<<setw(9)<<"-";

    cout<<endl;
}

//////////////////////////////////////////////////////////
// table 1 : the three modes on every workload (W=100, E=25)
static void compareModes(size_t capacity,const vector<string> &seq,const string &name)
{
    Result f,l,a;

    f=runPlain(PolicyType::FIFO,capacity,seq);
    l=runPlain(PolicyType::LRU,capacity,seq);
    a=runAdaptive(capacity,100,25,seq,nullptr);

    printRow(name,"FIFO",f,false);
    printRow(name,"LRU",l,false);
    printRow(name,"ADAPTIVE",a,true);
}

//////////////////////////////////////////////////////////
static void printSweepHeader()
{
    cout<<right<<setw(6)<<"W"<<' '<<setw(6)<<"E"<<' '<<setw(8)<<"hit%"
        <<' '<<setw(12)<<"evaluations"<<' '<<setw(9)<<"switches"<<endl;
}

//////////////////////////////////////////////////////////
static void printSweepRow(size_t w,size_t e,const Result &r)
{
    cout<<right<<setw(6)<<w<<' '<<setw(6)<<e
        <<' '<<setw(8)<<fixed<<setprecision(2)<<hitRate(r)
        <<' '<<setw(12)<<r.evaluations<<' '<<setw(9)<<r.switches<<endl;
}

//////////////////////////////////////////////////////////
// table 2 and 3 : change W (E fixed) and change E (W fixed)
static void sweep(size_t capacity,const vector<string> &seq)
{
    const size_t ws[]={10,20,50,100,200,400};
    const size_t es[]={1,5,10,25,50,100,200};
    Result r;
    size_t i;

    cout<<"\nEffect of W (E=25)"<<endl;
    printSweepHeader();

    for(i=0;i<sizeof(ws)/sizeof(ws[0]);i++)
    {
        r=runAdaptive(capacity,ws[i],25,seq,nullptr);
        printSweepRow(ws[i],25,r);
    }

    cout<<"\nEffect of E (W=100)"<<endl;
    printSweepHeader();

    for(i=0;i<sizeof(es)/sizeof(es[0]);i++)
    {
        r=runAdaptive(capacity,100,es[i],seq,nullptr);
        printSweepRow(100,es[i],r);
    }
}

//////////////////////////////////////////////////////////
// the policy chosen in every stage of the Changing Hot Set
// part borders are at n/4, n/2, 3n/4
static void showTrace(size_t capacity,const vector<string> &seq)
{
    vector<Event> events;
    Result r;
    size_t i;
    size_t part;
    size_t shown=0;

    r=runAdaptive(capacity,100,25,seq,&events);
    part=seq.size()/4;

    cout<<"\nChanging Hot Set : every policy change (W=100, E=25)"<<endl;
    cout<<"part 1 : GET 1.."<<part<<" (hot set)   part 2 : .."<<2*part<<" (ring walk)"<<endl;
    cout<<"part 3 : .."<<3*part<<" (hot set)        part 4 : .."<<seq.size()<<" (ring walk)\n"<<endl;

    cout<<right<<setw(8)<<"GET"<<' '<<setw(6)<<"part"<<' '<<setw(9)<<"shadowFIFO"
        <<' '<<setw(9)<<"shadowLRU"<<' '<<setw(9)<<"new"<<endl;

    for(i=0;i<events.size();i++)
    {
        if(!events[i].switched)
            continue;

        if(shown<40)
            cout<<right<<setw(8)<<events[i].gets
                <<' '<<setw(6)<<(events[i].gets-1)/part+1
                <<' '<<setw(9)<<events[i].fifoHits
                <<' '<<setw(9)<<events[i].lruHits
                <<' '<<setw(9)<<nameOf(events[i].winner)<<endl;
        shown++;
    }

    if(shown>40)
        cout<<"... "<<shown-40<<" more changes"<<endl;

    cout<<"\nevaluations="<<r.evaluations<<"  policy changes="<<r.switches<<endl;
}

//////////////////////////////////////////////////////////
int main(int argc,char *argv[])
{
    uint64_t seed=1;
    size_t capacity=6;
    size_t n=4000;
    vector<string> hot,scan,change;

    try
    {
        if(argc>1)
            seed=stoull(argv[1]);

        if(argc>2)
            capacity=static_cast<size_t>(stoull(argv[2]));

        if(argc>3)
            n=static_cast<size_t>(stoull(argv[3]));
    }
    catch(const exception &)
    {
        cout<<"usage: adaptive_experiment [seed] [capacity] [requests]"<<endl;
        return 1;
    }

    if(capacity<2 || n<400)
    {
        cout<<"capacity must be at least 2 and requests at least 400"<<endl;
        return 1;
    }

    hot=repeatedHotSet(n,capacity,seed);
    scan=sequentialScan(n,capacity);
    change=changingHotSet(n,capacity,seed);

    cout<<"seed="<<seed<<"  capacity="<<capacity<<"  requests="<<n<<"  (W=100, E=25)\n"<<endl;

    printHeader();
    compareModes(capacity,hot,"Repeated Hot Set");
    compareModes(capacity,scan,"Sequential Scan");
    compareModes(capacity,change,"Changing Hot Set");

    cout<<"\nChanging Hot Set, effect of W and E (capacity="<<capacity<<")"<<endl;
    sweep(capacity,change);

    showTrace(capacity,change);

    return 0;
}
