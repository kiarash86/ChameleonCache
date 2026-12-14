#include "cham/workload/replayer.hpp"

namespace cham::workload {

RunResult Replayer::run(
    core::ICache& cache,
    const std::vector<Request>& requests
) {
    for (const Request& request : requests) {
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

    const core::CacheStats& stats = cache.stats();

    RunResult result;

    result.totalRequests = stats.requests();
    result.hits = stats.hits;
    result.misses = stats.misses;
    result.evictions = stats.evictions;
    result.hitRate = stats.hitRate();
    result.missRate = stats.missRate();

    return result;
}

}