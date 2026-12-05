#pragma once
#include "cham/core/fifo_cache.hpp"
#include "cham/core/lfu_cache.hpp"
#include "cham/core/lru_cache.hpp"
#include <memory>
#include <stdexcept>

namespace cham::core {
class CacheFactory {
public:
    [[nodiscard]] static std::unique_ptr<ICache> create(PolicyType policy, std::size_t capacity) {
        switch (policy) {
            case PolicyType::FIFO: return std::make_unique<FifoCache>(capacity);
            case PolicyType::LRU: return std::make_unique<LruCache>(capacity);
            case PolicyType::LFU: return std::make_unique<LfuCache>(capacity);
            case PolicyType::ADAPTIVE:
                throw std::invalid_argument("AdaptiveCache is provided by the adaptive module");
        }
        throw std::invalid_argument("Unknown cache policy");
    }

    // Builds a cache with policy `target` holding the same entries (same order),
    // capacity and statistics as `source`. FIFO, LRU and LFU are valid targets.
    //  * Into FIFO/LRU: order is snapshot order (newest/MRU first; for an LFU source this
    //    means hottest first, so the next LFU victim becomes the next FIFO/LRU victim).
    //  * Into LFU from FIFO/LRU: every entry gets frequency 1, order is preserved.
    //  * LFU -> LFU keeps frequencies.
    [[nodiscard]] static std::unique_ptr<ICache> convert(const ICache& source, PolicyType target) {
        auto result = create(target, source.capacity());  // throws for ADAPTIVE
        if (target == PolicyType::LFU) {
            auto& lfu = static_cast<LfuCache&>(*result);
            if (const auto* from = dynamic_cast<const LfuCache*>(&source))
                lfu.restoreWithFrequencies(from->frequencySnapshot(), from->stats());
            else
                lfu.restore(source.snapshot(), source.stats());
        } else {
            static_cast<ListBackedCache&>(*result).restore(source.snapshot(), source.stats());
        }
        return result;
    }
};
} // namespace cham::core
