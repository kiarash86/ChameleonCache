#pragma once
#include <cstdint>
#include <optional>

namespace cham::core {
struct CacheStats {
    std::uint64_t hits = 0;
    std::uint64_t misses = 0;
    std::uint64_t evictions = 0;

    [[nodiscard]] std::optional<double> hitRate() const noexcept {
        const auto total = hits + misses;
        if (total == 0) return std::nullopt;
        return static_cast<double>(hits) / static_cast<double>(total);
    }
    void reset() noexcept { hits = misses = evictions = 0; }
};
} // namespace cham::core
