#include "cham/workload/replayer.hpp"

namespace cham::workload {

void Replayer::run(
    cham::core::ICache& cache,
    const std::vector<Request>& requests
) {
    for (const auto& request : requests) {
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

} // namespace cham::workload
