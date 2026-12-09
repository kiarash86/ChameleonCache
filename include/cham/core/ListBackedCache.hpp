#pragma once
#include "cham/core/ICache.hpp"
#include "cham/core/doubly_linked_list.hpp"
#include "cham/core/key_index.hpp"
#include <cassert>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace cham::core {

// Shared implementation of FIFO and LRU (Template Method). The subclass only decides how a
// hit or an update reorders the list:
//
//   list_  : doubly linked list; front = newest / most recently used, back = next victim
//   index_ : hash index key -> list node, for O(1) lookup (average)
//
// Invariants (checked by checkInvariants):
//   * the list is structurally sound and has exactly as many nodes as index_ has entries;
//   * every node is reachable from index_ through its own key, and every index key points
//     at the key string stored inside that same node;
//   * size() <= capacity().
class ListBackedCache : public ICache {
protected:
    using List = DoublyLinkedList<std::string, std::string>;
    using Node = List::Node;

    explicit ListBackedCache(std::size_t capacity) : capacity_(capacity) {
        if (capacity == 0) throw std::invalid_argument("cache capacity must be positive");
        reserveForCapacity(index_, capacity_);
    }

    // Policy hooks, called after a successful GET / after PUT on an existing key. They may
    // only reorder the list through touch() and must not throw.
    virtual void onHit(Node* node) noexcept = 0;
    virtual void onUpdate(Node* node) noexcept { (void)node; }
    void touch(Node* node) noexcept { list_.moveToFront(node); }

public:
    std::optional<std::string> get(const std::string& key) override {
        const auto it = index_.find(key);
        if (it == index_.end()) {
            ++stats_.misses;
            return std::nullopt;
        }
        Node* node = it->second;
        std::string value = node->value();  // may throw: nothing has changed yet
        ++stats_.hits;
        onHit(node);
        return value;
    }

    PutResult put(const std::string& key, const std::string& value) override {
        if (const auto it = index_.find(key); it != index_.end()) {
            it->second->value() = value;  // std::string assignment: no effect if it throws
            onUpdate(it->second);
            return {false, std::nullopt};
        }
        return index_.size() < capacity_ ? insertNew(key, value) : replaceVictim(key, value);
    }

    bool remove(const std::string& key) override {
        const auto it = index_.find(key);
        if (it == index_.end()) return false;
        Node* node = it->second;
        index_.erase(it);  // the index key points into the node, so erase it first
        list_.erase(node);
        return true;
    }

    [[nodiscard]] std::vector<Entry> snapshot() const override {
        std::vector<Entry> result;
        result.reserve(list_.size());
        list_.forEach([&](const Node& node) { result.push_back({node.key(), node.value()}); });
        return result;
    }

    void clear() override {
        index_.clear();
        list_.clear();
        stats_.reset();
    }

    [[nodiscard]] std::size_t size() const override { return list_.size(); }
    [[nodiscard]] std::size_t capacity() const override { return capacity_; }
    [[nodiscard]] const CacheStats& stats() const override { return stats_; }

    // Replaces entries and statistics with those of `other` (any policy); this cache keeps
    // its own capacity and policy. Order: `other`'s snapshot order, so the next victim of
    // `other` becomes the next victim here. Throws std::invalid_argument, changing nothing,
    // if `other` holds more entries than this cache's capacity.
    void assignFrom(const ICache& other) {
        if (&other == this) return;
        restore(other.snapshot(), other.stats());
    }

    // Replaces entries and statistics. `newestFirst` uses snapshot() order. All-or-nothing:
    // on std::invalid_argument (too many entries, duplicate key) or std::bad_alloc the cache
    // is left untouched.
    void restore(std::vector<Entry> newestFirst, const CacheStats& stats) {
        if (newestFirst.size() > capacity_)
            throw std::invalid_argument("restore: more entries than capacity");
        List staging;
        Index stagedIndex;
        reserveForCapacity(stagedIndex, capacity_);
        for (Entry& entry : newestFirst) {
            Node* node = staging.pushBack(std::move(entry.key), std::move(entry.value));
            if (!stagedIndex.emplace(std::string_view(node->key()), node).second)
                throw std::invalid_argument("restore: duplicate key");
        }
        // Commit. Nothing below can throw; the old state is destroyed with the locals.
        list_.swap(staging);
        index_.swap(stagedIndex);
        stats_ = stats;
    }

    // O(n); intended for tests and debugging.
    [[nodiscard]] bool checkInvariants() const {
        if (!list_.isConsistent() || index_.size() != list_.size() || list_.size() > capacity_)
            return false;
        bool valid = true;
        list_.forEach([&](const Node& node) {
            const auto it = index_.find(node.key());
            if (it == index_.end() || it->second != &node ||
                it->first.data() != node.key().data() || it->first.size() != node.key().size())
                valid = false;
        });
        return valid;
    }

private:
    using Index = KeyIndex<Node*>;

    // Room left: allocate a node and index it. All-or-nothing.
    PutResult insertNew(const std::string& key, const std::string& value) {
        Node* node = list_.pushFront(key, value);  // may throw: nothing has changed
        try {
            index_.emplace(std::string_view(node->key()), node);
        } catch (...) {
            list_.erase(node);
            throw;
        }
        return {true, std::nullopt};
    }

    // Cache full: instead of freeing the victim's node and allocating a new one, reuse the
    // node (and the index entry) for the new key. No allocation for short strings, and
    // nothing after the preparation step can throw, so the operation is all-or-nothing.
    PutResult replaceVictim(const std::string& key, const std::string& value) {
        Node* victim = list_.back();
        std::string newKey(key);  // preparation: these copies may throw, nothing is changed yet
        std::string newValue(value);

        auto handle = index_.extract(std::string_view(victim->key()));
        assert(!handle.empty());
        std::string evicted = list_.replace(victim, std::move(newKey), std::move(newValue));
        list_.moveToFront(victim);
        handle.key() = std::string_view(victim->key());
        handle.mapped() = victim;
        [[maybe_unused]] const auto reinserted = index_.insert(std::move(handle));
        assert(reinserted.inserted);
        ++stats_.evictions;

        PutResult result;
        result.inserted = true;
        result.evictedKey = std::move(evicted);
        return result;
    }

    List list_;
    Index index_;
    CacheStats stats_;
    std::size_t capacity_;
};
} // namespace cham::core
