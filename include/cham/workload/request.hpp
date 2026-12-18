#pragma once

#include <string>

namespace cham::workload {

struct Request {
    enum class Op {
        GET,
        PUT,
        REMOVE
    };

    Op op;
    std::string key;
    std::string value;
};

} // namespace cham::workload
