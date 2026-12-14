#include "cham/cli/command_parser.hpp"
#include "helpers/check.hpp"

using namespace cham::cli;

static void parsePutCommand() {
    Command command = CommandParser::parse("PUT apple red");

    CHECK(command.name == "PUT");
    CHECK(command.arguments.size() == 2);
    CHECK(command.arguments[0] == "apple");
    CHECK(command.arguments[1] == "red");
}

static void parseLowercaseCommand() {
    Command command = CommandParser::parse("put apple red");

    CHECK(command.name == "PUT");
    CHECK(command.arguments.size() == 2);
}

static void parseGetCommand() {
    Command command = CommandParser::parse("GET apple");

    CHECK(command.name == "GET");
    CHECK(command.arguments.size() == 1);
    CHECK(command.arguments[0] == "apple");
}

static void parseEmptyCommand() {
    Command command = CommandParser::parse("");

    CHECK(command.name.empty());
    CHECK(command.arguments.empty());
}

int main() {
    parsePutCommand();
    parseLowercaseCommand();
    parseGetCommand();
    parseEmptyCommand();

    return 0;
}
