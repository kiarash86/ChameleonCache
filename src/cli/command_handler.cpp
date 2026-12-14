
#include "cham/report/comparison_report.hpp"
#include "cham/cli/command_handler.hpp"

#include "cham/workload/workload_io.hpp"
#include "cham/workload/replayer.hpp"

#include "cham/workload/workload_generator.hpp"

#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace cham::cli {

bool CommandHandler::execute(
    const Command& command,
    std::unique_ptr<cham::core::ICache>& cache,
    std::string& output
) {
    output.clear();

    const auto& args = command.arguments;

    try {
        if (command.name == "EXIT") {
            output = "Gaborage!";
            return false;
        }

        if (command.name == "CREATE") {
            if (args.size() != 2) {
                output = "Usage: CREATE <capacity> <FIFO|LRU|LFU>";
                return true;
            }

            long long capacity = std::stoll(args[0]);
            auto checked = cham::core::CacheFactory::checkedCapacity(capacity);

            cham::core::PolicyType policy;

            if (args[1] == "FIFO") {
                policy = cham::core::PolicyType::FIFO;
            } else if (args[1] == "LRU") {
                policy = cham::core::PolicyType::LRU;
            } else if (args[1] == "LFU") {
                policy = cham::core::PolicyType::LFU;
            } else {
                output = "Unknown policy";
                return true;
            }

            cache = cham::core::CacheFactory::create(policy, checked);
            output = "Cache created successfully";
            return true;
        }

        if (command.name == "SEED") {
            if (args.size() != 1) {
                output = "Usage: SEED <number>";
                return true;
            }

            try {
                if (args[0].empty() || args[0][0] == '-') {
                    output = "Invalid seed";
                    return true;
                }

                std::size_t position = 0;
                unsigned long long value = std::stoull(args[0], &position);

                if (position != args[0].size()) {
                    output = "Invalid seed";
                    return true;
                }

                seed = static_cast<std::uint64_t>(value);
                output = "Seed set to " + std::to_string(seed);
            } catch (const std::exception&) {
                output = "Invalid seed";
            }

                return true;
        }









        if (!cache) {
            output = "Create a cache first using CREATE";
            return true;
        }


        if (command.name == "GENERATE") {
            if (args.size() < 2) {
                output = "Usage: GENERATE <HOTSET|SCAN|CHANGING> ...";
                return true;
            }

            auto parseNumber = [](const std::string& value) {
                if (value.empty() || value[0] == '-') {
                    throw std::invalid_argument("Invalid number");
                }

                std::size_t position = 0;
                unsigned long long number = std::stoull(value, &position);

                if (position != value.size()) {
                    throw std::invalid_argument("Invalid number");
                }

                return static_cast<std::size_t>(number);
            };

            std::vector<cham::workload::Request> requests;


            if (args[0] == "HOTSET") {
                if (args.size() != 3) {
                    output = "Usage: GENERATE HOTSET <count> <hotSetSize>";
                    return true;
                }

                requests = cham::workload::WorkloadGenerator::repeatedHotSet(
                    parseNumber(args[1]), parseNumber(args[2]), seed
                );
            }
            else if (args[0] == "SCAN") {
                if (args.size() != 2) {
                    output = "Usage: GENERATE SCAN <count>";
                    return true;
                }

                requests = cham::workload::WorkloadGenerator::sequentialScan(
                    parseNumber(args[1])
                );
            }
            else if (args[0] == "CHANGING") {
                if (args.size() != 4) {
                    output = "Usage: GENERATE CHANGING <count> <hotSetSize> <changeInterval>";
                    return true;
                }

                requests = cham::workload::WorkloadGenerator::changingHotSet(
                    parseNumber(args[1]), parseNumber(args[2]),
                    parseNumber(args[3]), seed
                );
            }
            else if (args[0] == "HOTSET-WRITES") {
                if (args.size() != 4) {
                    output = "Usage: GENERATE HOTSET-WRITES <count> <hotSetSize> <writeInterval>";
                    return true;
                }

                requests = cham::workload::WorkloadGenerator::repeatedHotSetWithWrites(
                    parseNumber(args[1]), parseNumber(args[2]),
                    parseNumber(args[3]), seed
                );
            }
            else if (args[0] == "SCAN-WRITES") {
                if (args.size() != 3) {
                    output = "Usage: GENERATE SCAN-WRITES <count> <writeInterval>";
                    return true;
                }

                requests = cham::workload::WorkloadGenerator::sequentialScanWithWrites(
                    parseNumber(args[1]), parseNumber(args[2])
                );
            }
            else if (args[0] == "CHANGING-WRITES") {
                if (args.size() != 5) {
                    output = "Usage: GENERATE CHANGING-WRITES <count> <hotSetSize> <changeInterval> <writeInterval>";
                    return true;
                }

                requests = cham::workload::WorkloadGenerator::changingHotSetWithWrites(
                    parseNumber(args[1]), parseNumber(args[2]),
                    parseNumber(args[3]), parseNumber(args[4]), seed
                );
            }
            else {
                output = "Unknown workload type";
                return true;
            }


            auto result = cham::workload::Replayer::run(*cache, requests);

            std::ostringstream stream;

            stream << "Workload generated and replayed successfully\n";
            stream << "Total requests: " << result.totalRequests << '\n';
            stream << "Hits: " << result.hits << '\n';
            stream << "Misses: " << result.misses << '\n';
            stream << "Evictions: " << result.evictions << '\n';

            stream << std::fixed << std::setprecision(2);
            stream << "Hit rate: ";

            if (result.hitRate) {
                stream << (*result.hitRate * 100.0) << "%";
            } else {
                stream << "N/A";
            }

            output = stream.str();
            return true;
        }

        if (command.name == "REPLAY") {
            if (args.size() != 1) {
                output = "Usage: REPLAY <filename>";
                return true;
            }

            auto requests = cham::workload::WorkloadIO::load(args[0]);

            auto result = cham::workload::Replayer::run(
                *cache,
                requests
            );

            std::ostringstream stream;

            stream << "Replay completed successfully\n";
            stream << "Total requests: " << result.totalRequests << '\n';
            stream << "Hits: " << result.hits << '\n';
            stream << "Misses: " << result.misses << '\n';
            stream << "Evictions: " << result.evictions << '\n';

            stream << std::fixed << std::setprecision(2);

            stream << "Hit rate: ";
            if (result.hitRate) {
                stream << (*result.hitRate * 100.0) << "%";
            } else {
                stream << "N/A";
            }

            stream << '\n';

            output = stream.str();
            return true;
        }







        if (command.name == "COMPARE") {
            if (args.size() != 1) {
                output = "Usage: COMPARE <filename>";
                return true;
            }

            auto requests = cham::workload::WorkloadIO::load(args[0]);

            std::vector<cham::report::ComparisonEntry> entries;

            const std::vector<cham::core::PolicyType> policies = {
                cham::core::PolicyType::FIFO,
                cham::core::PolicyType::LRU,
                cham::core::PolicyType::LFU
            };

            for (const auto& policy : policies) {
                auto testCache = cham::core::CacheFactory::create(
                    policy,
                    cache->capacity()
                );

                auto result = cham::workload::Replayer::run(
                    *testCache,
                    requests
                );

                entries.push_back({policy, result});
            }

            output = cham::report::ComparisonReport::format(entries);

            return true;
        }



        if (command.name == "PUT") {
            if (args.size() != 2) {
                output = "Usage: PUT <key> <value>";
                return true;
            }

            auto result = cache->put(args[0], args[1]);

            output = result.inserted
                ? "Entry inserted successfully"
                : "Entry updated successfully";

            if (result.evictedKey) {
                output += "\nEvicted: " + *result.evictedKey;
            }

            return true;
        }

        if (command.name == "GET") {
            if (args.size() != 1) {
                output = "Usage: GET <key>";
                return true;
            }

            auto result = cache->get(args[0]);

            if (result) {
                output = "Value: " + *result;
            } else {
                output = "Key not found";
            }

            return true;
        }

        if (command.name == "REMOVE") {
            if (args.size() != 1) {
                output = "Usage: REMOVE <key>";
                return true;
            }

            output = cache->remove(args[0])
                ? "Entry removed"
                : "Key not found";

            return true;
        }

        if (command.name == "CLEAR") {
            if (!args.empty()) {
                output = "Usage: CLEAR";
                return true;
            }

            cache->clear();
            output = "Cache cleared";
            return true;
        }

        if (command.name == "DISPLAY") {
            if (!args.empty()) {
                output = "Usage: DISPLAY";
                return true;
            }

            std::ostringstream stream;

            for (const auto& entry : cache->snapshot()) {
                stream << entry.key << " -> " << entry.value << '\n';
            }

            output = stream.str();

            if (output.empty()) {
                output = "Cache is empty";
            }

            return true;
        }

        if (command.name == "STATS") {
            if (!args.empty()) {
                output = "Usage: STATS";
                return true;
            }

            const auto& stats = cache->stats();
            std::ostringstream stream;

            stream << "Hits: " << stats.hits << '\n';
            stream << "Misses: " << stats.misses << '\n';
            stream << "Evictions: " << stats.evictions << '\n';

            stream << std::fixed << std::setprecision(2);

            stream << "Hit rate: ";
            if (stats.hitRate()) {
                stream << (*stats.hitRate() * 100.0) << "%";
            } else {
                stream << "N/A";
            }

            output = stream.str();
            return true;
        }

        if (command.name == "MODE") {
            if (args.size() != 1) {
                output = "Usage: MODE <FIFO|LRU|LFU>";
                return true;
            }

            cham::core::PolicyType target;

            if (args[0] == "FIFO") {
                target = cham::core::PolicyType::FIFO;
            } else if (args[0] == "LRU") {
                target = cham::core::PolicyType::LRU;
            } else if (args[0] == "LFU") {
                target = cham::core::PolicyType::LFU;
            } else {
                output = "Unknown policy";
                return true;
            }

            if (cache->policy() == target) {
                output = "Cache already uses this policy";
                return true;
            }

            cache = cham::core::CacheFactory::convert(*cache, target);
            output = "Cache policy changed successfully";
            return true;
        }

        output = "Unknown command: " + command.name;
        return true;

    } catch (const std::exception& error) {
        output = std::string("Error: ") + error.what();
        return true;
    }
}

}