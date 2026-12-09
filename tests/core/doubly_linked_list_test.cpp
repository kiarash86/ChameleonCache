#include "cham/core/doubly_linked_list.hpp"
#include "helpers/check.hpp"
#include <cstddef>
#include <random>
#include <string>
#include <vector>

using List = cham::core::DoublyLinkedList<std::string, std::string>;
using Node = List::Node;

static std::string order(const List& list) {
    std::string s;
    list.forEach([&](const Node& n) { s += n.key(); });
    return s;
}

static void emptyList() {
    List list;
    CHECK(list.empty() && list.size() == 0);
    CHECK(list.front() == nullptr && list.back() == nullptr);
    CHECK(list.isConsistent());
    list.clear();
    CHECK(list.empty() && list.isConsistent());
    CHECK(order(list).empty());
}

static void pushAndOrder() {
    List list;
    Node* b = list.pushFront("B", "2");
    list.pushFront("A", "1");
    list.pushBack("C", "3");
    CHECK(order(list) == "ABC" && list.size() == 3);
    CHECK(list.front()->key() == "A" && list.back()->key() == "C");
    CHECK(b->value() == "2");
    list.moveToFront(b);
    CHECK(order(list) == "BAC");
    list.erase(b);
    CHECK(order(list) == "AC" && list.size() == 2 && list.isConsistent());
    list.clear();
    CHECK(list.empty() && list.front() == nullptr && list.back() == nullptr);
}

static void singleElement() {
    List list;
    Node* n = list.pushFront("x", "1");
    CHECK(list.front() == n && list.back() == n);
    list.moveToFront(n);  // already at the front
    CHECK(list.front() == n && list.size() == 1 && list.isConsistent());
    list.erase(n);
    CHECK(list.empty() && list.front() == nullptr && list.isConsistent());
    list.pushBack("y", "2");  // still usable after becoming empty
    CHECK(order(list) == "y" && list.isConsistent());
}

static void eraseMiddleAndEnds() {
    List list;
    Node* a = list.pushBack("A", "1");
    Node* b = list.pushBack("B", "2");
    Node* c = list.pushBack("C", "3");
    list.erase(b);
    CHECK(order(list) == "AC" && list.front() == a && list.back() == c && list.isConsistent());
    list.erase(a);
    CHECK(list.front() == c && list.back() == c && list.isConsistent());
    list.erase(c);
    CHECK(list.empty() && list.isConsistent());
}

static void moveBackToFrontAndMiddle() {
    List list;
    list.pushBack("A", "1");
    Node* b = list.pushBack("B", "2");
    Node* c = list.pushBack("C", "3");
    list.moveToFront(c);  // from the back
    CHECK(order(list) == "CAB" && list.back()->key() == "B");
    list.moveToFront(b);
    CHECK(order(list) == "BCA" && list.isConsistent());
}

static void adoptToFrontMovesNodeWithoutCopy() {
    List from, to;
    from.pushBack("A", "1");
    Node* b = from.pushBack("B", "2");
    from.pushBack("C", "3");
    to.pushBack("X", "9");
    to.adoptToFront(from, b);
    CHECK(order(from) == "AC" && order(to) == "BX");
    CHECK(from.size() == 2 && to.size() == 2);
    CHECK(to.front() == b && b->key() == "B" && b->value() == "2");  // same node, same address
    CHECK(from.isConsistent() && to.isConsistent());
    to.erase(b);  // the node now belongs to `to`
    CHECK(order(to) == "X" && order(from) == "AC");
}

static void adoptToFrontEdgeCases() {
    List from, to;
    Node* only = from.pushFront("A", "1");
    to.adoptToFront(from, only);  // into an empty list, emptying the source
    CHECK(from.empty() && from.front() == nullptr && from.back() == nullptr);
    CHECK(to.size() == 1 && to.front() == only && to.back() == only);
    CHECK(from.isConsistent() && to.isConsistent());
    from.pushBack("B", "2");  // both lists stay usable
    CHECK(order(from) == "B" && order(to) == "A");

    to.adoptToFront(to, only);  // same list: behaves like moveToFront
    CHECK(order(to) == "A" && to.size() == 1);
    to.pushBack("C", "3");
    to.adoptToFront(to, to.back());
    CHECK(order(to) == "CA" && to.isConsistent());
}

static void replaceKeepsNodeAndPosition() {
    List list;
    list.pushBack("A", "1");
    Node* b = list.pushBack("B", "2");
    list.pushBack("C", "3");
    const std::string old = list.replace(b, "Z", "26");
    CHECK(old == "B");
    CHECK(b->key() == "Z" && b->value() == "26");
    CHECK(order(list) == "AZC" && list.size() == 3 && list.isConsistent());
}

static void swapExchangesContents() {
    List a, b;
    Node* a1 = a.pushBack("A1", "1");
    a.pushBack("A2", "2");
    Node* b1 = b.pushBack("B1", "3");
    a.swap(b);
    CHECK(order(a) == "B1" && order(b) == "A1A2");
    CHECK(a.size() == 1 && b.size() == 2);
    CHECK(a.front() == b1 && b.front() == a1);  // nodes were not copied
    CHECK(a.isConsistent() && b.isConsistent());
    a.pushBack("B2", "4");  // both lists remain fully usable
    b.erase(a1);
    CHECK(order(a) == "B1B2" && order(b) == "A2");

    List empty;
    a.swap(empty);  // with an empty list, in both directions
    CHECK(a.empty() && order(empty) == "B1B2" && a.isConsistent() && empty.isConsistent());
    empty.swap(a);
    CHECK(empty.empty() && order(a) == "B1B2" && empty.isConsistent());

    List e1, e2;
    e1.swap(e2);  // both empty
    CHECK(e1.empty() && e2.empty() && e1.isConsistent() && e2.isConsistent());
    a.swap(a);  // with itself
    CHECK(order(a) == "B1B2" && a.isConsistent());
}

static void forEachOrder() {
    List list;
    list.pushBack("A", "1");
    list.pushBack("B", "2");
    list.pushFront("Z", "0");
    CHECK(order(list) == "ZAB");
}

// Random operations on two lists, compared after every step with a std::vector model.
static void randomOperationsMatchModel() {
    struct Model {
        std::vector<Node*> nodes;
        std::vector<std::string> keys;
    };
    for (unsigned seed = 1; seed <= 25; ++seed) {
        List lists[2];
        Model models[2];
        std::mt19937 rng(seed);
        auto pick = [&](std::size_t n) {
            return std::uniform_int_distribution<std::size_t>(0, n - 1)(rng);
        };
        int counter = 0;
        for (int step = 0; step < 600; ++step) {
            const std::size_t li = pick(2);
            List& list = lists[li];
            Model& model = models[li];
            switch (pick(8)) {
                case 0: {
                    const std::string k = "k" + std::to_string(counter++);
                    model.nodes.insert(model.nodes.begin(), list.pushFront(k, "v"));
                    model.keys.insert(model.keys.begin(), k);
                    break;
                }
                case 1: {
                    const std::string k = "k" + std::to_string(counter++);
                    model.nodes.push_back(list.pushBack(k, "v"));
                    model.keys.push_back(k);
                    break;
                }
                case 2:
                    if (!model.nodes.empty()) {
                        const std::size_t i = pick(model.nodes.size());
                        list.erase(model.nodes[i]);
                        model.nodes.erase(model.nodes.begin() + static_cast<std::ptrdiff_t>(i));
                        model.keys.erase(model.keys.begin() + static_cast<std::ptrdiff_t>(i));
                    }
                    break;
                case 3:
                    if (!model.nodes.empty()) {
                        const std::size_t i = pick(model.nodes.size());
                        list.moveToFront(model.nodes[i]);
                        Node* n = model.nodes[i];
                        std::string k = model.keys[i];
                        model.nodes.erase(model.nodes.begin() + static_cast<std::ptrdiff_t>(i));
                        model.keys.erase(model.keys.begin() + static_cast<std::ptrdiff_t>(i));
                        model.nodes.insert(model.nodes.begin(), n);
                        model.keys.insert(model.keys.begin(), k);
                    }
                    break;
                case 4:
                    if (!model.nodes.empty()) {  // move to the other list, or to the same one
                        const std::size_t to = pick(2);
                        const std::size_t i = pick(model.nodes.size());
                        Node* n = model.nodes[i];
                        std::string k = model.keys[i];
                        lists[to].adoptToFront(list, n);
                        model.nodes.erase(model.nodes.begin() + static_cast<std::ptrdiff_t>(i));
                        model.keys.erase(model.keys.begin() + static_cast<std::ptrdiff_t>(i));
                        models[to].nodes.insert(models[to].nodes.begin(), n);
                        models[to].keys.insert(models[to].keys.begin(), k);
                    }
                    break;
                case 5:
                    lists[0].swap(lists[1]);
                    std::swap(models[0], models[1]);
                    break;
                case 6:
                    if (!model.nodes.empty()) {
                        const std::size_t i = pick(model.nodes.size());
                        const std::string k = "r" + std::to_string(counter++);
                        const std::string old = list.replace(model.nodes[i], k, "w");
                        CHECK(old == model.keys[i]);
                        model.keys[i] = k;
                    }
                    break;
                default:
                    if (pick(6) == 0) {
                        list.clear();
                        model = Model{};
                    }
                    break;
            }
            for (int j = 0; j < 2; ++j) {
                const List& l = lists[j];
                const Model& m = models[j];
                CHECK(l.size() == m.nodes.size() && l.isConsistent());
                CHECK(l.front() == (m.nodes.empty() ? nullptr : m.nodes.front()));
                CHECK(l.back() == (m.nodes.empty() ? nullptr : m.nodes.back()));
                std::size_t i = 0;
                l.forEach([&](const Node& n) {
                    CHECK(&n == m.nodes[i] && n.key() == m.keys[i]);
                    ++i;
                });
                CHECK(i == m.nodes.size());
            }
        }
    }
}

int main() {
    emptyList();
    pushAndOrder();
    singleElement();
    eraseMiddleAndEnds();
    moveBackToFrontAndMiddle();
    adoptToFrontMovesNodeWithoutCopy();
    adoptToFrontEdgeCases();
    replaceKeepsNodeAndPosition();
    swapExchangesContents();
    forEachOrder();
    randomOperationsMatchModel();
    return 0;
}
