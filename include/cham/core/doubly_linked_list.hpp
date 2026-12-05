#pragma once
#include <cstddef>
#include <utility>

namespace cham::core {

// Owning doubly-linked list with two sentinel nodes. Real node addresses stay stable
// until erase/clear; copying and moving are disabled to keep ownership unambiguous.
template <typename K, typename V>
class DoublyLinkedList {
public:
    struct Node {
        K key{};
        V value{};
        Node* prev = nullptr;
        Node* next = nullptr;
        bool sentinel = false;
    private:
        friend class DoublyLinkedList<K, V>;
        const DoublyLinkedList<K, V>* owner = nullptr;
        Node() : sentinel(true) {}
        Node(const K& k, const V& v) : key(k), value(v) {}
    };

    DoublyLinkedList() {
        head_.next = &tail_;
        tail_.prev = &head_;
        head_.owner = tail_.owner = this;
    }
    ~DoublyLinkedList() { clear(); }
    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;
    DoublyLinkedList(DoublyLinkedList&&) = delete;
    DoublyLinkedList& operator=(DoublyLinkedList&&) = delete;

    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }

    Node* pushFront(const K& key, const V& value) {
        return insertBetween(key, value, &head_, head_.next);
    }
    Node* pushBack(const K& key, const V& value) {
        return insertBetween(key, value, tail_.prev, &tail_);
    }
    void erase(Node* node) noexcept {
        if (!ownsRealNode(node)) return;
        node->prev->next = node->next;
        node->next->prev = node->prev;
        node->owner = nullptr;
        delete node;
        --size_;
    }
    void moveToFront(Node* node) noexcept {
        if (!ownsRealNode(node) || node == head_.next) return;
        node->prev->next = node->next;
        node->next->prev = node->prev;
        node->prev = &head_;
        node->next = head_.next;
        head_.next->prev = node;
        head_.next = node;
    }
    // Moves `node` from `from` to the front of this list in O(1). The node is not copied:
    // its address stays valid. Ignored if `from` does not own `node`.
    void adoptToFront(DoublyLinkedList& from, Node* node) noexcept {
        if (&from == this) { moveToFront(node); return; }
        if (!from.ownsRealNode(node)) return;
        node->prev->next = node->next;
        node->next->prev = node->prev;
        --from.size_;
        node->owner = this;
        node->prev = &head_;
        node->next = head_.next;
        head_.next->prev = node;
        head_.next = node;
        ++size_;
    }
    [[nodiscard]] Node* front() noexcept { return empty() ? nullptr : head_.next; }
    [[nodiscard]] const Node* front() const noexcept { return empty() ? nullptr : head_.next; }
    [[nodiscard]] Node* back() noexcept { return empty() ? nullptr : tail_.prev; }
    [[nodiscard]] const Node* back() const noexcept { return empty() ? nullptr : tail_.prev; }

    void clear() noexcept {
        Node* current = head_.next;
        while (current != &tail_) {
            Node* next = current->next;
            current->owner = nullptr;
            delete current;
            current = next;
        }
        head_.next = &tail_;
        tail_.prev = &head_;
        size_ = 0;
    }

    template <typename F>
    void forEach(F&& function) const {
        for (const Node* node = head_.next; node != &tail_; node = node->next)
            function(*node);
    }

private:
    Node head_{};
    Node tail_{};
    std::size_t size_ = 0;

    Node* insertBetween(const K& key, const V& value, Node* before, Node* after) {
        Node* node = new Node(key, value);
        node->owner = this;
        node->prev = before;
        node->next = after;
        before->next = node;
        after->prev = node;
        ++size_;
        return node;
    }
    [[nodiscard]] bool ownsRealNode(const Node* node) const noexcept {
        return node != nullptr && !node->sentinel && node->owner == this;
    }
};
} // namespace cham::core
