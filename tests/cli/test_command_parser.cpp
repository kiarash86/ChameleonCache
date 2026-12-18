#include "helpers/check.hpp"
#include "cham/cli/command_parser.hpp"

#include <stdexcept>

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

    // Double quotes keep spaces inside one argument.
    const auto quoted = CommandParser::parse("PUT key \"hello   big world\"");

    CHECK(quoted.arguments.size() == 2);
    CHECK(quoted.arguments[1] == "hello   big world");

    const auto escaped = CommandParser::parse("PUT k \"a\\\"b\\\\c\"");

    CHECK(escaped.arguments.size() == 2);
    CHECK(escaped.arguments[1] == "a\"b\\c");

    const auto emptyValue = CommandParser::parse("PUT k \"\"");

    CHECK(emptyValue.arguments.size() == 2);
    CHECK(emptyValue.arguments[1].empty());

    // A quote that is not closed is an error.
    bool thrown = false;

    try {
        CommandParser::parse("PUT k \"open");
    } catch (const std::invalid_argument&) {
        thrown = true;
    }

    CHECK(thrown);

    return 0;
}
