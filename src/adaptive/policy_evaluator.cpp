// Evaluates the window with two shadow caches (FIFO and LRU).
#include "cham/adaptive/policy_evaluator.hpp"

#include "cham/core/cache_factory.hpp"

#include <algorithm>
#include <memory>
#include <stdexcept>

using cham::core::CacheFactory;
using cham::core::ICache;
using cham::core::PolicyType;

namespace cham::adaptive {

EvaluationResult PolicyEvaluator::evaluate(const std::vector<std::string> &window,
                                           std::size_t capacity, PolicyType current) {
    EvaluationResult r;
    std::size_t i;

    if (current != PolicyType::FIFO && current != PolicyType::LRU)
        throw std::invalid_argument("current policy must be FIFO or LRU");

    // A real cache cannot have capacity 0.
    if (capacity == 0)
        throw std::invalid_argument("capacity must be positive");

    // Two new, empty shadows (made by the factory).
    // The window has window.size() GETs, so a shadow never holds more than that many
    // different keys. A shadow with min(capacity, window.size()) entries therefore never
    // evicts earlier than one with the full capacity, and its hits, misses and evictions
    // are exactly the same. Building the smaller shadow costs O(W) and does not depend
    // on the capacity of the real cache (decisions.md, item 39).
    // (at least 1, because an empty window would give capacity 0)
    const std::size_t shadowCapacity = std::max<std::size_t>(1, std::min(capacity, window.size()));

    std::unique_ptr<ICache> shadowFifo = CacheFactory::create(PolicyType::FIFO, shadowCapacity);
    std::unique_ptr<ICache> shadowLru = CacheFactory::create(PolicyType::LRU, shadowCapacity);

    // Both shadows get the same keys in the same order. After a miss the key is put
    // (cache-aside); otherwise a shadow would stay empty and never get a hit.
    for (i = 0; i < window.size(); i++) {
        if (!shadowFifo->get(window[i]).has_value())
            shadowFifo->put(window[i], "1");

        if (!shadowLru->get(window[i]).has_value())
            shadowLru->put(window[i], "1");
    }

    r.fifo = shadowFifo->stats();
    r.lru = shadowLru->stats();

    // Both shadows got the same number of GETs, so comparing hits is the same as
    // comparing hit rates.
    if (r.fifo.hits > r.lru.hits)
        r.winner = PolicyType::FIFO;
    else if (r.lru.hits > r.fifo.hits)
        r.winner = PolicyType::LRU;
    else
        r.winner = current; // equal hits: the current policy stays

    return r;
}

} // namespace cham::adaptive
