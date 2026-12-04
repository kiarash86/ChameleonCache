#include "cham/core/fifo_cache.hpp"
#include <cassert>
int main() {
    using namespace cham::core;
    FifoCache c(3);
    assert(!c.get("A")); assert(c.stats().misses==1);
    c.put("A","1"); c.put("B","2"); c.put("C","3");
    assert(c.get("A").value()=="1");
    auto result=c.put("D","4");
    assert(result.inserted && result.evictedKey.value()=="A");
    const auto s=c.snapshot();
    assert(s.size()==3 && s[0].key=="D" && s[1].key=="C" && s[2].key=="B");
    c.put("B","updated");
    assert(c.snapshot().back().key=="B");
    assert(c.checkInvariants());
    assert(c.remove("C") && !c.remove("missing"));
    assert(c.checkInvariants());
    FifoCache zero(0); zero.put("x","y"); assert(zero.empty());
}