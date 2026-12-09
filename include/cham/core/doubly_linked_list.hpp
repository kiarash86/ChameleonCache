#pragma once
#include <cstddef>
#include <type_traits>
#include <utility>

namespace cham::core {

// Owning doubly linked list with two sentinel nodes, so insertion and removal never need
// special cases for an empty or single-element list.
//
// Contract (same as std::list): a Node* handed to erase, moveToFront, replace or
// adoptToFront must belong to the list it is used with (adoptToFront: to `from`) and must
// not have been erased. A node keeps its address until it is erased or the list is cleared,
// so callers may keep Node* in an index.
//
// Every operation is O(1) except clear, forEach and isConsistent, which are O(n).
template <typename K, typename V>
class DoublyLinkedList {
    static_assert(std::is_nothrow_move_constructible_v<K> && std::is_nothrow_move_assignable_v<K> &&
                      std::is_nothrow_move_constructible_v<V> &&
                      std::is_nothrow_move_assignable_v<V>,
                  "keys and values must be nothrow-movable: replace() and the caches rely on it");

public:
    class Node {
    public:
        Node(const Node&) = delete;
        Node& operator=(const Node&) = delete;

        [[nodiscard]] const K& key() const noexcept { return key_; }
        [[nodiscard]] V& value() noexcept { return value_; }
        [[nodiscard]] const V& value() const noexcept { return value_; }

    private:
        friend class DoublyLinkedList<K, V>;
        Node() = default;  // sentinels
        Node(K key, V value) : key_(std::move(key)), value_(std::move(value)) {}

        K key_{};
        V value_{};
        Node* prev_ = nullptr;
        Node* next_ = nullptr;
    };

    DoublyLinkedList() { setChain(nullptr, nullptr, 0); }
    ~DoublyLinkedList() { clear(); }
    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;
    DoublyLinkedList(DoublyLinkedList&&) = delete;
    DoublyLinkedList& operator=(DoublyLinkedList&&) = delete;

    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }

    // Allocates a node (may throw std::bad_alloc, in which case the list is unchanged).
    Node* pushFront(K key, V value) {
        Node* node = new Node(std::move(key), std::move(value));
        linkAfter(node, &head_);
        ++size_;
        return node;
    }
    Node* pushBack(K key, V value) {
        Node* node = new Node(std::move(key), std::move(value));
        linkAfter(node, tail_.prev_);
        ++size_;
        return node;
    }

    void erase(Node* node) noexcept {
        unlink(node);
        delete node;
        --size_;
    }

    void moveToFront(Node* node) noexcept {
        if (node == head_.next_) return;
        unlink(node);
        linkAfter(node, &head_);
    }

    // Moves `node` from `from` to the front of this list without copying it.
    void adoptToFront(DoublyLinkedList& from, Node* node) noexcept {
        if (&from == this) {
            moveToFront(node);
            return;
        }
        from.unlink(node);
        --from.size_;
        linkAfter(node, &head_);
        ++size_;
    }

    // Stores a new key and value in an existing node (which keeps its address and position)
    // and returns the old key. The arguments are taken by value, so any copy that may throw
    // happens at the call site, before the node is touched.
    K replace(Node* node, K key, V value) noexcept {
        K old = std::move(node->key_);
        node->key_ = std::move(key);
        node->value_ = std::move(value);
        return old;
    }

    // Exchanges the contents of two lists in O(1). Node addresses do not change.
    void swap(DoublyLinkedList& other) noexcept {
        if (this == &other) return;
        Node* myFirst = head_.next_;
        Node* myLast = tail_.prev_;
        const std::size_t myCount = size_;
        Node* theirFirst = other.head_.next_;
        Node* theirLast = other.tail_.prev_;
        const std::size_t theirCount = other.size_;
        setChain(theirFirst, theirLast, theirCount);
        other.setChain(myFirst, myLast, myCount);
    }

    [[nodiscard]] Node* front() noexcept { return empty() ? nullptr : head_.next_; }
    [[nodiscard]] const Node* front() const noexcept { return empty() ? nullptr : head_.next_; }
    [[nodiscard]] Node* back() noexcept { return empty() ? nullptr : tail_.prev_; }
    [[nodiscard]] const Node* back() const noexcept { return empty() ? nullptr : tail_.prev_; }

    void clear() noexcept {
        Node* current = head_.next_;
        while (current != &tail_) {
            Node* next = current->next_;
            delete current;
            current = next;
        }
        setChain(nullptr, nullptr, 0);
    }

    // Calls function(const Node&) for every node, front to back.
    template <typename F>
    void forEach(F&& function) const {
        for (const Node* node = head_.next_; node != &tail_; node = node->next_) function(*node);
    }

    // Walks the list in both directions and verifies every link and the size counter. O(n).
    [[nodiscard]] bool isConsistent() const noexcept {
        if (head_.prev_ != nullptr || tail_.next_ != nullptr) return false;
        std::size_t forward = 0;
        const Node* previous = &head_;
        for (const Node* node = head_.next_; node != &tail_; node = node->next_) {
            if (node == nullptr || node->prev_ != previous || ++forward > size_) return false;
            previous = node;
        }
        if (forward != size_ || tail_.prev_ != previous) return false;
        std::size_t backward = 0;
        const Node* following = &tail_;
        for (const Node* node = tail_.prev_; node != &head_; node = node->prev_) {
            if (node == nullptr || node->next_ != following || ++backward > size_) return false;
            following = node;
        }
        return backward == size_ && head_.next_ == following;
    }

private:
    static void unlink(Node* node) noexcept {
        node->prev_->next_ = node->next_;
        node->next_->prev_ = node->prev_;
    }
    static void linkAfter(Node* node, Node* before) noexcept {
        node->prev_ = before;
        node->next_ = before->next_;
        before->next_->prev_ = node;
        before->next_ = node;
    }
    // Makes first..last (count nodes) the content of this list; count == 0 empties it.
    void setChain(Node* first, Node* last, std::size_t count) noexcept {
        size_ = count;
        if (count == 0) {
            head_.next_ = &tail_;
            tail_.prev_ = &head_;
            return;
        }
        head_.next_ = first;
        first->prev_ = &head_;
        tail_.prev_ = last;
        last->next_ = &tail_;
    }

    Node head_;
    Node tail_;
    std::size_t size_ = 0;
};
} // namespace cham::core
