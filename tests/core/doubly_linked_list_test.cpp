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

static std::string order(const List& list) {
    std::string s;
    list.forEach([&](const List::Node& n) { s += n.key; });
    return s;
}

static void adoptToFrontMovesNodeWithoutCopy() {
    List from, to;
    auto* a = from.pushBack("A", "1");
    auto* b = from.pushBack("B", "2");
    from.pushBack("C", "3");
    to.pushBack("X", "9");
    to.adoptToFront(from, b);
    CHECK(order(from) == "AC" && order(to) == "BX");
    CHECK(from.size() == 2 && to.size() == 2);
    CHECK(to.front() == b && b->value == "2");        // same node, same address, same data
    CHECK(b->prev != nullptr && b->next != nullptr);
    from.erase(b);                                     // no longer owned by `from`: ignored
    CHECK(from.size() == 2 && to.size() == 2);
    to.erase(b);                                       // now owned by `to`
    CHECK(order(to) == "X" && to.size() == 1);
    to.adoptToFront(from, a);
    CHECK(order(to) == "AX" && order(from) == "C");
}

static void adoptToFrontEdgeCases() {
    List from, to;
    auto* only = from.pushFront("A", "1");
    to.adoptToFront(from, only);                       // into an empty list, emptying the source
    CHECK(from.empty() && from.front() == nullptr && from.back() == nullptr);
    CHECK(to.size() == 1 && to.front() == only && to.back() == only);
    from.pushBack("B", "2");                           // both lists stay usable
    CHECK(order(from) == "B" && order(to) == "A");

    to.adoptToFront(to, only);                         // same list: behaves like moveToFront
    CHECK(order(to) == "A" && to.size() == 1);
    to.pushBack("C", "3");
    to.adoptToFront(to, to.back());
    CHECK(order(to) == "CA");

    List third;
    auto* foreign = third.pushFront("Z", "0");
    to.adoptToFront(from, foreign);                    // not owned by `from`: ignored
    CHECK(third.size() == 1 && to.size() == 2 && from.size() == 1);
    to.adoptToFront(from, nullptr);                    // null: ignored
    CHECK(to.size() == 2);
}

int main() {
    adoptToFrontMovesNodeWithoutCopy();
    adoptToFrontEdgeCases();
    emptyList();
    pushAndOrder();
    singleElement();
    eraseMiddleAndEnds();
    foreignNodeIsIgnored();
    forEachOrder();
    return 0;
}
