#pragma once

#include "cham/cli/command_parser.hpp"
#include "cham/core/ICache.hpp"

#include <cstdint>
#include <iosfwd>
#include <memory>
#include <string>

namespace cham::cli {

// Executes text commands, owns the current cache and keeps the seed used by
// the workload commands.
class CommandHandler {
public:
    CommandHandler();

    void execute(const std::string& line, std::ostream& output);
    void run(std::istream& input, std::ostream& output);

    std::uint64_t seed() const;

private:
    std::unique_ptr<cham::core::ICache> cache_;
    std::uint64_t seed_ = 42;
};

} // namespace cham::cli
