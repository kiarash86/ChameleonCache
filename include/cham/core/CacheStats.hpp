#pragma once
#include <cstdint>
#include <optional>

namespace cham::core {
struct CacheStats {
    std::uint64_t hits = 0;
    std::uint64_t misses = 0;
    std::uint64_t evictions = 0;

    // Number of GET requests seen (hits + misses).
    [[nodiscard]] std::uint64_t requests() const noexcept { return hits + misses; }

    // Fractions in [0, 1]; std::nullopt ("N/A") before the first GET.
    [[nodiscard]] std::optional<double> hitRate() const noexcept {
        if (requests() == 0) return std::nullopt;
        return static_cast<double>(hits) / static_cast<double>(requests());
    }
    [[nodiscard]] std::optional<double> missRate() const noexcept {
        if (requests() == 0) return std::nullopt;
        return static_cast<double>(misses) / static_cast<double>(requests());
    }

    void reset() noexcept { hits = misses = evictions = 0; }
};
} // namespace cham::core
