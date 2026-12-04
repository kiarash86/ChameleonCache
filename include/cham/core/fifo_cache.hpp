#pragma once
#include "cham/core/ListBackedCache.hpp"

namespace cham::core {
class FifoCache final : public ListBackedCache {
public:
    explicit FifoCache(std::size_t capacity) : ListBackedCache(capacity) {}
    [[nodiscard]] PolicyType policy() const override { return PolicyType::FIFO; }
protected:
    void onHit(Node*) override {}
};
} // namespace cham::core
