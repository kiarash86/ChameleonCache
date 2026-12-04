#include "cham/core/lru_cache.hpp"
#include <cassert>
int main() {
    using namespace cham::core;
    LruCache c(3);
    c.put("A","1"); c.put("B","2"); c.put("C","3");
    assert(c.get("A").value()=="1");
    auto result=c.put("D","4");
    assert(result.evictedKey.value()=="B");
    const auto s=c.snapshot();
    assert(s.size()==3 && s[0].key=="D" && s[1].key=="A" && s[2].key=="C");
    c.put("C","updated");
    assert(c.snapshot().front().key=="C");
    assert(c.checkInvariants());
    LruCache one(1); one.put("x","1"); assert(one.get("x")); assert(!one.get("z"));
    assert(one.stats().hits==1 && one.stats().misses==1);
}