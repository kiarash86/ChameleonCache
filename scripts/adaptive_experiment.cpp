// Simple experiment : FIFO vs LRU vs Adaptive, and the effect of W and E
//
// build and run (from the proect folder):
// All numbers of the report must come from the output of this program.
// The same seed gives the same requests, so the numbers do not change.
// Hit and Miss are counted only for GET, after a miss the key is put in the cache.
#include "cham/adaptive/adaptive_cache.hpp"
#include "cham/core/cache_factory.hpp"

#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include <fstream>
using namespace std;
using namespace cham::adaptive;
using namespace cham::core;

const size_t CAPACITY=6;
const size_t N=4000;            // number of requests
const unsigned SEED=1;
static ofstream csv;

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
static vector<string> repeatedHotSet()
{
    vector<string> v;
    mt19937_64 rng(SEED);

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
static vector<string> changingHotSet()
{
    vector<string> v;
    mt19937_64 rng(SEED);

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
void writeCsv(
    const string& section,
    const string& workload,
    const string& policy,
    size_t w,
    size_t e,
    const CacheStats& stats,
    size_t evaluations,
    size_t switches)
{
    csv << section << ','
        << workload << ','
        << policy << ','
        << w << ','
        << e << ','
        << stats.hits << ','
        << stats.misses << ','
        << fixed << setprecision(2) << percent(stats) << ','
        << stats.evictions << ','
        << evaluations << ','
        << switches << '\n';
}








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

    printRow(name,"FIFO",fifo,"-","-");
    printRow(name,"LRU",lru,"-","-");
    printRow(name,"ADAPTIVE",adaptive,to_string(adaptive.evaluations()),
             to_string(adaptive.switches()));

    writeCsv("comparison",name,"FIFO",100,25,fifo.stats(),0,0);
    writeCsv("comparison",name,"LRU",100,25,lru.stats(),0,0);
    writeCsv("comparison",name,"ADAPTIVE",100,25,adaptive.stats(),
             adaptive.evaluations(),adaptive.switches());
}
//////////////////////////////////////////////////////////
// one row of table 2 and 3 : the adaptive cache with this W and E
static void sweepRow(
    size_t w,
    size_t e,
    const vector<string>& seq,
    const string& section)
{
    AdaptiveConfig config;

    config.windowSize = w;
    config.interval = e;

    AdaptiveCache cache(CAPACITY,config);
    run(cache,seq);

    cout << right << setw(6) << w << ' '
         << setw(6) << e << ' '
         << setw(8) << fixed << setprecision(2) << percent(cache.stats())
         << ' ' << setw(12) << cache.evaluations()
         << ' ' << setw(9) << cache.switches() << endl;

    writeCsv(
        section,
        "Changing Hot Set",
        "ADAPTIVE",
        w,
        e,
        cache.stats(),
        cache.evaluations(),
        cache.switches()
    );
}


//////////////////////////////////////////////////////////
static void sweepHeader()
{
    cout << right << setw(6) << "W" << ' '
         << setw(6) << "E" << ' '
         << setw(8) << "hit%" << ' '
         << setw(12) << "evaluations" << ' '
         << setw(9) << "switches" << endl;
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
int main()
{
    csv.open("results/adaptive_experiment.csv");

    if (!csv.is_open())
    {
        cerr << "Error: cannot create CSV file." << endl;
        return 1;
    }

    csv << "section,workload,policy,W,E,hits,misses,hit_rate,evictions,evaluations,switches\n";

        vector<string> change=changingHotSet();
        const size_t ws[]={10,20,50,100,200,400};
        const size_t es[]={1,5,10,25,50,100,200};
        size_t i;

    cout<<"seed="<<SEED<<"  capacity="<<CAPACITY<<"  requests="<<N<<"  (W=100, E=25)\n"<<endl;

    cout<<left<<setw(18)<<"workload"<<' '<<setw(9)<<"mode"<<right
        <<' '<<setw(7)<<"hits"<<' '<<setw(7)<<"misses"<<' '<<setw(8)<<"hit%"
        <<' '<<setw(9)<<"evictions"<<' '<<setw(12)<<"evaluations"
        <<' '<<setw(9)<<"switches"<<endl;

    compare("Repeated Hot Set",repeatedHotSet());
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
