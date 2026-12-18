// Logic of the local web page : every command of the page does what one CLI command does
//   create = CREATE   mode = MODE   get / put / remove / clear   run = REPLAY   compare = COMPARE
#include "cham/web/web_app.hpp"

#include "cham/adaptive/adaptive_cache.hpp"
#include "cham/core/cache_factory.hpp"
#include "cham/workload/replayer.hpp"
#include "cham/workload/workload_generator.hpp"

#include <cctype>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <optional>
#include <stdexcept>
#include <utility>

using namespace std;
using namespace cham::adaptive;
using namespace cham::core;
using namespace cham::workload;

namespace cham::web {

//////////////////////////////////////////////////////////
static string name_of(PolicyType p)
{
    if(p==PolicyType::FIFO)
        return "FIFO";

    if(p==PolicyType::LRU)
        return "LRU";

    if(p==PolicyType::LFU)
        return "LFU";

    return "ADAPTIVE";
}

//////////////////////////////////////////////////////////
// the order of DISPLAY (same words as the CLI)
static string order_text(PolicyType p)
{
    if(p==PolicyType::FIFO)
        return "insertion order (FIFO), newest first";

    if(p==PolicyType::LRU)
        return "recency order (LRU), most recently used first";

    if(p==PolicyType::LFU)
        return "frequency order (LFU), most frequently used first";

    return "unknown order";
}

//////////////////////////////////////////////////////////
// note of the first row (the other end is always the next victim)
static string first_note(PolicyType p)
{
    if(p==PolicyType::FIFO)
        return "newest inserted";

    if(p==PolicyType::LRU)
        return "most recently used";

    if(p==PolicyType::LFU)
        return "most frequently used";

    return "first";
}

//////////////////////////////////////////////////////////
static double percent(const CacheStats &s)
{
    if(s.requests()==0)
        return 0.0;

    return 100.0*static_cast<double>(s.hits)/static_cast<double>(s.requests());
}

//////////////////////////////////////////////////////////
static string two(double x)
{
    char t[64];

    snprintf(t,sizeof(t),"%.2f",x);
    return t;
}

//////////////////////////////////////////////////////////
static string num(uint64_t x)
{
    return to_string(x);
}

//////////////////////////////////////////////////////////
// a whole number of a field, checked with its limits
static long long read_num(const params &p,const string &name,const string &label,long long lo,long long hi)
{
    params::const_iterator it=p.find(name);
    size_t used=0;
    long long v=0;

    if(it==p.end() || it->second.empty())
        throw invalid_argument(label+" is missing");

    try
    {
        v=stoll(it->second,&used);
    }
    catch(const exception &)
    {
        throw invalid_argument(label+" must be a whole number");
    }

    if(used!=it->second.size())
        throw invalid_argument(label+" must be a whole number");

    if(v<lo || v>hi)
        throw invalid_argument(label+" must be between "+to_string(lo)+" and "+to_string(hi));

    return v;
}

//////////////////////////////////////////////////////////
// key and value are one word (the same rule as the CLI and the workload file)
static string read_word(const params &p,const string &name,const string &label)
{
    params::const_iterator it=p.find(name);
    size_t i;

    if(it==p.end() || it->second.empty())
        throw invalid_argument(label+" must not be empty.");

    for(i=0;i<it->second.size();i++)
        if(isspace(static_cast<unsigned char>(it->second[i])))
            throw invalid_argument(label+" must be one word (no spaces).");

    return it->second;
}

//////////////////////////////////////////////////////////
static PolicyType read_policy(const params &p)
{
    params::const_iterator it=p.find("policy");

    if(it!=p.end())
    {
        if(it->second=="FIFO")      return PolicyType::FIFO;
        if(it->second=="LRU")       return PolicyType::LRU;
        if(it->second=="LFU")       return PolicyType::LFU;
        if(it->second=="ADAPTIVE")  return PolicyType::ADAPTIVE;
    }

    throw invalid_argument("policy must be FIFO, LRU, LFU or ADAPTIVE");
}

//////////////////////////////////////////////////////////
static AdaptiveConfig read_config(const params &p)
{
    AdaptiveConfig c;

    c.windowSize=static_cast<size_t>(read_num(p,"w","Window W",1,100000));
    c.interval=static_cast<size_t>(read_num(p,"e","Interval E",1,100000));

    return c;
}

//////////////////////////////////////////////////////////
// a new empty cache of any policy (ADAPTIVE uses W and E of the page)
static unique_ptr<ICache> make_cache(const params &p,PolicyType policy,size_t capacity)
{
    if(policy==PolicyType::ADAPTIVE)
        return make_unique<AdaptiveCache>(capacity,read_config(p));

    return CacheFactory::create(policy,capacity);
}

//////////////////////////////////////////////////////////
static size_t read_capacity(const params &p)
{
    return CacheFactory::checkedCapacity(read_num(p,"capacity","Capacity",1,1000000));
}

//////////////////////////////////////////////////////////
// the same three workloads as in the CLI (GENERATE) with the same writes
static vector<Request> make_requests(const params &p,int workload)
{
    size_t count=static_cast<size_t>(read_num(p,"requests","Requests",1,1000000));
    size_t hot=static_cast<size_t>(read_num(p,"hot","Hot set size",1,100000));
    size_t phase=static_cast<size_t>(read_num(p,"phase","Phase length",1,1000000));
    uint64_t seed=static_cast<uint64_t>(read_num(p,"seed","Seed",0,2000000000));

    if(workload==0)
        return WorkloadGenerator::repeatedHotSetWithWrites(count,hot,seed);

    if(workload==1)
        return WorkloadGenerator::hotSetScanHotSetWithWrites(count,hot,seed);

    return WorkloadGenerator::changingHotSetWithWrites(count,hot,phase,seed);
}

//////////////////////////////////////////////////////////
static const char *workload_name(int w)
{
    if(w==0)
        return "Repeated Hot Set";

    if(w==1)
        return "Sequential Scan";

    return "Changing Hot Set";
}

//////////////////////////////////////////////////////////
// runs ONE request of a workload on the cache and describes what happened
// (HIT / MISS / EVICTION), the same words as the buttons GET, PUT and REMOVE
static string apply_request(ICache &c,const Request &r)
{
    if(r.op==Request::Op::GET)
    {
        if(c.get(r.key))
            return "GET "+r.key+"  ->  HIT";

        return "GET "+r.key+"  ->  MISS";
    }

    if(r.op==Request::Op::PUT)
    {
        PutResult result=c.put(r.key,r.value);

        if(result.evictedKey)
            return "PUT "+r.key+"  ->  inserted   |   EVICTION: "+*result.evictedKey;

        if(result.inserted)
            return "PUT "+r.key+"  ->  inserted";

        return "PUT "+r.key+"  ->  value updated";
    }

    if(c.remove(r.key))
        return "REMOVE "+r.key+"  ->  removed (not an eviction)";

    return "REMOVE "+r.key+"  ->  not found";
}

//////////////////////////////////////////////////////////
//                    parse_form, json_str
//////////////////////////////////////////////////////////
static int hex_value(char c)
{
    if(c>='0' && c<='9') return c-'0';
    if(c>='a' && c<='f') return c-'a'+10;
    if(c>='A' && c<='F') return c-'A'+10;

    return -1;
}

//////////////////////////////////////////////////////////
static string url_decode(const string &s)
{
    string r;
    size_t i;

    for(i=0;i<s.size();i++)
    {
        if(s[i]=='+')
            r+=' ';
        else if(s[i]=='%' && i+2<s.size() && hex_value(s[i+1])>=0 && hex_value(s[i+2])>=0)
        {
            r+=static_cast<char>(hex_value(s[i+1])*16+hex_value(s[i+2]));
            i+=2;
        }
        else
            r+=s[i];
    }

    return r;
}

//////////////////////////////////////////////////////////
params parse_form(const string &body)
{
    params r;
    size_t start=0;
    size_t amp,eq;
    string part;

    while(start<=body.size())
    {
        amp=body.find('&',start);
        if(amp==string::npos)
            amp=body.size();

        part=body.substr(start,amp-start);
        eq=part.find('=');

        if(eq!=string::npos)
            r[url_decode(part.substr(0,eq))]=url_decode(part.substr(eq+1));
        else if(!part.empty())
            r[url_decode(part)]="";

        start=amp+1;
    }

    return r;
}

//////////////////////////////////////////////////////////
// how many bytes the UTF-8 character at s[i] has (0 = not valid UTF-8)
static size_t utf8_len(const string &s,size_t i)
{
    unsigned char c=static_cast<unsigned char>(s[i]);
    size_t n,k;

    if(c<0x80)
        return 1;

    if(c>=0xC2 && c<=0xDF)
        n=2;
    else if(c>=0xE0 && c<=0xEF)
        n=3;
    else if(c>=0xF0 && c<=0xF4)
        n=4;
    else
        return 0;

    if(i+n>s.size())
        return 0;

    for(k=1;k<n;k++)
        if((static_cast<unsigned char>(s[i+k]) & 0xC0)!=0x80)
            return 0;

    return n;
}

//////////////////////////////////////////////////////////
string json_str(const string &s)
{
    string r="\"";
    size_t i=0;
    size_t n,k;
    char t[8];

    while(i<s.size())
    {
        unsigned char c=static_cast<unsigned char>(s[i]);

        if(c=='"')
            r+="\\\"";
        else if(c=='\\')
            r+="\\\\";
        else if(c=='\n')
            r+="\\n";
        else if(c=='\r')
            r+="\\r";
        else if(c=='\t')
            r+="\\t";
        else if(c<0x20)
        {
            snprintf(t,sizeof(t),"\\u%04x",static_cast<unsigned>(c));
            r+=t;
        }
        else if(c<0x80)
            r+=static_cast<char>(c);
        else
        {
            n=utf8_len(s,i);

            if(n==0)
                r+='?';                      // not valid UTF-8 : the page could not read it
            else
            {
                for(k=0;k<n;k++)
                    r+=s[i+k];
                i+=n-1;
            }
        }

        i++;
    }

    return r+"\"";
}

//////////////////////////////////////////////////////////
//                    web_app
//////////////////////////////////////////////////////////
void web_app::say(const string &text,const string &c)
{
    msg=text;
    color=c;
}

//////////////////////////////////////////////////////////
void web_app::need_cache() const
{
    if(!cache)
        throw invalid_argument("Create a cache first.");
}

//////////////////////////////////////////////////////////
// every policy change of the adaptive cache is written in the log
void web_app::set_callback()
{
    AdaptiveCache *a=dynamic_cast<AdaptiveCache*>(cache.get());

    if(a==nullptr)
        return;

    a->setSwitchCallback([this](PolicyType from,PolicyType to,const EvaluationResult &r)
    {
        logs.push_back("Policy change: "+name_of(from)+" -> "+name_of(to)
                       +"   (shadow FIFO hits="+num(r.fifo.hits)
                       +", shadow LRU hits="+num(r.lru.hits)+")");
    });
}

//////////////////////////////////////////////////////////
// CREATE : capacity is checked by CacheFactory::checkedCapacity
void web_app::do_create(const params &p)
{
    PolicyType policy=read_policy(p);
    size_t capacity=read_capacity(p);

    cache=make_cache(p,policy,capacity);        // the old cache stays if this throws
    set_callback();

    say("Cache created successfully ("+name_of(policy)+", capacity "+to_string(capacity)+").","blue");
    logs.push_back("CREATE "+to_string(capacity)+" "+name_of(policy));
}

//////////////////////////////////////////////////////////
// MODE : entries, their order and the statistics are kept
void web_app::do_mode(const params &p)
{
    PolicyType target=read_policy(p);
    unique_ptr<ICache> fresh;

    need_cache();

    if(target==cache->policy())
    {
        say("Cache is already using this policy.","yellow");
        return;
    }

    if(target==PolicyType::ADAPTIVE)
    {
        unique_ptr<AdaptiveCache> a=make_unique<AdaptiveCache>(cache->capacity(),read_config(p));

        a->adoptState(*cache);
        fresh=std::move(a);
    }
    else
        fresh=CacheFactory::convert(*cache,target);

    cache=std::move(fresh);
    set_callback();

    say("Policy changed successfully to "+name_of(target)+".","blue");
    logs.push_back("MODE "+name_of(target));
}

//////////////////////////////////////////////////////////
void web_app::do_get(const params &p)
{
    string key;
    optional<string> value;

    need_cache();
    key=read_word(p,"key","Key");

    value=cache->get(key);

    if(value)
        say("GET "+key+"  ->  HIT   (value = "+*value+")","green");
    else
        say("GET "+key+"  ->  MISS   (NOT FOUND)","red");

    logs.push_back(msg);
}

//////////////////////////////////////////////////////////
void web_app::do_put(const params &p)
{
    string key,value;
    PutResult result;

    need_cache();
    key=read_word(p,"key","Key");
    value=read_word(p,"value","Value");

    result=cache->put(key,value);

    if(result.evictedKey)
        say("PUT "+key+"  ->  inserted   |   EVICTION: "+*result.evictedKey,"yellow");
    else if(result.inserted)
        say("PUT "+key+"  ->  inserted","blue");
    else
        say("PUT "+key+"  ->  value updated","blue");

    logs.push_back(msg);
}

//////////////////////////////////////////////////////////
void web_app::do_remove(const params &p)
{
    string key;

    need_cache();
    key=read_word(p,"key","Key");

    if(cache->remove(key))
        say("REMOVE "+key+"  ->  removed (not an eviction)","blue");
    else
        say("REMOVE "+key+"  ->  not found","yellow");

    logs.push_back(msg);
}

//////////////////////////////////////////////////////////
void web_app::do_clear()
{
    need_cache();

    cache->clear();

    say("Cache cleared (statistics reset).","blue");
    logs.push_back("CLEAR");
}

//////////////////////////////////////////////////////////
// REPLAY : the workload runs on the real cache, the numbers are only of this run
void web_app::do_run(const params &p)
{
    const size_t max_trace=300;
    int w=static_cast<int>(read_num(p,"workload","Workload",0,2));
    vector<Request> requests;
    CacheStats before,after,run;
    size_t i;

    need_cache();
    requests=make_requests(p,w);

    before=cache->stats();

    // the same work as Replayer::run, but every request is shown in the log
    // (HIT / MISS / EVICTION); only the first max_trace lines are written
    for(i=0;i<requests.size();i++)
    {
        string line=apply_request(*cache,requests[i]);

        if(i<max_trace)
            logs.push_back("#"+to_string(i+1)+"  "+line);
        else if(i==max_trace)
            logs.push_back("... (the trace shows the first "+to_string(max_trace)
                           +" requests only, the numbers below count all of them)");
    }

    after=cache->stats();

    run.hits=after.hits-before.hits;
    run.misses=after.misses-before.misses;
    run.evictions=after.evictions-before.evictions;

    say("Workload '"+string(workload_name(w))+"' finished: "+to_string(requests.size())
        +" requests, hits "+num(run.hits)+", misses "+num(run.misses)
        +", evictions "+num(run.evictions)+", hit rate "+two(percent(run))+"%","blue");

    logs.push_back(msg);
}

//////////////////////////////////////////////////////////
// COMPARE : every policy runs on its own new cache (the main cache is not touched),
// the chart shows the hit rate of the real runs
void web_app::do_compare(const params &p)
{
    PolicyType policies[4]={PolicyType::FIFO,PolicyType::LRU,PolicyType::LFU,PolicyType::ADAPTIVE};
    size_t capacity=read_capacity(p);
    string groups,rates,line;
    vector<Request> requests;
    unique_ptr<ICache> test;
    AdaptiveCache *a;
    double rate;
    int g,s;

    for(g=0;g<3;g++)
    {
        requests=make_requests(p,g);
        line=string(workload_name(g))+":";

        if(g>0)
        {
            groups+=",";
            rates+=",";
        }

        groups+=json_str(workload_name(g));
        rates+="[";

        for(s=0;s<4;s++)
        {
            test=make_cache(p,policies[s],capacity);
            Replayer::run(*test,requests);

            rate=percent(test->stats());
            line+="   "+name_of(policies[s])+" "+two(rate)+"%";

            a=dynamic_cast<AdaptiveCache*>(test.get());
            if(a!=nullptr)
                line+=" (changes: "+num(a->switches())+")";

            if(s>0)
                rates+=",";
            rates+=two(rate);
        }

        rates+="]";
        logs.push_back(line);
    }

    chart="{\"groups\":["+groups+"],\"series\":[\"FIFO\",\"LRU\",\"LFU\",\"ADAPTIVE\"],\"rates\":["+rates+"]}";

    say("Comparison completed (capacity "+to_string(capacity)+", "
        +to_string(read_num(p,"requests","Requests",1,1000000))+" requests, seed "
        +to_string(read_num(p,"seed","Seed",0,2000000000))+").","blue");
}

//////////////////////////////////////////////////////////
// the live view : what the cache really holds
string web_app::state_json() const
{
    vector<Entry> entries;
    vector<FreqEntry> freq;
    PolicyType shown;
    const AdaptiveCache *a;
    const LfuCache *lfu;
    string r,note;
    size_t i;

    if(!cache)
        return "{\"has\":false}";

    entries=cache->snapshot();
    shown=cache->policy();
    a=dynamic_cast<const AdaptiveCache*>(cache.get());

    if(a!=nullptr)
        shown=a->activePolicy();           // the order is the one of the policy that is really used

    r="{\"has\":true";
    r+=",\"mode\":"+json_str(name_of(cache->policy()));
    r+=",\"size\":"+to_string(cache->size());
    r+=",\"capacity\":"+to_string(cache->capacity());
    r+=",\"active\":"+json_str(a!=nullptr ? name_of(shown) : "");
    r+=",\"order\":"+json_str(order_text(shown));
    r+=",\"hits\":"+num(cache->stats().hits);
    r+=",\"misses\":"+num(cache->stats().misses);
    r+=",\"evictions\":"+num(cache->stats().evictions);
    r+=",\"rate\":"+json_str(two(percent(cache->stats())));

    if(a!=nullptr)
        r+=",\"adaptive\":{\"switches\":"+num(a->switches())
           +",\"evaluations\":"+num(a->evaluations())
           +",\"gets\":"+num(a->gets())
           +",\"w\":"+to_string(a->config().windowSize)
           +",\"e\":"+to_string(a->config().interval)+"}";
    else
        r+=",\"adaptive\":null";

    lfu=dynamic_cast<const LfuCache*>(cache.get());
    if(lfu!=nullptr)
        freq=lfu->frequencySnapshot();      // same order as snapshot()

    r+=",\"rows\":[";

    for(i=0;i<entries.size();i++)
    {
        note="";
        if(i==0)
            note=first_note(shown);
        if(i==entries.size()-1)
            note=(i==0) ? first_note(shown)+" / next victim" : "next victim";

        if(i>0)
            r+=",";

        r+="{\"key\":"+json_str(entries[i].key);
        r+=",\"value\":"+json_str(entries[i].value);
        r+=",\"freq\":"+json_str(lfu!=nullptr ? num(freq[i].frequency) : "-");
        r+=",\"note\":"+json_str(note);
        r+=",\"victim\":"+string(i==entries.size()-1 ? "true" : "false")+"}";
    }

    return r+"]}";
}

//////////////////////////////////////////////////////////
string web_app::handle(const string &cmd,const params &p)
{
    bool ok=true;
    string r;
    size_t i;

    logs.clear();
    msg="";
    color="blue";
    chart="";

    try
    {
        if(cmd=="create")           do_create(p);
        else if(cmd=="mode")        do_mode(p);
        else if(cmd=="get")         do_get(p);
        else if(cmd=="put")         do_put(p);
        else if(cmd=="remove")      do_remove(p);
        else if(cmd=="clear")       do_clear();
        else if(cmd=="run")         do_run(p);
        else if(cmd=="compare")     do_compare(p);
        else if(cmd!="state")       throw invalid_argument("unknown command: "+cmd);
    }
    catch(const exception &e)
    {
        ok=false;
        say(e.what(),"red");
        logs.push_back("Error: "+msg);
    }

    r="{\"ok\":"+string(ok ? "true" : "false");
    r+=",\"msg\":"+json_str(msg);
    r+=",\"color\":"+json_str(color);
    r+=",\"log\":[";

    for(i=0;i<logs.size();i++)
    {
        if(i>0)
            r+=",";
        r+=json_str(logs[i]);
    }

    r+="],\"state\":"+state_json();

    if(!chart.empty())
        r+=",\"chart\":"+chart;

    return r+"}";
}

} // namespace cham::web
