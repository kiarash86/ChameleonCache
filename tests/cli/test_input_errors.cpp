#include "helpers/check.hpp"
#include "helpers/cli.hpp"
#include "cham/cli/command_handler.hpp"

#include <sstream>
#include <string>

using cham::test::has;
using cham::test::run;

int main() {
    // CREATE: capacity that is not a number, has a suffix, is negative or too big.
    {
        cham::cli::CommandHandler handler;

        CHECK(run(handler, "CREATE abc FIFO") ==
              "Error: Invalid capacity: abc (expected a positive whole number)\n");
        CHECK(has(run(handler, "CREATE 5x FIFO"), "Invalid capacity: 5x"));
        CHECK(has(run(handler, "CREATE 5.5 FIFO"), "Invalid capacity: 5.5"));
        CHECK(has(run(handler, "CREATE -"), "Invalid capacity: -"));
        CHECK(has(run(handler, "CREATE -3 FIFO"), "capacity must be a positive integer"));
        CHECK(has(run(handler, "CREATE 0 FIFO"), "capacity must be a positive integer"));
        CHECK(has(run(handler, "CREATE 99999999999999999999999 FIFO"),
                  "capacity is too large: 99999999999999999999999"));
        CHECK(has(run(handler, "CREATE -99999999999999999999999 FIFO"),
                  "capacity must be a positive integer"));

        // None of the failed commands created a cache.
        CHECK(has(run(handler, "STATS"), "Create a cache first."));

        CHECK(has(run(handler, "CREATE 5 FIFO"), "successfully"));
        CHECK(has(run(handler, "STATS"), "Capacity: 5"));
    }

    // CREATE / MODE: the unknown policy is named in the message.
    {
        cham::cli::CommandHandler handler;

        CHECK(run(handler, "CREATE 3 foo") ==
              "Error: Unknown policy: foo (expected FIFO, LRU, LFU or ADAPTIVE)\n");

        run(handler, "CREATE 3");
        CHECK(has(run(handler, "MODE bar"), "Unknown policy: bar"));
    }

    // An unknown command is reported as such, with or without a cache.
    {
        cham::cli::CommandHandler handler;

        CHECK(run(handler, "FOO") == "Error: Unknown command: FOO\n");
        run(handler, "CREATE 2");
        CHECK(run(handler, "foo 1 2") == "Error: Unknown command: FOO\n");
    }

    // SEED: negative numbers, text, suffixes and huge values are rejected.
    {
        cham::cli::CommandHandler handler;

        CHECK(has(run(handler, "SEED -1"), "Invalid seed: -1"));
        CHECK(has(run(handler, "SEED abc"), "Invalid seed: abc"));
        CHECK(has(run(handler, "SEED 12x"), "Invalid seed: 12x"));
        CHECK(has(run(handler, "SEED 99999999999999999999999"),
                  "seed is too large"));
        CHECK(handler.seed() == 42);

        CHECK(run(handler, "SEED 7") == "Seed set to 7\n");
        CHECK(handler.seed() == 7);
        CHECK(has(run(handler, "SEED 18446744073709551615"),
                  "Seed set to 18446744073709551615"));
    }

    // PUT: a value with spaces, with and without quotes.
    {
        cham::cli::CommandHandler handler;
        run(handler, "CREATE 3 LRU");

        CHECK(run(handler, "PUT D hello world") == "OK\n");
        CHECK(run(handler, "GET D") == "HIT: hello world\n");

        CHECK(run(handler, "PUT E \"two   spaces\"") == "OK\n");
        CHECK(run(handler, "GET E") == "HIT: two   spaces\n");

        CHECK(run(handler, "PUT F \"say \\\"hi\\\"\"") == "OK\n");
        CHECK(run(handler, "GET F") == "HIT: say \"hi\"\n");

        CHECK(has(run(handler, "PUT onlykey"), "Usage: PUT"));
        CHECK(has(run(handler, "PUT D \"broken"), "Unterminated quote"));
    }

    // CLEAR says that the statistics are reset, and they are.
    {
        cham::cli::CommandHandler handler;
        run(handler, "CREATE 3");
        run(handler, "PUT a 1");
        run(handler, "GET a");
        CHECK(has(run(handler, "STATS"), "Hits: 1"));

        CHECK(has(run(handler, "CLEAR"), "Statistics were reset"));
        auto stats = run(handler, "STATS");
        CHECK(has(stats, "Hits: 0"));
        CHECK(has(stats, "Entries: 0"));
    }

    // run(): prompt, message at the end of the input, EXIT, bad quote does not crash.
    {
        cham::cli::CommandHandler handler;
        std::istringstream input("CREATE 2\nPUT a \"x\nGET a\n");
        std::ostringstream output;
        handler.run(input, output, true);

        const auto text = output.str();
        CHECK(has(text, "cache> "));
        CHECK(has(text, "Unterminated quote"));
        CHECK(has(text, "MISS: key not found"));
        CHECK(has(text, "End of input. Goodbye!"));
    }
    {
        cham::cli::CommandHandler handler;
        std::istringstream input("CREATE 2\nexit\nGET a\n");
        std::ostringstream output;
        handler.run(input, output, true);

        const auto text = output.str();
        CHECK(has(text, "Goodbye!"));
        CHECK(!has(text, "End of input"));
        CHECK(!has(text, "MISS"));
    }

    // Script mode (not interactive): no prompt and no end message.
    {
        cham::cli::CommandHandler handler;
        std::istringstream input("CREATE 2\nPUT a 1\nGET a\n");
        std::ostringstream output;
        handler.run(input, output);

        const auto text = output.str();
        CHECK(!has(text, "cache>"));
        CHECK(!has(text, "End of input"));
        CHECK(has(text, "HIT: 1"));
    }

    return 0;
}
