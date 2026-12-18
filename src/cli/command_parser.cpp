#include "cham/cli/command_parser.hpp"

#include <sstream>
#include <algorithm>
#include <cctype>

namespace cham::cli {

Command CommandParser::parse(const std::string& line) {
    std::istringstream input(line);

    Command command;

    if (!(input >> command.name)) {
        return command;
    }

    std::transform(
        command.name.begin(),
        command.name.end(),
        command.name.begin(),
        [](unsigned char ch) {
            return static_cast<char>(std::toupper(ch));
        }
    );

    std::string argument;

    while (input >> argument) {
        command.arguments.push_back(argument);
    }

    return command;
}

} // namespace cham::cli

/*- ورودی خالی رو مدیریت می‌کنه.
- دستور رو به حروف بزرگ تبدیل می‌کنه.
- آرگومان‌ها رو جدا می‌کنه.
- از فاصله‌های اضافی مشکلی نمی‌گیره.*/