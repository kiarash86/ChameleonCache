#include "cham/core/doubly_linked_list.hpp"

#include <cassert>
#include <stdexcept>

int main() {
    using cham::core::DoublyLinkedList;

    DoublyLinkedList<int> list;
    assert(list.empty());
    assert(list.size() == 0);
    assert(!list.pop_front().has_value());
    assert(!list.pop_back().has_value());

    bool threw = false;
    try {
        (void)list.front();
    } catch (const std::out_of_range&) {
        threw = true;
    }
    assert(threw);

    auto* two = list.push_front(2);
    list.push_front(1);
    list.push_back(3);
    assert(list.size() == 3);
    assert(list.front() == 1);
    assert(list.back() == 3);

    assert(list.move_to_front(two));
    assert(list.front() == 2);
    assert(list.back() == 3);

    assert(list.erase(two));
    assert(list.size() == 2);
    assert(list.front() == 1);
    assert(list.back() == 3);
    assert(!list.erase(nullptr));

    DoublyLinkedList<int> other;
    auto* foreign = other.push_back(9);
    assert(!list.erase(foreign));

    assert(list.pop_front().value() == 1);
    assert(list.pop_back().value() == 3);
    assert(list.empty());

    list.push_back(4);
    list.push_back(5);
    list.clear();
    assert(list.empty());
    assert(list.size() == 0);
    return 0;
}
