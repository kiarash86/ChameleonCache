#include "cham/core/doubly_linked_list.hpp"
#include "helpers/check.hpp"
#include <string>

using List = cham::core::DoublyLinkedList<std::string, std::string>;

static void emptyList() {
    List list;
    CHECK(list.empty() && list.size() == 0);
    CHECK(list.front() == nullptr && list.back() == nullptr);
    list.erase(nullptr);        // must be a safe no-op
    list.moveToFront(nullptr);  // must be a safe no-op
    list.clear();
    CHECK(list.empty());
}

static void pushAndOrder() {
    List list;
    auto* b = list.pushFront("B", "2");
    list.pushFront("A", "1");
    list.pushBack("C", "3");
    CHECK(list.size() == 3 && list.front()->key == "A" && list.back()->key == "C");
    list.moveToFront(b);
    CHECK(list.front()->key == "B" && list.back()->key == "C");
    list.erase(b);
    CHECK(list.size() == 2 && list.front()->key == "A");
    list.clear();
    CHECK(list.empty() && list.front() == nullptr && list.back() == nullptr);
}

static void singleElement() {
    List list;
    auto* n = list.pushFront("x", "1");
    CHECK(list.front() == n && list.back() == n);
    list.moveToFront(n);  // already at front
    CHECK(list.front() == n && list.size() == 1);
    list.erase(n);
    CHECK(list.empty() && list.front() == nullptr);
    // list must remain usable after becoming empty
    list.pushBack("y", "2");
    CHECK(list.size() == 1 && list.front()->key == "y");
}

static void eraseMiddleAndEnds() {
    List list;
    auto* a = list.pushBack("A", "1");
    auto* b = list.pushBack("B", "2");
    auto* c = list.pushBack("C", "3");
    list.erase(b);
    CHECK(list.front() == a && list.back() == c && a->next == c && c->prev == a);
    list.erase(a);
    CHECK(list.front() == c && list.back() == c);
    list.erase(c);
    CHECK(list.empty());
}

static void foreignNodeIsIgnored() {
    List one, two;
    auto* n = one.pushFront("A", "1");
    two.pushFront("B", "2");
    two.erase(n);          // node belongs to another list: must be ignored
    two.moveToFront(n);
    CHECK(one.size() == 1 && two.size() == 1);
    CHECK(one.front() == n);
}

static void forEachOrder() {
    List list;
    list.pushBack("A", "1");
    list.pushBack("B", "2");
    list.pushFront("Z", "0");
    std::string order;
    list.forEach([&](const List::Node& n) { order += n.key; });
    CHECK(order == "ZAB");
}

int main() {
    emptyList();
    pushAndOrder();
    singleElement();
    eraseMiddleAndEnds();
    foreignNodeIsIgnored();
    forEachOrder();
    return 0;
}
