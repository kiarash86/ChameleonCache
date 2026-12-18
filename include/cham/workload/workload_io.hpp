#pragma once

#include "cham/workload/request.hpp"

#include <string>
#include <vector>

namespace cham::workload {

class WorkloadIO {
public:
    static std::vector<Request> load(const std::string& filename);

    // Writes one request per line, in the format that load() reads.
    static void save(const std::string& filename,
                     const std::vector<Request>& requests);
};

} // namespace cham::workload
