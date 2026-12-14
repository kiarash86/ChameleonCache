#pragma once

#include <iosfwd>

namespace cham::cli {

class Repl {
public:
    void run(std::istream& input, std::ostream& output);
};

}