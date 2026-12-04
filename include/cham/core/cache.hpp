#pragma once

#include <cstddef>
#include <optional>

namespace cham::core {

// Common contract for cache replacement policies.
// get() returns a copy and does not expose internal storage.
template <typename Key, typename Value>
class Cache {
public:
    virtual ~Cache() = default;

    [[nodiscard]] virtual std::size_t size() const noexcept = 0;
    [[nodiscard]] virtual std::size_t capacity() const noexcept = 0;
    [[nodiscard]] virtual bool empty() const noexcept = 0;
    [[nodiscard]] virtual bool contains(const Key& key) const = 0;

    virtual std::optional<Value> get(const Key& key) const = 0;
    virtual void put(const Key& key, const Value& value) = 0;
    virtual bool erase(const Key& key) = 0;
    virtual void clear() noexcept = 0;
};

}  // namespace cham::core
