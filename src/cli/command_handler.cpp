#include "cham/cli/command_handler.hpp"
#include "cham/report/comparison_report.hpp"
#include "cham/adaptive/adaptive_cache.hpp"
#include "cham/core/cache_factory.hpp"

#include "cham/workload/workload_generator.hpp"
#include "cham/workload/workload_io.hpp"
#include "cham/workload/replayer.hpp"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <algorithm>
#include <cctype>
#include <vector>

namespace cham::cli {

namespace {

cham::core::PolicyType parsePolicy(const std::string& name) {
    std::string policy = name;

    std::transform(policy.begin(), policy.end(), policy.begin(),
        [](unsigned char ch) {
            return static_cast<char>(std::toupper(ch));
        });

    if (policy == "FIFO") return cham::core::PolicyType::FIFO;
    if (policy == "LRU") return cham::core::PolicyType::LRU;
    if (policy == "LFU") return cham::core::PolicyType::LFU;
    if (policy == "ADAPTIVE") return cham::core::PolicyType::ADAPTIVE;

    throw std::invalid_argument(
        "Unknown policy: " + name +
        " (expected FIFO, LRU, LFU or ADAPTIVE)");
}

const char* policyName(cham::core::PolicyType policy) {
    switch (policy) {
        case cham::core::PolicyType::FIFO: return "FIFO";
        case cham::core::PolicyType::LRU: return "LRU";
        case cham::core::PolicyType::LFU: return "LFU";
        case cham::core::PolicyType::ADAPTIVE: return "ADAPTIVE";
    }
    return "UNKNOWN";
}

// Describes the order of DISPLAY: the first line is the newest/most useful
// entry and the last line is the next eviction victim (decisions.md, items 1, 13).
const char* orderDescription(cham::core::PolicyType policy) {
    switch (policy) {
        case cham::core::PolicyType::FIFO:
            return "insertion order (FIFO), newest first";
        case cham::core::PolicyType::LRU:
            return "recency order (LRU), most recently used first";
        case cham::core::PolicyType::LFU:
            return "frequency order (LFU), most frequently used first";
        case cham::core::PolicyType::ADAPTIVE:
            break;
    }
    return "unknown order";
}

// Parses a non-negative whole number; rejects empty text, signs and suffixes.
std::size_t parseCount(const std::string& text, const char* what) {
    if (text.empty() ||
        text.find_first_not_of("0123456789") != std::string::npos)
        throw std::invalid_argument(std::string("Invalid ") + what + ": " + text);

    std::size_t used = 0;
    unsigned long long value = 0;

    try {
        value = std::stoull(text, &used);
    } catch (const std::out_of_range&) {
        throw std::invalid_argument(std::string(what) + " is too large: " + text);
    }

    return static_cast<std::size_t>(value);
}

// Parses the capacity argument of CREATE. Text such as "abc" or "5x" is
// rejected with a clear message (it used to give a bare "stoll" error, or
// silently use the numeric prefix), and so are numbers that do not fit.
std::size_t parseCapacity(const std::string& text) {
    const bool negative = !text.empty() && text.front() == '-';
    const std::size_t firstDigit = negative ? 1 : 0;

    if (text.size() == firstDigit ||
        text.find_first_not_of("0123456789", firstDigit) != std::string::npos)
        throw std::invalid_argument(
            "Invalid capacity: " + text + " (expected a positive whole number)");

    long long value = 0;

    try {
        value = std::stoll(text);
    } catch (const std::out_of_range&) {
        throw std::invalid_argument(
            negative ? std::string("capacity must be a positive integer")
                     : "capacity is too large: " + text);
    }

    return cham::core::CacheFactory::checkedCapacity(value);
}

} // namespace

CommandHandler::CommandHandler() = default;

std::uint64_t CommandHandler::seed() const {
    return seed_;
}

void CommandHandler::execute(const std::string& line, std::ostream& output) {
    try {
        const Command command = CommandParser::parse(line);

        if (command.name.empty())
            return;

        dispatch(command, output);
    } catch (const std::exception& error) {
        output << "Error: " << error.what() << '\n';
    }
}

// Finds the handler of a command. Commands that work on the cache get a clear
// error when no cache exists yet; SEED and GENERATE do not need a cache (the
// seed belongs to the workload generator, not to the cache).
void CommandHandler::dispatch(const Command& command, std::ostream& output) {
    using Handler = void (CommandHandler::*)(const Arguments&, std::ostream&);

    struct Entry {
        const char* name;
        Handler handler;
        bool needsCache;
    };

    static const Entry commands[] = {
        {"CREATE", &CommandHandler::handleCreate, false},
        {"SEED", &CommandHandler::handleSeed, false},
        {"GENERATE", &CommandHandler::handleGenerate, false},
        {"PUT", &CommandHandler::handlePut, true},
        {"GET", &CommandHandler::handleGet, true},
        {"REMOVE", &CommandHandler::handleRemove, true},
        {"CLEAR", &CommandHandler::handleClear, true},
        {"DISPLAY", &CommandHandler::handleDisplay, true},
        {"STATS", &CommandHandler::handleStats, true},
        {"COMPARE", &CommandHandler::handleCompare, true},
        {"REPLAY", &CommandHandler::handleReplay, true},
        {"MODE", &CommandHandler::handleMode, true},
    };

    if (command.name == "EXIT") {
        output << "Goodbye!\n";
        return;
    }

    for (const Entry& entry : commands) {
        if (command.name != entry.name)
            continue;

        if (entry.needsCache && !cache_)
            throw std::runtime_error("Create a cache first.");

        (this->*entry.handler)(command.arguments, output);
        return;
    }

    throw std::invalid_argument("Unknown command: " + command.name);
}

void CommandHandler::handleCreate(const Arguments& args, std::ostream& output) {
    if (args.empty() || args.size() > 2)
        throw std::invalid_argument("Usage: CREATE <capacity> [FIFO|LRU|LFU|ADAPTIVE]");

    std::size_t capacity = parseCapacity(args[0]);

    // The policy is optional; the default is FIFO (decisions.md, item 29).
    auto policy = args.size() == 2 ? parsePolicy(args[1]) : cham::core::PolicyType::FIFO;

    if (policy == cham::core::PolicyType::ADAPTIVE) {
        cache_ = std::make_unique<cham::adaptive::AdaptiveCache>(capacity);
    } else {
        cache_ = cham::core::CacheFactory::create(policy, capacity);
    }

    output << "Cache created successfully.\n";
}

void CommandHandler::handleSeed(const Arguments& args, std::ostream& output) {
    if (args.size() != 1)
        throw std::invalid_argument("Usage: SEED <number>");

    const std::string& text = args[0];

    if (text.empty() || text.find_first_not_of("0123456789") != std::string::npos)
        throw std::invalid_argument("Invalid seed: " + text +
                                    " (expected a non-negative whole number)");

    unsigned long long value = 0;

    try {
        value = std::stoull(text);
    } catch (const std::out_of_range&) {
        throw std::invalid_argument("seed is too large: " + text);
    }

    seed_ = static_cast<std::uint64_t>(value);
    output << "Seed set to " << seed_ << '\n';
}

void CommandHandler::handleGenerate(const Arguments& args, std::ostream& output) {
    const char* usage = "Usage: GENERATE HOTSET <requests> <hot-set-size> <file> | "
                        "SCAN <requests> <hot-set-size> <file> | "
                        "CHANGING <requests> <hot-set-size> <phase-length> <file>";

    if (args.empty())
        throw std::invalid_argument(usage);

    std::string pattern = args[0];
    std::transform(pattern.begin(), pattern.end(), pattern.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });

    std::vector<cham::workload::Request> requests;
    std::string filename;

    if (pattern == "HOTSET" && args.size() == 4) {
        requests = cham::workload::WorkloadGenerator::repeatedHotSetWithWrites(
            parseCount(args[1], "request count"), parseCount(args[2], "hot set size"), seed_);
        filename = args[3];
    } else if (pattern == "SCAN" && args.size() == 4) {
        // Hot Set, then Scan, then Hot Set again (project text).
        requests = cham::workload::WorkloadGenerator::hotSetScanHotSetWithWrites(
            parseCount(args[1], "request count"), parseCount(args[2], "hot set size"), seed_);
        filename = args[3];
    } else if (pattern == "CHANGING" && args.size() == 5) {
        requests = cham::workload::WorkloadGenerator::changingHotSetWithWrites(
            parseCount(args[1], "request count"), parseCount(args[2], "hot set size"),
            parseCount(args[3], "phase length"), seed_);
        filename = args[4];
    } else {
        throw std::invalid_argument(usage);
    }

    cham::workload::WorkloadIO::save(filename, requests);

    output << "Workload generated successfully.\n";
    output << "Pattern: " << pattern << '\n';
    output << "Seed: " << seed_ << '\n';
    output << "Requests written: " << requests.size() << '\n';
    output << "File: " << filename << '\n';
}

void CommandHandler::handlePut(const Arguments& args, std::ostream& output) {
    if (args.size() < 2)
        throw std::invalid_argument("Usage: PUT <key> <value>  (a value with spaces may be "
                                    "written without or inside \"quotes\")");

    // Several words without quotes are joined with one space.
    std::string value = args[1];
    for (std::size_t i = 2; i < args.size(); ++i)
        value += ' ' + args[i];

    auto result = cache_->put(args[0], value);

    output << "OK";

    if (result.evictedKey)
        output << "  (evicted " << *result.evictedKey << ')';

    output << '\n';
}

void CommandHandler::handleGet(const Arguments& args, std::ostream& output) {
    if (args.size() != 1)
        throw std::invalid_argument("Usage: GET <key>");

    auto value = cache_->get(args[0]);

    if (value)
        output << "HIT: " << *value << '\n';
    else
        output << "MISS: key not found\n";
}

void CommandHandler::handleRemove(const Arguments& args, std::ostream& output) {
    if (args.size() != 1)
        throw std::invalid_argument("Usage: REMOVE <key>");

    output << (cache_->remove(args[0]) ? "OK  (removed)\n" : "NOT PRESENT (no change)\n");
}

void CommandHandler::handleClear(const Arguments& args, std::ostream& output) {
    if (!args.empty())
        throw std::invalid_argument("Usage: CLEAR");

    cache_->clear();
    output << "Cache cleared. Statistics were reset.\n";
}

void CommandHandler::handleDisplay(const Arguments& args, std::ostream& output) {
    if (!args.empty())
        throw std::invalid_argument("Usage: DISPLAY");

    auto entries = cache_->snapshot();

    // For ADAPTIVE the order is the one of the policy that is really used.
    auto shown = cache_->policy();
    output << "Mode: " << policyName(shown);

    if (auto* adaptive = dynamic_cast<cham::adaptive::AdaptiveCache*>(cache_.get())) {
        shown = adaptive->activePolicy();
        output << " (active: " << policyName(shown) << ')';
    }

    output << '\n';
    output << "Order: " << orderDescription(shown) << "; the last entry is evicted next\n";
    output << "Cache (" << cache_->size() << "/" << cache_->capacity() << ")\n";

    for (const auto& entry : entries)
        output << entry.key << " : " << entry.value << '\n';
}

void CommandHandler::handleStats(const Arguments& args, std::ostream& output) {
    if (!args.empty())
        throw std::invalid_argument("Usage: STATS");

    const auto& stats = cache_->stats();

    output << "Mode: " << policyName(cache_->policy()) << '\n';
    output << "Capacity: " << cache_->capacity() << '\n';
    output << "Entries: " << cache_->size() << '\n';
    output << "Hits: " << stats.hits << '\n';
    output << "Misses: " << stats.misses << '\n';
    output << "Evictions: " << stats.evictions << '\n';

    output << "Hit rate: ";

    if (stats.hitRate())
        output << std::fixed << std::setprecision(2) << (*stats.hitRate() * 100.0) << "%\n";
    else
        output << "N/A\n";

    if (auto* adaptive = dynamic_cast<cham::adaptive::AdaptiveCache*>(cache_.get())) {
        output << "Active policy: " << policyName(adaptive->activePolicy()) << '\n';
        output << "Switches: " << adaptive->switches() << '\n';
        output << "Evaluations: " << adaptive->evaluations() << '\n';
    }
}

void CommandHandler::handleCompare(const Arguments& args, std::ostream& output) {
    if (args.size() != 1)
        throw std::invalid_argument("Usage: COMPARE <filename>");

    auto requests = cham::workload::WorkloadIO::load(args[0]);

    cham::report::ComparisonReport report;

    const cham::core::PolicyType policies[] = {cham::core::PolicyType::FIFO,
                                               cham::core::PolicyType::LRU,
                                               cham::core::PolicyType::LFU};

    // The main cache is never touched: every policy runs on its own new cache.
    for (auto policy : policies) {
        auto testCache = cham::core::CacheFactory::create(policy, cache_->capacity());

        cham::workload::Replayer::run(*testCache, requests);

        report.addResult(policy, testCache->stats());
    }

    // The adaptive cache is compared too, with its default W and E, and
    // its number of policy changes is shown.
    {
        cham::adaptive::AdaptiveCache adaptive(cache_->capacity());

        cham::workload::Replayer::run(adaptive, requests);

        report.addResult(cham::core::PolicyType::ADAPTIVE, adaptive.stats(), adaptive.switches());
    }

    output << "Comparison completed successfully.\n";
    output << report.toString();
}

void CommandHandler::handleReplay(const Arguments& args, std::ostream& output) {
    if (args.size() != 1)
        throw std::invalid_argument("Usage: REPLAY <filename>");

    auto requests = cham::workload::WorkloadIO::load(args[0]);

    // Statistics are cumulative for the whole cache, so the numbers of this
    // replay are the difference between the statistics before and after it.
    const cham::core::CacheStats before = cache_->stats();

    cham::workload::Replayer::run(*cache_, requests);

    const cham::core::CacheStats after = cache_->stats();

    cham::core::CacheStats run;
    run.hits = after.hits - before.hits;
    run.misses = after.misses - before.misses;
    run.evictions = after.evictions - before.evictions;

    output << "Replay completed successfully.\n";
    output << "Requests processed: " << requests.size() << '\n';
    output << "Hits: " << run.hits << '\n';
    output << "Misses: " << run.misses << '\n';
    output << "Evictions: " << run.evictions << '\n';

    output << "Hit rate: ";

    if (run.hitRate())
        output << std::fixed << std::setprecision(2) << (*run.hitRate() * 100.0) << "%\n";
    else
        output << "N/A\n";

    // Only the numbers above belong to this replay; STATS shows the totals.
    output << "Cache totals so far (all operations): hits " << after.hits << ", misses "
           << after.misses << ", evictions " << after.evictions << '\n';
}

void CommandHandler::handleMode(const Arguments& args, std::ostream& output) {
    if (args.size() != 1)
        throw std::invalid_argument("Usage: MODE <FIFO|LRU|LFU|ADAPTIVE>");

    auto target = parsePolicy(args[0]);

    if (target == cache_->policy()) {
        output << "Cache is already using this policy.\n";
        return;
    }

    // Both directions keep the entries, their order and the statistics
    // (decisions.md, items 5 and 23). The new cache is built first, so
    // if it throws, the current cache is unchanged.
    if (target == cham::core::PolicyType::ADAPTIVE) {
        auto newCache = std::make_unique<cham::adaptive::AdaptiveCache>(cache_->capacity());

        newCache->adoptState(*cache_);
        cache_ = std::move(newCache);
    } else {
        cache_ = cham::core::CacheFactory::convert(*cache_, target);
    }

    output << "Policy changed successfully.\n";
}

void CommandHandler::run(std::istream& input, std::ostream& output,
                         bool interactive) {
    std::string line;

    while (true) {
        if (interactive)
            output << "cache> " << std::flush;

        if (!std::getline(input, line))
            break;

        Command command;

        try {
            command = CommandParser::parse(line);
        } catch (const std::exception&) {
            // execute() parses the line again and prints the error.
        }

        execute(line, output);

        if (command.name == "EXIT")
            return;
    }

    // End of input (Ctrl+D) without EXIT.
    if (interactive)
        output << "\nEnd of input. Goodbye!\n";
}

} // namespace cham::cli
