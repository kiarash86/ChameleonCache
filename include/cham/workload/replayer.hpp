#pragma once

#include <vector>

#include "cham/core/ICache.hpp"
#include "cham/workload/request.hpp"
#include "cham/workload/run_result.hpp"

namespace cham::workload {

class Replayer {
public:
    static RunResult run(
        core::ICache& cache,
        const std::vector<Request>& requests
    );
};

}