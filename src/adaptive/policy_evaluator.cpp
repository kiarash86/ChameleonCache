// evaluate the window with two shadow caches (FIFO and LRU)
#include "cham/adaptive/policy_evaluator.hpp"

#include "cham/core/fifo_cache.hpp"
#include "cham/core/lru_cache.hpp"

#include <stdexcept>

using namespace std;
using namespace cham::core;

namespace cham::adaptive
{

//////////////////////////////////////////////////////////
EvaluationResult PolicyEvaluator::evaluate(const vector<string> &window,
                                           size_t capacity,
                                           PolicyType current)
{
    EvaluationResult r;
    size_t i;

    if(current!=PolicyType::FIFO && current!=PolicyType::LRU)
        throw invalid_argument("current policy must be FIFO or LRU");

    // two new and empty shadows, same capacity as the real cache
    FifoCache shadowFifo(capacity);
    LruCache shadowLru(capacity);

    // both get in the head the same keys in the same order
    // after a miss we put the key (cache-aside), otherwise a shadow
    // stays empty and never gets a hit
    for(i=0;i<window.size();i++)
    {
        if(!shadowFifo.get(window[i]).has_value())
            shadowFifo.put(window[i],"1");

        if(!shadowLru.get(window[i]).has_value())
            shadowLru.put(window[i],"1");
    }

    r.fifo=shadowFifo.stats();
    r.lru=shadowLru.stats();

    // both got the same number of GETs, so comparing hits
    // is the same as comparing hit rates
    if(r.fifo.hits>r.lru.hits)
        r.winner=PolicyType::FIFO;
    else if(r.lru.hits>r.fifo.hits)
        r.winner=PolicyType::LRU;
    else
        r.winner=current;       // equal hits : the current policy stays

    return r;
}

}