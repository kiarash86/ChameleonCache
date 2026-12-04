#pragma once
#include "cham/core/CacheStats.hpp"
#include "cham/core/PolicyType.hpp"
#include "cham/core/PutResult.hpp"
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace cham::core {
struct Entry { std::string key; std::string value; };

class ICache {
public:
    virtual ~ICache() = default;
    [[nodiscard]] virtual std::optional<std::string> get(const std::string& key) = 0;
    [[nodiscard]] virtual PutResult put(const std::string& key, const std::string& value) = 0;
    [[nodiscard]] virtual bool remove(const std::string& key) = 0;
    [[nodiscard]] virtual std::vector<Entry> snapshot() const = 0;
    virtual void clear() = 0;
    [[nodiscard]] virtual std::size_t size() const = 0;
    [[nodiscard]] virtual std::size_t capacity() const = 0;
    [[nodiscard]] virtual const CacheStats& stats() const = 0;
    [[nodiscard]] virtual PolicyType policy() const = 0;

    [[nodiscard]] bool empty() const { return size() == 0; }
};
} // namespace cham::core
