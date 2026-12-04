#pragma once
#include "cham/core/ListBackedCache.hpp"

namespace cham::core {
class LruCache final : public ListBackedCache {
public:
    explicit LruCache(std::size_t capacity) : ListBackedCache(capacity) {}
    [[nodiscard]] PolicyType policy() const override { return PolicyType::LRU; }
protected:
    void onHit(Node* node) override { list_.moveToFront(node); }
    void onUpdate(Node* node) override { list_.moveToFront(node); }
};
} // namespace cham::core
