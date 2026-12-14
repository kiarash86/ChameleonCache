#include "cham/workload/workload_io.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace cham::workload {

std::vector<Request> WorkloadIO::load(const std::string& filename) {
    std::ifstream file(filename);

    if (!file.is_open()) {
        throw std::runtime_error("Cannot open workload file: " + filename);
    }

    std::vector<Request> requests;
    std::string line;

    while (std::getline(file, line)) {
        std::istringstream iss(line);

        std::string operation;
        std::string key;
        std::string value;

        if (!(iss >> operation >> key)) {
            continue;
        }

        if (operation == "GET") {
            requests.push_back({Request::Op::GET, key, ""});
        }
        else if (operation == "PUT") {
            if (!(iss >> value)) {
                throw std::runtime_error("Invalid PUT request");
            }

            requests.push_back({Request::Op::PUT, key, value});
        }
        else if (operation == "REMOVE") {
            requests.push_back({Request::Op::REMOVE, key, ""});
        }
        else {
            throw std::runtime_error("Unknown operation: " + operation);
        }

        std::string extra;
        if (iss >> extra) {
            throw std::runtime_error("Too many arguments in request");
        }
    }

    return requests;
}

}