#pragma once
#include <cstddef>
#include <string>

namespace cham::test {

// Deterministic keys with lengths on both sides of the small-string-optimization boundary
// (0 is the empty key; 15/16/17 straddle libstdc++'s inline limit, 22/23/24 libc++'s).
inline std::string keyOf(std::size_t index) {
    static const std::size_t lengths[] = {1, 2, 15, 16, 17, 23, 40, 0};
    const std::size_t length = lengths[index % (sizeof(lengths) / sizeof(lengths[0]))];
    if (length == 0) return std::string();
    std::string key = std::string(1, static_cast<char>('a' + index % 26)) + std::to_string(index);
    key.resize(length, 'x');
    return key;
}

// Values of varying length (0..40), so updates cross the inline/heap boundary both ways.
inline std::string valueOf(std::size_t seed) {
    return std::string(seed % 41, static_cast<char>('0' + seed % 10));
}
} // namespace cham::test
