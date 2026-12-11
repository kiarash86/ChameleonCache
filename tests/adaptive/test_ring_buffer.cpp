#include "helpers/check.hpp"
#include "cham/adaptive/ringbuffer.hpp"

#include <stdexcept>
#include <string>
#include <vector>

using cham::adaptive::RingBuffer;

int main() {
    {
        RingBuffer buffer(3);

        for (const auto& key : {"A", "B", "C", "D", "E"}) {
            buffer.push(key);
        }

        CHECK((buffer.toVector() == std::vector<std::string>{"C", "D", "E"}));
    }

    {
        RingBuffer buffer(4);

        buffer.push("A");
        buffer.push("A");
        buffer.push("B");
        buffer.push("A");

        CHECK((buffer.toVector() == std::vector<std::string>{"A", "A", "B", "A"}));

        buffer.push("C");

        CHECK((buffer.toVector() == std::vector<std::string>{"A", "B", "A", "C"}));
    }

    {
        CHECK_THROWS(RingBuffer(0), std::invalid_argument);
    }

    {
        RingBuffer buffer(2);

        buffer.push("A");
        buffer.push("B");
        buffer.clear();

        CHECK(buffer.isEmpty());
        CHECK(buffer.size() == 0);

        buffer.push("C");

        CHECK(buffer.toVector() ==
              std::vector<std::string>{"C"});
    }

    return 0;
}