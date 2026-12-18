#include "cham/workload/workload_io.hpp"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace cham::workload {

std::vector<Request> WorkloadIO::load(const std::string& filename) {
    std::ifstream file(filename);

    if (!file) {
        throw std::runtime_error("Cannot open workload file: " + filename);
    }

    std::vector<Request> requests;
    std::string line;
    std::size_t lineNumber = 0;

    while (std::getline(file, line)) {
        ++lineNumber;

        std::istringstream input(line);
        std::string operation;
        std::string key;
        std::string value;
        std::string extra;

        if (!(input >> operation)) {
            continue;
        }

        if (operation == "GET") {
            if (!(input >> key) || (input >> extra)) {
                throw std::runtime_error(
                    "Invalid GET at line " + std::to_string(lineNumber)
                );
            }

            requests.push_back({Request::Op::GET, key, ""});
        }
        else if (operation == "PUT") {
            // std::quoted accepts both the legacy single-token format and
            // quoted values containing whitespace, quotes, or backslashes.
            if (!(input >> key >> std::quoted(value)) || (input >> extra)) {
                throw std::runtime_error(
                    "Invalid PUT at line " + std::to_string(lineNumber)
                );
            }

            requests.push_back({Request::Op::PUT, key, value});
        }
        else if (operation == "REMOVE") {
            if (!(input >> key) || (input >> extra)) {
                throw std::runtime_error(
                    "Invalid REMOVE at line " + std::to_string(lineNumber)
                );
            }

            requests.push_back({Request::Op::REMOVE, key, ""});
        }
        else {
            throw std::runtime_error(
                "Unknown operation at line " + std::to_string(lineNumber)
            );
        }
    }

    if (file.bad()) {
        throw std::runtime_error("Failed to read workload file: " + filename);
    }

    return requests;
}

void WorkloadIO::save(const std::string& filename,
                      const std::vector<Request>& requests) {
    std::ofstream file(filename);

    if (!file) {
        throw std::runtime_error("Cannot write workload file: " + filename);
    }

    for (const auto& request : requests) {
        switch (request.op) {
            case Request::Op::GET:
                file << "GET " << request.key << '\n';
                break;
            case Request::Op::PUT:
                file << "PUT " << request.key << ' '
                     << std::quoted(request.value) << '\n';
                break;
            case Request::Op::REMOVE:
                file << "REMOVE " << request.key << '\n';
                break;
        }
    }

    file.flush();

    if (!file) {
        throw std::runtime_error("Failed to write workload file: " + filename);
    }
}

} // namespace cham::workload
