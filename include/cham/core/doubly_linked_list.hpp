#pragma once

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <utility>

namespace cham::core {

// An owning doubly linked list. Node pointers remain stable until that node is erased.
template <typename T>
class DoublyLinkedList {
public:
    struct Node {
        T value;
        Node* prev = nullptr;
        Node* next = nullptr;

    private:
        friend class DoublyLinkedList<T>;
        const DoublyLinkedList<T>* owner = nullptr;

        template <typename U>
        explicit Node(U&& item) : value(std::forward<U>(item)) {}
    };

    DoublyLinkedList() = default;
    ~DoublyLinkedList() { clear(); }

    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;
    DoublyLinkedList(DoublyLinkedList&&) = delete;
    DoublyLinkedList& operator=(DoublyLinkedList&&) = delete;

    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }
    [[nodiscard]] std::size_t size() const noexcept { return size_; }

    template <typename U>
    Node* push_front(U&& value) {
        Node* node = new Node(std::forward<U>(value));
        node->owner = this;
        node->next = head_;
        if (head_ != nullptr) {
            head_->prev = node;
        } else {
            tail_ = node;
        }
        head_ = node;
        ++size_;
        return node;
    }

    template <typename U>
    Node* push_back(U&& value) {
        Node* node = new Node(std::forward<U>(value));
        node->owner = this;
        node->prev = tail_;
        if (tail_ != nullptr) {
            tail_->next = node;
        } else {
            head_ = node;
        }
        tail_ = node;
        ++size_;
        return node;
    }

    bool erase(Node* node) noexcept {
        if (node == nullptr || node->owner != this) {
            return false;
        }

        if (node->prev != nullptr) {
            node->prev->next = node->next;
        } else {
            head_ = node->next;
        }

        if (node->next != nullptr) {
            node->next->prev = node->prev;
        } else {
            tail_ = node->prev;
        }

        node->owner = nullptr;
        delete node;
        --size_;
        return true;
    }

    bool move_to_front(Node* node) noexcept {
        if (node == nullptr || node->owner != this) {
            return false;
        }
        if (node == head_) {
            return true;
        }

        if (node->prev != nullptr) {
            node->prev->next = node->next;
        }
        if (node->next != nullptr) {
            node->next->prev = node->prev;
        } else {
            tail_ = node->prev;
        }

        node->prev = nullptr;
        node->next = head_;
        head_->prev = node;
        head_ = node;
        return true;
    }

    std::optional<T> pop_front() {
        if (head_ == nullptr) {
            return std::nullopt;
        }
        T value = std::move(head_->value);
        erase(head_);
        return value;
    }

    std::optional<T> pop_back() {
        if (tail_ == nullptr) {
            return std::nullopt;
        }
        T value = std::move(tail_->value);
        erase(tail_);
        return value;
    }

    T& front() {
        if (head_ == nullptr) {
            throw std::out_of_range("DoublyLinkedList::front on empty list");
        }
        return head_->value;
    }

    const T& front() const {
        if (head_ == nullptr) {
            throw std::out_of_range("DoublyLinkedList::front on empty list");
        }
        return head_->value;
    }

    T& back() {
        if (tail_ == nullptr) {
            throw std::out_of_range("DoublyLinkedList::back on empty list");
        }
        return tail_->value;
    }

    const T& back() const {
        if (tail_ == nullptr) {
            throw std::out_of_range("DoublyLinkedList::back on empty list");
        }
        return tail_->value;
    }

    Node* head() noexcept { return head_; }
    const Node* head() const noexcept { return head_; }
    Node* tail() noexcept { return tail_; }
    const Node* tail() const noexcept { return tail_; }

    void clear() noexcept {
        while (head_ != nullptr) {
            Node* next = head_->next;
            head_->owner = nullptr;
            delete head_;
            head_ = next;
        }
        tail_ = nullptr;
        size_ = 0;
    }

private:
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;
};

}  // namespace cham::core
