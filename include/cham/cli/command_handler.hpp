#pragma once

#include "cham/cli/command_parser.hpp"
#include "cham/core/ICache.hpp"

#include <cstdint>
#include <iosfwd>
#include <memory>
#include <string>
#include <vector>

namespace cham::cli {

// Executes text commands, owns the current cache and keeps the seed used by
// the workload commands.
class CommandHandler {
public:
    CommandHandler();

    void execute(const std::string& line, std::ostream& output);
    // Reads and executes commands until EXIT or the end of the input. With
    // `interactive` it prints the prompt "cache> " before every line and a
    // message at the end of the input.
    void run(std::istream& input, std::ostream& output, bool interactive = false);

    std::uint64_t seed() const;

private:
    using Arguments = std::vector<std::string>;

    // One function per command; dispatch() finds the right one.
    void dispatch(const Command& command, std::ostream& output);

    void handleCreate(const Arguments& args, std::ostream& output);
    void handleSeed(const Arguments& args, std::ostream& output);
    void handleGenerate(const Arguments& args, std::ostream& output);
    void handlePut(const Arguments& args, std::ostream& output);
    void handleGet(const Arguments& args, std::ostream& output);
    void handleRemove(const Arguments& args, std::ostream& output);
    void handleClear(const Arguments& args, std::ostream& output);
    void handleDisplay(const Arguments& args, std::ostream& output);
    void handleStats(const Arguments& args, std::ostream& output);
    void handleCompare(const Arguments& args, std::ostream& output);
    void handleReplay(const Arguments& args, std::ostream& output);
    void handleMode(const Arguments& args, std::ostream& output);

    std::unique_ptr<cham::core::ICache> cache_;
    std::uint64_t seed_ = 42;
};

} // namespace cham::cli
