#pragma once
#include "cham/core/fifo_cache.hpp"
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
            case PolicyType::ADAPTIVE:
                throw std::invalid_argument("AdaptiveCache is provided by the adaptive module");
        }
        throw std::invalid_argument("Unknown cache policy");
    }
};
} // namespace cham::core
