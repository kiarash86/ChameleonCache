#pragma once
#include <optional>
#include <string>

namespace cham::core {
struct PutResult {
    bool inserted = false;
    std::optional<std::string> evictedKey;
};
} // namespace cham::core
