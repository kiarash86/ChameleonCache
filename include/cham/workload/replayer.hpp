#pragma once

#include "cham/core/ICache.hpp"
#include "cham/workload/request.hpp"

#include <vector>

namespace cham::workload {

class Replayer {
public:
    static void run(
        cham::core::ICache& cache,
        const std::vector<Request>& requests
    );
};

} // namespace cham::workload
