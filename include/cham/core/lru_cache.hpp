#pragma once
#include "cham/core/ListBackedCache.hpp"
#include <cstddef>

namespace cham::core {

// Least Recently Used: a successful GET or a PUT on an existing key makes the entry the
// most recently used one; the entry unused for the longest time is evicted first.
class LruCache final : public ListBackedCache {
public:
    explicit LruCache(std::size_t capacity) : ListBackedCache(capacity) {}
    [[nodiscard]] PolicyType policy() const override { return PolicyType::LRU; }

protected:
    void onHit(Node* node) noexcept override { touch(node); }
    void onUpdate(Node* node) noexcept override { touch(node); }
};
} // namespace cham::core
