#pragma once
#include "cham/core/doubly_linked_list.hpp"
#include "cham/core/ICache.hpp"
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace cham::core {

// Shared Template Method implementation for FIFO and LRU.
// The list is ordered MRU/newest at front and eviction candidate at back.
class ListBackedCache : public ICache {
protected:
    using List = DoublyLinkedList<std::string, std::string>;
    using Node = typename List::Node;

    explicit ListBackedCache(std::size_t capacity) : capacity_(capacity) {
        if (capacity == 0) throw std::invalid_argument("cache capacity must be positive");
    }
    virtual void onHit(Node* node) = 0;
    virtual void onUpdate(Node* node) { (void)node; }

    List list_;
    std::unordered_map<std::string, Node*> index_;
    CacheStats stats_;
    std::size_t capacity_;

public:
    [[nodiscard]] std::optional<std::string> get(const std::string& key) override {
        const auto it = index_.find(key);
        if (it == index_.end()) { ++stats_.misses; return std::nullopt; }
        ++stats_.hits;
        onHit(it->second);
        return it->second->value;
    }

    [[nodiscard]] PutResult put(const std::string& key, const std::string& value) override {
        const auto found = index_.find(key);
        if (found != index_.end()) {
            found->second->value = value;
            onUpdate(found->second);
            return {false, std::nullopt};
        }
        PutResult result{true, std::nullopt};
        if (index_.size() == capacity_) {
            Node* victim = list_.back();
            result.evictedKey = victim->key;
            index_.erase(victim->key);
            list_.erase(victim);
            ++stats_.evictions;
        }
        Node* node = list_.pushFront(key, value);
        index_.emplace(key, node);
        return result;
    }

    [[nodiscard]] bool remove(const std::string& key) override {
        const auto it = index_.find(key);
        if (it == index_.end()) return false;
        list_.erase(it->second);
        index_.erase(it);
        return true;
    }

    [[nodiscard]] std::vector<Entry> snapshot() const override {
        std::vector<Entry> result;
        result.reserve(index_.size());
        list_.forEach([&](const Node& node) { result.push_back({node.key, node.value}); });
        return result;
    }

    void clear() override {
        index_.clear();
        list_.clear();
        stats_.reset();
    }
    [[nodiscard]] std::size_t size() const override { return index_.size(); }
    [[nodiscard]] std::size_t capacity() const override { return capacity_; }
    [[nodiscard]] const CacheStats& stats() const override { return stats_; }

    // Replaces the contents with `newestFirst` (front = newest/MRU, same order as
    // snapshot()) and `stats`. Used to switch policies without losing state.
    void restore(const std::vector<Entry>& newestFirst, const CacheStats& stats) {
        if (newestFirst.size() > capacity_)
            throw std::invalid_argument("restore: more entries than capacity");
        clear();
        for (const auto& entry : newestFirst) {
            if (index_.count(entry.key) != 0) {
                clear();
                throw std::invalid_argument("restore: duplicate key");
            }
            index_.emplace(entry.key, list_.pushBack(entry.key, entry.value));
        }
        stats_ = stats;
    }

    [[nodiscard]] bool checkInvariants() const {
        if (index_.size() != list_.size() || index_.size() > capacity_) return false;
        bool valid = true;
        list_.forEach([&](const Node& node) {
            const auto it = index_.find(node.key);
            if (it == index_.end() || it->second != &node) valid = false;
        });
        return valid;
    }
};
} // namespace cham::core
