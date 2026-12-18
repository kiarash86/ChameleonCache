#pragma once

#include "cham/cli/command_parser.hpp"
#include "cham/core/ICache.hpp"



#include <cstdint>
#include <iosfwd>
#include <memory>
#include <string>

namespace cham::cli {

class CommandHandler {
public:
    CommandHandler();

    void execute(const std::string& line, std::ostream& output);
    void run(std::istream& input, std::ostream& output);

    std::uint64_t seed() const;

private:
    std::unique_ptr<cham::core::ICache> cache_;
    std::uint64_t seed_ = 42;
};

}
/*این کلاس مسئول اجرای دستورات، نگهداری کش فعلی و مدیریت Seed خواهد بو*/