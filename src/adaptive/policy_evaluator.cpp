// evaluate the window with two shadow caches (FIFO and LRU)
#include "cham/adaptive/policy_evaluator.hpp"

#include "cham/core/cache_factory.hpp"

<<<<<<< HEAD
=======
#include <algorithm>
>>>>>>> origin/main
#include <memory>
#include <stdexcept>

using namespace std;
using namespace cham::core;

namespace cham::adaptive
{

//////////////////////////////////////////////////////////
EvaluationResult PolicyEvaluator::evaluate(const vector<string> &window,size_t capacity,PolicyType current)
{
    EvaluationResult r;
    size_t i;

    if(current!=PolicyType::FIFO && current!=PolicyType::LRU)
        throw invalid_argument("current policy must be FIFO or LRU");

<<<<<<< HEAD
    // two new and empty shadows (made by the factory), same capacity as the real cache
    unique_ptr<ICache> shadowFifo=CacheFactory::create(PolicyType::FIFO,capacity);
    unique_ptr<ICache> shadowLru=CacheFactory::create(PolicyType::LRU,capacity);
=======
    // a real cache cannot have capacity 0 (the shadows would not show it any more)
    if(capacity==0)
        throw invalid_argument("capacity must be positive");

    // two new and empty shadows (made by the factory)
    // The window has window.size() GETs, so a shadow never holds more than that many
    // different keys. A shadow with min(capacity, window.size()) entries therefore never
    // evicts earlier than one with the full capacity, and its hits, misses and evictions
    // are exactly the same. Building the smaller shadow costs O(W) and does not depend
    // on the capacity of the real cache (decisions.md, item 39).
    // (at least 1, because an empty window would give capacity 0)
    const size_t shadowCapacity=max<size_t>(1,min(capacity,window.size()));

    unique_ptr<ICache> shadowFifo=CacheFactory::create(PolicyType::FIFO,shadowCapacity);
    unique_ptr<ICache> shadowLru=CacheFactory::create(PolicyType::LRU,shadowCapacity);
>>>>>>> origin/main

    // both get in the head the same keys in the same order
    // after a miss we put the key (cache-aside), otherwise a shadow
    // stays empty and never gets a hit
    for(i=0;i<window.size();i++)
    {
        if(!shadowFifo->get(window[i]).has_value())
            shadowFifo->put(window[i],"1");

        if(!shadowLru->get(window[i]).has_value())
            shadowLru->put(window[i],"1");
    }

    r.fifo=shadowFifo->stats();
    r.lru=shadowLru->stats();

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