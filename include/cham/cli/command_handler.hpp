#pragma once

#include "cham/cli/command_parser.hpp"
#include "cham/core/ICache.hpp"
#include "cham/core/cache_factory.hpp"

#include <cstdint>
#include <memory>
#include <string>

namespace cham::cli {

class CommandHandler {
public:
    bool execute(
        const Command& command,
        std::unique_ptr<cham::core::ICache>& cache,
        std::string& output
    );

private:
    std::uint64_t seed = 0;
};

}