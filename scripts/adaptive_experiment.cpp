// Simple experiment : FIFO vs LRU vs Adaptive, and the effect of W and E
//
// build and run (from the proect folder):
//   cmake --build build --target adaptive_experiment
<<<<<<< HEAD
//   ./build/adaptive_experiment              one run with seed 1 (all tables and every policy change)
=======
//   ./build/adaptive_experiment              one run with seed 1 (all tables and every policy change),
//                                            also writes results/adaptive_experiment.csv
>>>>>>> origin/main
//   ./build/adaptive_experiment --seeds 10   seeds 1..10 : mean, min and max of every number
//
// All numbers of the report must come from the output of this program.
// The same seed gives the same requests, so the numbers do not change.
// Hit and Miss are counted only for GET, after a miss the key is put in the cache.
#include "cham/adaptive/adaptive_cache.hpp"
#include "cham/core/cache_factory.hpp"

#include <algorithm>
#include <cstdlib>
<<<<<<< HEAD
=======
#include <fstream>
>>>>>>> origin/main
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

using namespace std;
using namespace cham::adaptive;
using namespace cham::core;

const size_t CAPACITY=6;
const size_t N=4000;            // number of requests
const unsigned DEFAULT_SEED=1;
<<<<<<< HEAD
=======

// CSV of the single-seed run (results/adaptive_experiment.csv). Closed in --seeds mode : no rows are written.
static ofstream csv;
>>>>>>> origin/main

//////////////////////////////////////////////////////////
// a few keys are asked again and again (70 percent), the others are noise
static void addHotSet(vector<string> &v,size_t n,mt19937_64 &rng,const string &p)
{
    size_t i;

    for(i=0;i<n;i++)
    {
        if(rng()%100<70)
            v.push_back(p+"hot"+to_string(rng()%3));
        else
            v.push_back(p+"cold"+to_string(rng()%40));
    }
}

//////////////////////////////////////////////////////////
// walk on a ring of CAPACITY+1 keys : forward (70 percent) or back (30 percent)
// this is bad for LRU and better for FIFO
static void addRingWalk(vector<string> &v,size_t n,mt19937_64 &rng,const string &p)
{
    size_t i;
    size_t pos=0;
    size_t L=CAPACITY+1;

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
static vector<string> repeatedHotSet(unsigned seed)
{
    vector<string> v;
    mt19937_64 rng(seed);

    addHotSet(v,N,rng,"A");
    return v;
}

//////////////////////////////////////////////////////////
// Hot Set, then Scan (every key only once), then Hot Set again
static vector<string> sequentialScan()
{
    vector<string> v;
    size_t i;

    for(i=0;i<N/3;i++)
        v.push_back("hot"+to_string(i%3));

    for(i=0;i<N/3;i++)
        v.push_back("scan"+to_string(i));

    for(i=0;i<N-2*(N/3);i++)
        v.push_back("hot"+to_string(i%3));

    return v;
}

/////////////////////////////////////////////////////
// 4 parts with new keys : hot set, ring walk, hot set, ring walk
static vector<string> changingHotSet(unsigned seed)
{
    vector<string> v;
    mt19937_64 rng(seed);

    addHotSet(v , N/4 , rng ,"A");
    addRingWalk(v, N/4, rng ,"B");
    addHotSet(v , N/4 , rng ,"C");
    addRingWalk(v, N-3*(N/4) , rng ,"D");

    return v;
}

//////////////////////////////////////////////////////////
// send the requests to any cache (FIFO, LRU or Adaptive)
static void run(ICache &cache,const vector<string> &seq)
{
    size_t i;

    for(i=0;i<seq.size();i++)
    {
        if(!cache.get(seq[i]).has_value())
            cache.put(seq[i],"1");
    }
}

//////////////////////////////////////////////////////////
static double percent(const CacheStats &s)
{
    if(s.requests()==0)
        return 0.0;

    return 100.0*static_cast<double>(s.hits)/static_cast<double>(s.requests());
}

//////////////////////////////////////////////////////////
static string nameOf(PolicyType p)
{
    if(p==PolicyType::FIFO)
        return "FIFO";

    return "LRU";
}

//////////////////////////////////////////////////////////
static void writeCsv(const string &section,const string &workload,const string &policy,
                     size_t w,size_t e,const CacheStats &stats,size_t evaluations,size_t switches)
{
    if(!csv.is_open())
        return;

    csv<<section<<','<<workload<<','<<policy<<','<<w<<','<<e<<','
       <<stats.hits<<','<<stats.misses<<','
       <<fixed<<setprecision(2)<<percent(stats)<<','
       <<stats.evictions<<','<<evaluations<<','<<switches<<'\n';
}

//////////////////////////////////////////////////////////
static void printRow(const string &workload,const string &mode,const ICache &c,
                     const string &evaluations,const string &switches)
{
    cout<<left<<setw(18)<<workload<<' '<<setw(9)<<mode<<right
        <<' '<<setw(7)<<c.stats().hits<<' '<<setw(7)<<c.stats().misses
        <<' '<<setw(8)<<fixed<<setprecision(2)<<percent(c.stats())
        <<' '<<setw(9)<<c.stats().evictions
        <<' '<<setw(12)<<evaluations<<' '<<setw(9)<<switches<<endl;
}

//////////////////////////////////////////////////////////
// table 1 : FIFO, LRU and Adaptive (W=100, E=25) on one workload
static void compare(const string &name,const vector<string> &seq)
{
    FifoCache fifo(CAPACITY);
    LruCache lru(CAPACITY);
    AdaptiveCache adaptive(CAPACITY);

    run(fifo,seq);
    run(lru,seq);
    run(adaptive,seq);

    printRow(name,"FIFO", fifo ,"-","-");
    printRow(name,"LRU", lru ,"-","-");
    printRow(name,"ADAPTIVE",adaptive,to_string(adaptive.evaluations()),
             to_string(adaptive.switches()));

    writeCsv("comparison",name,"FIFO",100,25,fifo.stats(),0,0);
    writeCsv("comparison",name,"LRU",100,25,lru.stats(),0,0);
    writeCsv("comparison",name,"ADAPTIVE",100,25,adaptive.stats(),
             adaptive.evaluations(),adaptive.switches());
}

//////////////////////////////////////////////////////////
// one row of table 2 and 3 : the adaptive cache with this W and E
static void sweepRow(size_t w,size_t e,const vector<string> &seq,const string &section)
{
    AdaptiveConfig config;

    config.windowSize=w;
    config.interval=e;

    AdaptiveCache cache(CAPACITY,config);
    run(cache,seq);

    cout<<right<<setw(6)<<w<<' '<<setw(6)<<e
        <<' '<<setw(8)<<fixed<<setprecision(2)<<percent(cache.stats())
        <<' '<<setw(12)<<cache.evaluations()<<' '<<setw(9)<<cache.switches()<<endl;

    writeCsv(section,"Changing Hot Set","ADAPTIVE",w,e,cache.stats(),cache.evaluations(),cache.switches());
}

/////////////////////////////////////////////////////
static void sweepHeader()
{
    cout<<right<<setw(6)<<"W"<<' '<<setw(6)<<"E"<<' '<<setw(8)<<"hit%"
        <<' '<<setw(12)<<"evaluations"<<' '<<setw(9)<<"switches"<<endl;
}

/////////////////////////////////////////////////
// the callback prints a line every time the policy changes
static void showChanges(const vector<string> &seq)
{
    AdaptiveCache cache(CAPACITY);

    cache.setSwitchCallback([&cache](PolicyType from,PolicyType to,const EvaluationResult &r)
    {
        cout<<"GET "<<setw(5)<<cache.gets()<<"  part "<<(cache.gets()-1)/(N/4)+1
            <<"  "<<nameOf(from)<<" -> "<<nameOf(to)
            <<"   (shadow FIFO hits="<<r.fifo.hits<<", shadow LRU hits="<<r.lru.hits<<")"<<endl;
    });

    run(cache,seq);

    cout<<"evaluations="<<cache.evaluations()<<"  policy changes="<<cache.switches()<<endl;
}

//////////////////////////////////////////////////////////
// mean, smallest and biggest value of a number over many seeds
struct Stat
{
    double sum=0.0;
    double low=0.0;
    double high=0.0;
    size_t n=0;

    void add(double x)
    {
        if(n==0 || x<low)
            low=x;
        if(n==0 || x>high)
            high=x;

        sum+=x;
        n++;
    }

    double mean() const
    {
        return n==0 ? 0.0 : sum/static_cast<double>(n);
    }
};

//////////////////////////////////////////////////////////
static void printStat(const Stat &s)
{
    cout<<' '<<setw(8)<<fixed<<setprecision(2)<<s.mean()
        <<' '<<setw(8)<<s.low<<' '<<setw(8)<<s.high;
}

//////////////////////////////////////////////////////////
// table 1 over many seeds : the three workloads, FIFO, LRU and Adaptive (W=100, E=25)
static void compareSeeds(const string &name,const vector<vector<string>> &seqs,bool random)
{
    Stat fifoHit;
    Stat lruHit;
    Stat adaptiveHit;
    Stat evaluations;
    Stat switches;
    size_t beatsFifo=0;         // Adaptive has more hits than FIFO
    size_t beatsLru=0;
    size_t beatsBoth=0;
    size_t i;

    for(i=0;i<seqs.size();i++)
    {
        FifoCache fifo(CAPACITY);
        LruCache lru(CAPACITY);
        AdaptiveCache adaptive(CAPACITY);

        run(fifo,seqs[i]);
        run(lru,seqs[i]);
        run(adaptive,seqs[i]);

        fifoHit.add(percent(fifo.stats()));
        lruHit.add(percent(lru.stats()));
        adaptiveHit.add(percent(adaptive.stats()));
        evaluations.add(static_cast<double>(adaptive.evaluations()));
        switches.add(static_cast<double>(adaptive.switches()));

        if(adaptive.stats().hits>fifo.stats().hits)
            beatsFifo++;
        if(adaptive.stats().hits>lru.stats().hits)
            beatsLru++;
        if(adaptive.stats().hits>fifo.stats().hits && adaptive.stats().hits>lru.stats().hits)
            beatsBoth++;
    }

    cout<<left<<setw(18)<<name<<' '<<setw(9)<<"FIFO"<<right;
    printStat(fifoHit);
    cout<<endl;

    cout<<left<<setw(18)<<name<<' '<<setw(9)<<"LRU"<<right;
    printStat(lruHit);
    cout<<endl;

    cout<<left<<setw(18)<<name<<' '<<setw(9)<<"ADAPTIVE"<<right;
    printStat(adaptiveHit);
    cout<<"   evaluations(mean)="<<fixed<<setprecision(1)<<evaluations.mean()
        <<"  switches(mean)="<<switches.mean()
        <<"  min="<<setprecision(0)<<switches.low<<" max="<<switches.high<<endl;

    cout<<"    Adaptive has more hits than FIFO in "<<beatsFifo<<"/"<<seqs.size()
        <<" seeds, than LRU in "<<beatsLru<<"/"<<seqs.size()
        <<", than both in "<<beatsBoth<<"/"<<seqs.size()<<endl;

    if(!random)
        cout<<"    (this workload has no random part : every seed gives the same requests)"<<endl;
}

//////////////////////////////////////////////////////////
// one row of table 2 and 3 over many seeds
static void sweepRowSeeds(size_t w,size_t e,const vector<vector<string>> &seqs)
{
    Stat hit;
    Stat switches;
    size_t i;

    for(i=0;i<seqs.size();i++)
    {
        AdaptiveConfig config;

        config.windowSize=w;
        config.interval=e;

        AdaptiveCache cache(CAPACITY,config);
        run(cache,seqs[i]);

        hit.add(percent(cache.stats()));
        switches.add(static_cast<double>(cache.switches()));
    }

    cout<<right<<setw(6)<<w<<' '<<setw(6)<<e;
    printStat(hit);
    cout<<' '<<setw(14)<<fixed<<setprecision(1)<<switches.mean()<<endl;
}

//////////////////////////////////////////////////////////
static void sweepHeaderSeeds()
{
    cout<<right<<setw(6)<<"W"<<' '<<setw(6)<<"E"<<' '<<setw(8)<<"hit% avg"
        <<' '<<setw(8)<<"min"<<' '<<setw(8)<<"max"<<' '<<setw(14)<<"switches avg"<<endl;
}

//////////////////////////////////////////////////////////
static void manySeeds(unsigned count)
{
    vector<vector<string>> hot;
    vector<vector<string>> scan;
    vector<vector<string>> change;
    const size_t ws[]={10,20,50,100,200,400};
    const size_t es[]={1,5,10,25,50,100,200};
    unsigned seed;
    size_t i;

    for(seed=1;seed<=count;seed++)
    {
        hot.push_back(repeatedHotSet(seed));
        scan.push_back(sequentialScan());
        change.push_back(changingHotSet(seed));
    }

    cout<<"seeds=1.."<<count<<"  capacity="<<CAPACITY<<"  requests="<<N
        <<"  (W=100, E=25)   hit% = mean, smallest and biggest over the seeds\n"<<endl;

    cout<<left<<setw(18)<<"workload"<<' '<<setw(9)<<"mode"<<right
        <<' '<<setw(8)<<"hit% avg"<<' '<<setw(8)<<"min"<<' '<<setw(8)<<"max"<<endl;

    compareSeeds("Repeated Hot Set",hot,true);
    compareSeeds("Sequential Scan",scan,false);
    compareSeeds("Changing Hot Set",change,true);

    cout<<"\nChanging Hot Set, effect of W (E=25), over "<<count<<" seeds"<<endl;
    sweepHeaderSeeds();
    for(i=0;i<sizeof(ws)/sizeof(ws[0]);i++)
        sweepRowSeeds(ws[i],25,change);

    cout<<"\nChanging Hot Set, effect of E (W=100), over "<<count<<" seeds"<<endl;
    sweepHeaderSeeds();
    for(i=0;i<sizeof(es)/sizeof(es[0]);i++)
        sweepRowSeeds(100,es[i],change);
}

//////////////////////////////////////////////////////////
int main(int argc,char **argv)
{
    if(argc==3 && string(argv[1])=="--seeds")
    {
        const long count=strtol(argv[2],nullptr,10);

        if(count<1 || count>1000)
        {
            cerr<<"usage: adaptive_experiment [--seeds N]   (N from 1 to 1000)"<<endl;
            return 1;
        }

        manySeeds(static_cast<unsigned>(count));
        return 0;
    }

    if(argc!=1)
    {
        cerr<<"usage: adaptive_experiment [--seeds N]"<<endl;
        return 1;
    }

<<<<<<< HEAD
=======
    csv.open("results/adaptive_experiment.csv");
    if(csv.is_open())
        csv<<"section,workload,policy,W,E,hits,misses,hit_rate,evictions,evaluations,switches\n";
    else
        cerr<<"warning: cannot write results/adaptive_experiment.csv (run from the project folder)"<<endl;

>>>>>>> origin/main
    vector<string> change=changingHotSet(DEFAULT_SEED);
    const size_t ws[]={10,20,50,100,200,400};
    const size_t es[]={1,5,10,25,50,100,200};
    size_t i;

    cout<<"seed="<<DEFAULT_SEED<<"  capacity="<<CAPACITY<<"  requests="<<N<<"  (W=100, E=25)\n"<<endl;

    cout<<left<<setw(18)<<"workload"<<' '<<setw(9)<<"mode"<<right
        <<' '<<setw(7)<<"hits"<<' '<<setw(7)<<"misses"<<' '<<setw(8)<<"hit%"
        <<' '<<setw(9)<<"evictions"<<' '<<setw(12)<<"evaluations"
        <<' '<<setw(9)<<"switches"<<endl;

    compare("Repeated Hot Set",repeatedHotSet(DEFAULT_SEED));
    compare("Sequential Scan",sequentialScan());
    compare("Changing Hot Set",change);

    cout<<"\nChanging Hot Set, effect of W (E=25)"<<endl;
    sweepHeader();
    for(i=0;i<sizeof(ws)/sizeof(ws[0]);i++)
        sweepRow(ws[i],25,change,"window_sweep");

    cout<<"\nChanging Hot Set, effect of E (W=100)"<<endl;
    sweepHeader();
    for(i=0;i<sizeof(es)/sizeof(es[0]);i++)
        sweepRow(100,es[i],change,"interval_sweep");

    cout<<"\nChanging Hot Set, every policy change (parts of "<<N/4<<" GETs)"<<endl;
    showChanges(change);
    csv.close();

    return 0;
}
