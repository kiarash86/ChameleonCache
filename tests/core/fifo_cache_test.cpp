#include "cham/core/fifo_cache.hpp"

#include <cassert>
#include <string>

int main() {
    using cham::core::Cache;
    using cham::core::FifoCache;

    FifoCache<int, std::string> cache(2);
    Cache<int, std::string>& polymorphic = cache;

    assert(polymorphic.capacity() == 2);
    assert(polymorphic.empty());
    assert(!polymorphic.get(1).has_value());
    assert(!polymorphic.contains(1));

    polymorphic.put(1, "one");
    polymorphic.put(2, "two");
    assert(polymorphic.size() == 2);
    assert(polymorphic.get(1).value() == "one");

    // A read must not refresh FIFO age: key 1 is still evicted first.
    polymorphic.put(3, "three");
    assert(!polymorphic.contains(1));
    assert(polymorphic.get(2).value() == "two");
    assert(polymorphic.get(3).value() == "three");

    // Updating an existing key changes its value, not its insertion age.
    polymorphic.put(2, "TWO");
    polymorphic.put(4, "four");
    assert(!polymorphic.contains(2));
    assert(polymorphic.get(3).value() == "three");
    assert(polymorphic.get(4).value() == "four");

    assert(!polymorphic.erase(99));
    assert(polymorphic.erase(3));
    assert(!polymorphic.contains(3));
    assert(polymorphic.size() == 1);

    polymorphic.clear();
    assert(polymorphic.empty());
    assert(polymorphic.size() == 0);

    FifoCache<int, int> zero_capacity(0);
    zero_capacity.put(7, 70);
    assert(zero_capacity.empty());
    assert(!zero_capacity.get(7).has_value());

    FifoCache<std::string, int> string_keys(1);
    string_keys.put("alpha", 1);
    string_keys.put("beta", 2);
    assert(!string_keys.contains("alpha"));
    assert(string_keys.get("beta").value() == 2);

    return 0;
}
