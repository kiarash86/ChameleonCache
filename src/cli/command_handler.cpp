#include "cham/cli/command_handler.hpp"
#include "cham/report/comparison_report.hpp"
#include "cham/adaptive/adaptive_cache.hpp"
#include "cham/core/cache_factory.hpp"

#include "cham/workload/workload_io.hpp"
#include "cham/workload/replayer.hpp"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <algorithm>
#include <cctype>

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

    throw std::invalid_argument("Unknown policy");
} // namespace

}

CommandHandler::CommandHandler() = default;

std::uint64_t CommandHandler::seed() const {
    return seed_;
}

void CommandHandler::execute(const std::string& line, std::ostream& output) {
    try {
        Command command = CommandParser::parse(line);
        const auto& args = command.arguments;

        if (command.name.empty()) return;

        if (command.name == "EXIT") {
            output << "Goodbye!\n";
            return;
        }

        if (command.name == "CREATE") {
            if (args.size() != 2)
                throw std::invalid_argument("Usage: CREATE <capacity> <policy>");

            long long requested = std::stoll(args[0]);
            std::size_t capacity =
                cham::core::CacheFactory::checkedCapacity(requested);

            auto policy = parsePolicy(args[1]);

            if (policy == cham::core::PolicyType::ADAPTIVE) {
                cache_ = std::make_unique<cham::adaptive::AdaptiveCache>(capacity);
            } else {
                cache_ = cham::core::CacheFactory::create(policy, capacity);
            }

            output << "Cache created successfully.\n";
            return;
        }

        if (!cache_)
            throw std::runtime_error("Create a cache first.");

        if (command.name == "PUT") {
            if (args.size() != 2)
                throw std::invalid_argument("Usage: PUT <key> <value>");

            auto result = cache_->put(args[0], args[1]);

            output << "OK";

            if (result.evictedKey)
                output << " | Evicted: " << *result.evictedKey;

            output << '\n';
            return;
        }

        if (command.name == "GET") {
            if (args.size() != 1)
                throw std::invalid_argument("Usage: GET <key>");

            auto value = cache_->get(args[0]);

            if (value)
                output << *value << '\n';
            else
                output << "NOT FOUND\n";

            return;
        }

        if (command.name == "REMOVE") {
            if (args.size() != 1)
                throw std::invalid_argument("Usage: REMOVE <key>");

            output << (cache_->remove(args[0]) ? "Removed\n" : "Not found\n");
            return;
        }

        if (command.name == "CLEAR") {
            if (!args.empty())
                throw std::invalid_argument("Usage: CLEAR");

            cache_->clear();
            output << "Cache cleared.\n";
            return;
        }

        if (command.name == "DISPLAY") {
            if (!args.empty())
                throw std::invalid_argument("Usage: DISPLAY");

            auto entries = cache_->snapshot();

            output << "Cache (" << cache_->size()
                   << "/" << cache_->capacity() << ")\n";

            for (const auto& entry : entries)
                output << entry.key << " : " << entry.value << '\n';

            return;
        }

        if (command.name == "STATS") {
            if (!args.empty())
                throw std::invalid_argument("Usage: STATS");

            const auto& stats = cache_->stats();

            output << "Hits: " << stats.hits << '\n';
            output << "Misses: " << stats.misses << '\n';
            output << "Evictions: " << stats.evictions << '\n';

            output << "Hit rate: ";

            if (stats.hitRate())
                output << std::fixed << std::setprecision(2)
                       << (*stats.hitRate() * 100.0) << "%\n";
            else
                output << "N/A\n";

            if (auto* adaptive =
                dynamic_cast<cham::adaptive::AdaptiveCache*>(cache_.get())) {
                output << "Active policy: "
                       << (adaptive->activePolicy() ==
                           cham::core::PolicyType::FIFO ? "FIFO" : "LRU")
                       << '\n';

                output << "Switches: " << adaptive->switches() << '\n';
                output << "Evaluations: " << adaptive->evaluations() << '\n';
            }

            return;
        }

        if (command.name == "COMPARE") {
            if (args.size() != 1)
                throw std::invalid_argument("Usage: COMPARE <filename>");

            auto requests = cham::workload::WorkloadIO::load(args[0]);

            cham::report::ComparisonReport report;

            const cham::core::PolicyType policies[] = {
                cham::core::PolicyType::FIFO,
                cham::core::PolicyType::LRU,
                cham::core::PolicyType::LFU
            };

            for (auto policy : policies) {
                auto testCache =
                    cham::core::CacheFactory::create(
                        policy,
                        cache_->capacity()
                    );

                cham::workload::Replayer::run(
                    *testCache,
                    requests
                );

                report.addResult(
                    policy,
                    testCache->stats()
                );
            }

            output << "Comparison completed successfully.\n";
            output << report.toString();

            return;
        }




        if (command.name == "REPLAY") {
            if (args.size() != 1)
                throw std::invalid_argument("Usage: REPLAY <filename>");

            auto requests = cham::workload::WorkloadIO::load(args[0]);

            cham::workload::Replayer::run(*cache_, requests);

            output << "Replay completed successfully.\n";
            output << "Requests processed: " << requests.size() << '\n';
            output << "Hits: " << cache_->stats().hits << '\n';
            output << "Misses: " << cache_->stats().misses << '\n';
            output << "Evictions: " << cache_->stats().evictions << '\n';

            return;
        }


        if (command.name == "MODE") {
            if (args.size() != 1)
                throw std::invalid_argument("Usage: MODE <FIFO|LRU|LFU|ADAPTIVE>");

            auto target = parsePolicy(args[0]);

            if (target == cache_->policy()) {
                output << "Cache is already using this policy.\n";
                return;
            }

            if (target == cham::core::PolicyType::ADAPTIVE) {
                auto entries = cache_->snapshot();
                auto newCache =
                    std::make_unique<cham::adaptive::AdaptiveCache>(
                        cache_->capacity()
                    );

                for (const auto& entry : entries)
                    newCache->put(entry.key, entry.value);

                cache_ = std::move(newCache);
            }
            else if (cache_->policy() ==
                     cham::core::PolicyType::ADAPTIVE) {
                cache_ = cham::core::CacheFactory::convert(
                    *cache_, target
                );
            }
            else {
                cache_ = cham::core::CacheFactory::convert(
                    *cache_, target
                );
            }

            output << "Policy changed successfully.\n";
            return;
        }



        if (command.name == "SEED") {
            if (args.size() != 1)
                throw std::invalid_argument("Usage: SEED <number>");

            std::size_t used = 0;
            unsigned long long value = std::stoull(args[0], &used);

            if (used != args[0].size())
                throw std::invalid_argument("Invalid seed");

            seed_ = static_cast<std::uint64_t>(value);
            output << "Seed set to " << seed_ << '\n';
            return;
        }

        throw std::invalid_argument("Unknown command: " + command.name);

    } catch (const std::exception& error) {
        output << "Error: " << error.what() << '\n';
    }
}

void CommandHandler::run(std::istream& input, std::ostream& output) {
    std::string line;

    while (std::getline(input, line)) {
        Command command = CommandParser::parse(line);

        if (command.name == "EXIT") {
            execute(line, output);
            break;
        }

        execute(line, output);
    }
}

} // namespace cham::cli
