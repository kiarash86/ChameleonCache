#include "cham/core/doubly_linked_list.hpp"
#include <cassert>
#include <string>
int main() {
    cham::core::DoublyLinkedList<std::string,std::string> list;
    assert(list.empty() && list.front()==nullptr && list.back()==nullptr);
    auto* b=list.pushFront("B","2"); list.pushFront("A","1"); list.pushBack("C","3");
    assert(list.size()==3 && list.front()->key=="A" && list.back()->key=="C");
    list.moveToFront(b); assert(list.front()->key=="B");
    list.erase(b); assert(list.size()==2 && list.front()->key=="A");
    list.clear(); assert(list.empty() && list.front()==nullptr && list.back()==nullptr);
}