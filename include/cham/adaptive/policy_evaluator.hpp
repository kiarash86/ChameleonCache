#pragma once

// Evaluator: replays the saved window on two shadow caches and finds the winner.

#include "cham/core/CacheStats.hpp"
#include "cham/core/PolicyType.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace cham::adaptive {

// Numbers of the two shadow caches (their own hits, misses, evictions)
// and the policy that must be used from now on.
struct EvaluationResult {
    cham::core::CacheStats fifo;
    cham::core::CacheStats lru;
    cham::core::PolicyType winner = cham::core::PolicyType::FIFO;
};

// It never touches the real cache, so the result depends only on the arguments
// (easy to test).
class PolicyEvaluator {
  public:
    // window  : saved GET keys, oldest first
    // capacity: capacity of the real cache. The shadows behave as if they had the same
    //           capacity, but are built with min(capacity, window size) entries,
    //           because they cannot see more different keys than that (the result
    //           is the same).
    // current : policy of the real cache (FIFO or LRU); it stays the winner when
    //           the hits are equal.
    [[nodiscard]] static EvaluationResult evaluate(const std::vector<std::string> &window,
                                                   std::size_t capacity,
                                                   cham::core::PolicyType current);
};

} // namespace cham::adaptive
