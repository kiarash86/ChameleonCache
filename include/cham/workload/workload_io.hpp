#pragma once

#include <string>
#include <vector>

#include "cham/workload/request.hpp"

namespace cham::workload {

class WorkloadIO {
public:
    static std::vector<Request> load(const std::string& filename);
};

}