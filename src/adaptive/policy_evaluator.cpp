// evaluate the window with two shadow caches (FIFO and LRU)
#include "cham/adaptive/policy_evaluator.hpp"

#include "cham/core/cache_factory.hpp"

#include <memory>
#include <stdexcept>

using namespace std;
using cham::core::CacheFactory;
using cham::core::ICache;
using cham::core::PolicyType;

namespace cham::adaptive
{

namespace
{

//////////////////////////////////////////////////////////
// send the window to one shadow cache
// after a miss we insert the key (cache-aside),
// otherwise the shadow stays empty and never gets a hit
void replay(ICache &shadow,const vector<string> &window)
{
    size_t i;

    for(i=0;i<window.size();i++)
    {
        if(!shadow.get(window[i]).has_value())
            shadow.put(window[i],"1");
    }
}

}

//////////////////////////////////////////////////////////
EvaluationResult PolicyEvaluator::evaluate(const vector<string> &window,
                                           size_t capacity,
                                           PolicyType current)
{
    EvaluationResult r;
    unique_ptr<ICache> shadowFifo;
    unique_ptr<ICache> shadowLru;

    if(current!=PolicyType::FIFO && current!=PolicyType::LRU)
        throw invalid_argument("current policy must be FIFO or LRU");

    // two new and empty shadows, same capacity as the real cache
    shadowFifo=CacheFactory::create(PolicyType::FIFO,capacity);
    shadowLru=CacheFactory::create(PolicyType::LRU,capacity);

    replay(*shadowFifo,window);
    replay(*shadowLru,window);

    r.fifo=shadowFifo->stats();
    r.lru=shadowLru->stats();

    // both got the same number of GETs, so comparing hits
    // is the same as comparing hit rates
    // equal hits : the current policy stays
    r.winner=current;

    if(r.fifo.hits>r.lru.hits)
        r.winner=PolicyType::FIFO;
    else if(r.lru.hits>r.fifo.hits)
        r.winner=PolicyType::LRU;

    return r;
}

}
