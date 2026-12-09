#pragma once
#include "cham/core/fifo_cache.hpp"
#include "cham/core/lfu_cache.hpp"
#include "cham/core/lru_cache.hpp"
#include <cstddef>
#include <limits>
#include <memory>
#include <stdexcept>

namespace cham::core {
class CacheFactory {
public:
    // Creates an empty cache. Throws std::invalid_argument for capacity 0 and for ADAPTIVE
    // (provided by the adaptive module).
    [[nodiscard]] static std::unique_ptr<ICache> create(PolicyType policy, std::size_t capacity) {
        switch (policy) {
            case PolicyType::FIFO: return std::make_unique<FifoCache>(capacity);
            case PolicyType::LRU: return std::make_unique<LruCache>(capacity);
            case PolicyType::LFU: return std::make_unique<LfuCache>(capacity);
            case PolicyType::ADAPTIVE: break;
        }
        throw std::invalid_argument("AdaptiveCache is provided by the adaptive module");
    }

    // Builds a cache with policy `target` holding the same entries (same order), capacity
    // and statistics as `source`.
    //  * Into FIFO/LRU: snapshot order is kept (for an LFU source: hottest first, so the next
    //    LFU victim becomes the next FIFO/LRU victim). LFU frequencies are dropped.
    //  * Into LFU from FIFO/LRU: every entry gets frequency 1, order is kept.
    //  * LFU -> LFU keeps frequencies.
    [[nodiscard]] static std::unique_ptr<ICache> convert(const ICache& source, PolicyType target) {
        switch (target) {
            case PolicyType::FIFO: return convertTo<FifoCache>(source);
            case PolicyType::LRU: return convertTo<LruCache>(source);
            case PolicyType::LFU: return convertTo<LfuCache>(source);
            case PolicyType::ADAPTIVE: break;
        }
        throw std::invalid_argument("AdaptiveCache is provided by the adaptive module");
    }

    // Validates a user-supplied capacity (e.g. the argument of CREATE) before it is turned
    // into a std::size_t: casting a negative number directly would silently wrap around to
    // a gigantic capacity. Throws std::invalid_argument for values <= 0.
    [[nodiscard]] static std::size_t checkedCapacity(long long requested) {
        if (requested <= 0) throw std::invalid_argument("capacity must be a positive integer");
        if constexpr (sizeof(std::size_t) < sizeof(long long)) {
            constexpr auto kMax = std::numeric_limits<std::size_t>::max();
            if (static_cast<unsigned long long>(requested) > kMax)
                throw std::invalid_argument("capacity is too large");
        }
        return static_cast<std::size_t>(requested);
    }

private:
    template <typename CacheT>
    [[nodiscard]] static std::unique_ptr<ICache> convertTo(const ICache& source) {
        auto result = std::make_unique<CacheT>(source.capacity());
        result->assignFrom(source);
        return result;
    }
};
} // namespace cham::core
