#include "cham/workload/workload_replayer.hpp"

namespace cham::workload {

void WorkloadReplayer::execute(
    const Request& request,
    core::ICache& cache
) {
    switch (request.op) {

        case Request::Op::GET:
            cache.get(request.key);
            break;

        case Request::Op::PUT:
            cache.put(request.key, request.value);
            break;

        case Request::Op::REMOVE:
            cache.remove(request.key);
            break;
    }
}

}