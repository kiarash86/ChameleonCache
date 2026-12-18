#pragma once

#include "cham/workload/request.hpp"

#include <string>
#include <vector>

namespace cham::workload {

class WorkloadIO {
public:
    static std::vector<Request> load(const std::string& filename);
};

} // namespace cham::workload
