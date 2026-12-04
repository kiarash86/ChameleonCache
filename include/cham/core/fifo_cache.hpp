#pragma once

#include "cham/core/cache.hpp"
#include "cham/core/doubly_linked_list.hpp"

#include <cstddef>
#include <optional>
#include <unordered_map>
#include <utility>

namespace cham::core {

// FIFO evicts the entry that has been resident for the longest time.
// Reads and updates do not change insertion order.
template <typename Key, typename Value, typename Hash = std::hash<Key>,
          typename KeyEqual = std::equal_to<Key>>
class FifoCache final : public Cache<Key, Value> {
private:
    struct Entry {
        Key key;
        Value value;
    };

    using List = DoublyLinkedList<Entry>;
    using Node = typename List::Node;

public:
    explicit FifoCache(std::size_t capacity) : capacity_(capacity) {}

    [[nodiscard]] std::size_t size() const noexcept override {
        return entries_.size();
    }

    [[nodiscard]] std::size_t capacity() const noexcept override {
        return capacity_;
    }

    [[nodiscard]] bool empty() const noexcept override {
        return entries_.empty();
    }

    [[nodiscard]] bool contains(const Key& key) const override {
        return index_.find(key) != index_.end();
    }

    std::optional<Value> get(const Key& key) const override {
        const auto it = index_.find(key);
        if (it == index_.end()) {
            return std::nullopt;
        }
        return it->second->value.value;
    }

    void put(const Key& key, const Value& value) override {
        if (capacity_ == 0) {
            return;
        }

        const auto existing = index_.find(key);
        if (existing != index_.end()) {
            existing->second->value.value = value;
            return;
        }

        if (entries_.size() == capacity_) {
            Node* oldest = entries_.tail();
            index_.erase(oldest->value.key);
            entries_.erase(oldest);
        }

        Node* inserted = entries_.push_front(Entry{key, value});
        index_.emplace(inserted->value.key, inserted);
    }

    bool erase(const Key& key) override {
        const auto it = index_.find(key);
        if (it == index_.end()) {
            return false;
        }
        entries_.erase(it->second);
        index_.erase(it);
        return true;
    }

    void clear() noexcept override {
        index_.clear();
        entries_.clear();
    }

private:
    std::size_t capacity_;
    List entries_;
    std::unordered_map<Key, Node*, Hash, KeyEqual> index_;
};

}  // namespace cham::core
