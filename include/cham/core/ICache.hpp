#pragma once
#include "cham/core/CacheStats.hpp"
#include "cham/core/PolicyType.hpp"
#include "cham/core/PutResult.hpp"
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace cham::core {
struct Entry {
    std::string key;
    std::string value;
};

// Common interface of all caches.
//
// Exception safety: the only exception the operations below can throw is std::bad_alloc
// (plus std::invalid_argument from the concrete classes' constructors/restore functions).
// Every operation is all-or-nothing: if it throws, the cache is exactly as it was before.
//
// Not thread-safe: external synchronization is required for concurrent use.
class ICache {
public:
    ICache() = default;
    ICache(const ICache&) = delete;
    ICache& operator=(const ICache&) = delete;
    virtual ~ICache() = default;

    // Commands. They change the cache (statistics, order, contents); the returned value
    // may be ignored.

    // Looks the key up. A hit is counted and the policy's bookkeeping is updated; a miss is
    // counted and nothing else changes.
    virtual std::optional<std::string> get(const std::string& key) = 0;
    // Inserts or updates. Updating never evicts. Inserting into a full cache first evicts one
    // entry (reported in PutResult::evictedKey) and counts one eviction.
    virtual PutResult put(const std::string& key, const std::string& value) = 0;
    // Removes the key if present; returns whether it was. Never counts as an eviction.
    virtual bool remove(const std::string& key) = 0;
    // Removes all entries and resets the statistics.
    virtual void clear() = 0;

    // Queries.

    // All entries; the last element is the next eviction victim (see decisions.md).
    [[nodiscard]] virtual std::vector<Entry> snapshot() const = 0;
    [[nodiscard]] virtual std::size_t size() const = 0;
    [[nodiscard]] virtual std::size_t capacity() const = 0;
    [[nodiscard]] virtual const CacheStats& stats() const = 0;
    [[nodiscard]] virtual PolicyType policy() const = 0;

    [[nodiscard]] bool empty() const { return size() == 0; }
};
} // namespace cham::core
