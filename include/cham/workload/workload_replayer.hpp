#pragma once

#include "cham/workload/request.hpp"
#include "cham/core/ICache.hpp"

namespace cham::workload {

class WorkloadReplayer {
public:
    static void execute(
        const Request& request,
        core::ICache& cache
    );
};

}