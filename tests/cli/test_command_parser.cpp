#include "helpers/check.hpp"
#include "cham/cli/command_parser.hpp"

int main() {
    using cham::cli::CommandParser;

    const auto command = CommandParser::parse("CREATE 100 FIFO");

    CHECK(command.name == "CREATE");
    CHECK(command.arguments.size() == 2);
    CHECK(command.arguments[0] == "100");
    CHECK(command.arguments[1] == "FIFO");

    const auto lower = CommandParser::parse("put apple red");

    CHECK(lower.name == "PUT");
    CHECK(lower.arguments.size() == 2);
    CHECK(lower.arguments[0] == "apple");
    CHECK(lower.arguments[1] == "red");

    const auto empty = CommandParser::parse("   ");

    CHECK(empty.name.empty());
    CHECK(empty.arguments.empty());

    const auto extraSpaces = CommandParser::parse("  GET    apple   ");

    CHECK(extraSpaces.name == "GET");
    CHECK(extraSpaces.arguments.size() == 1);
    CHECK(extraSpaces.arguments[0] == "apple");

    return 0;
}
