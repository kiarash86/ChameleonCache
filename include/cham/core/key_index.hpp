#pragma once
#include <algorithm>
#include <cstddef>
#include <string_view>
#include <unordered_map>

namespace cham::core {

// Hash index from a key to a value. The key is a std::string_view that points at the string
// stored inside the owning list node, so every key is stored exactly once.
// Rule: an index entry must be erased (or re-keyed with extract) BEFORE the node's key
// changes or the node is destroyed.
template <typename Mapped>
using KeyIndex = std::unordered_map<std::string_view, Mapped>;

// At most one entry per two buckets keeps the chains short, so a lookup normally follows a
// single pointer. (With the default load factor of 1.0 a full index averages ~0.9 entries per
// bucket and lookups measurably slow down once the index no longer fits in the CPU caches.)
inline constexpr float kIndexMaxLoadFactor = 0.5f;

// Upper bound for the entries reserved up front, so a huge capacity cannot allocate
// gigabytes before any entry exists.
inline constexpr std::size_t kMaxReservedEntries = std::size_t{1} << 20;

// Sizes the index for `capacity` entries. Reserving up front means the index never rehashes
// (a single O(n) pause) while the cache fills, for capacities up to kMaxReservedEntries.
template <typename Mapped>
void reserveForCapacity(KeyIndex<Mapped>& index, std::size_t capacity) {
    index.max_load_factor(kIndexMaxLoadFactor);
    index.reserve(std::min(capacity, kMaxReservedEntries));
}
} // namespace cham::core
