#pragma once
#include "cham/core/doubly_linked_list.hpp"
#include "cham/core/ICache.hpp"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace cham::core {

struct FreqEntry {
    std::string key;
    std::string value;
    std::uint64_t frequency = 0;
};

// Least-Frequently-Used cache with LRU tie-breaking; every operation is O(1) on average.
//
// Rules
//  * A new entry starts with frequency 1.
//  * Every successful GET increases the entry's frequency by one. PUT on an existing key
//    changes only the value (and counts as a use for recency); its frequency is unchanged.
//  * When the cache is full, the entry with the lowest frequency is evicted; among equal
//    frequencies, the least recently used one goes first.
//  * REMOVE drops the entry and its frequency (not counted as an eviction).
//
// Structure
//  * index_   : key -> (node, bucket)                           O(1) lookup
//  * buckets  : doubly linked list of frequency buckets, ascending by frequency. Each
//               bucket owns a doubly linked list of its entries (front = most recent).
//               Buckets are never empty, so the first bucket is always the minimum
//               frequency and its back() is the eviction victim.
class LfuCache final : public ICache {
    using List = DoublyLinkedList<std::string, std::string>;
    using Node = List::Node;

    struct Bucket {
        std::uint64_t freq = 0;
        List items;
        Bucket* prev = nullptr;
        Bucket* next = nullptr;
    };
    struct Slot {
        Node* node;
        Bucket* bucket;
    };

public:
    explicit LfuCache(std::size_t capacity) : capacity_(capacity) {
        if (capacity == 0) throw std::invalid_argument("cache capacity must be positive");
        head_.next = &tail_;
        tail_.prev = &head_;
    }
    ~LfuCache() override { deleteBuckets(); }
    LfuCache(const LfuCache&) = delete;
    LfuCache& operator=(const LfuCache&) = delete;
    LfuCache(LfuCache&&) = delete;
    LfuCache& operator=(LfuCache&&) = delete;

    [[nodiscard]] std::optional<std::string> get(const std::string& key) override {
        const auto it = index_.find(key);
        if (it == index_.end()) { ++stats_.misses; return std::nullopt; }
        ++stats_.hits;
        promote(it->second);
        return it->second.node->value;
    }

    [[nodiscard]] PutResult put(const std::string& key, const std::string& value) override {
        const auto found = index_.find(key);
        if (found != index_.end()) {
            found->second.node->value = value;
            found->second.bucket->items.moveToFront(found->second.node);  // a use, for recency
            return {false, std::nullopt};
        }
        PutResult result{true, std::nullopt};
        if (index_.size() == capacity_) result.evictedKey = evictOne();
        insertNew(key, value);
        return result;
    }

    [[nodiscard]] bool remove(const std::string& key) override {
        const auto it = index_.find(key);
        if (it == index_.end()) return false;
        Bucket* bucket = it->second.bucket;
        bucket->items.erase(it->second.node);
        index_.erase(it);
        if (bucket->items.empty()) unlinkAndDelete(bucket);
        return true;
    }

    // Order: highest frequency first; within one frequency, most recently used first.
    // The last element is therefore the next eviction victim.
    [[nodiscard]] std::vector<Entry> snapshot() const override {
        std::vector<Entry> result;
        result.reserve(index_.size());
        for (const Bucket* b = tail_.prev; b != &head_; b = b->prev)
            b->items.forEach([&](const Node& n) { result.push_back({n.key, n.value}); });
        return result;
    }

    // Same order as snapshot(), with each entry's frequency.
    [[nodiscard]] std::vector<FreqEntry> frequencySnapshot() const {
        std::vector<FreqEntry> result;
        result.reserve(index_.size());
        for (const Bucket* b = tail_.prev; b != &head_; b = b->prev)
            b->items.forEach([&](const Node& n) { result.push_back({n.key, n.value, b->freq}); });
        return result;
    }

    [[nodiscard]] std::optional<std::uint64_t> frequencyOf(const std::string& key) const {
        const auto it = index_.find(key);
        if (it == index_.end()) return std::nullopt;
        return it->second.bucket->freq;
    }

    void clear() override {
        index_.clear();
        deleteBuckets();
        stats_.reset();
    }
    [[nodiscard]] std::size_t size() const override { return index_.size(); }
    [[nodiscard]] std::size_t capacity() const override { return capacity_; }
    [[nodiscard]] const CacheStats& stats() const override { return stats_; }
    [[nodiscard]] PolicyType policy() const override { return PolicyType::LFU; }

    // Replaces the contents with `newestFirst` (same order as snapshot()), all with
    // frequency 1, and sets the statistics. On invalid input nothing is changed.
    void restore(const std::vector<Entry>& newestFirst, const CacheStats& stats) {
        std::vector<FreqEntry> converted;
        converted.reserve(newestFirst.size());
        for (const auto& e : newestFirst) converted.push_back({e.key, e.value, 1});
        restoreWithFrequencies(converted, stats);
    }

    // Replaces the contents with `entries` (same order as frequencySnapshot(): among equal
    // frequencies, most recently used first) and sets the statistics. The input is fully
    // validated first, so on invalid input nothing is changed.
    void restoreWithFrequencies(const std::vector<FreqEntry>& entries, const CacheStats& stats) {
        if (entries.size() > capacity_)
            throw std::invalid_argument("restore: more entries than capacity");
        std::unordered_set<std::string> seen;
        seen.reserve(entries.size());
        for (const auto& e : entries) {
            if (e.frequency == 0) throw std::invalid_argument("restore: frequency must be >= 1");
            if (!seen.insert(e.key).second) throw std::invalid_argument("restore: duplicate key");
        }
        clear();
        std::vector<const FreqEntry*> ordered;
        ordered.reserve(entries.size());
        for (const auto& e : entries) ordered.push_back(&e);
        std::stable_sort(ordered.begin(), ordered.end(),
                         [](const FreqEntry* a, const FreqEntry* b) { return a->frequency < b->frequency; });
        Bucket* bucket = nullptr;
        for (const FreqEntry* e : ordered) {
            if (bucket == nullptr || bucket->freq != e->frequency)
                bucket = newBucketAfter(tail_.prev, e->frequency);
            Node* node = bucket->items.pushBack(e->key, e->value);
            index_.emplace(e->key, Slot{node, bucket});
        }
        stats_ = stats;
    }

    [[nodiscard]] bool checkInvariants() const {
        if (index_.size() > capacity_) return false;
        if (head_.prev != nullptr || tail_.next != nullptr) return false;
        std::size_t counted = 0;
        std::uint64_t previousFreq = 0;
        const Bucket* previous = &head_;
        for (const Bucket* b = head_.next; b != &tail_; b = b->next) {
            if (b == nullptr) return false;                       // broken chain
            if (b->prev != previous) return false;
            if (b->freq == 0 || b->freq <= previousFreq) return false;  // strictly ascending
            if (b->items.empty()) return false;                   // no empty buckets
            bool consistent = true;
            b->items.forEach([&](const Node& n) {
                const auto it = index_.find(n.key);
                if (it == index_.end() || it->second.node != &n || it->second.bucket != b)
                    consistent = false;
            });
            if (!consistent) return false;
            counted += b->items.size();
            previousFreq = b->freq;
            previous = b;
        }
        return tail_.prev == previous && counted == index_.size();
    }

private:
    Bucket* newBucketAfter(Bucket* before, std::uint64_t freq) {
        Bucket* bucket = new Bucket;
        bucket->freq = freq;
        bucket->prev = before;
        bucket->next = before->next;
        before->next->prev = bucket;
        before->next = bucket;
        return bucket;
    }

    void unlinkAndDelete(Bucket* bucket) noexcept {
        bucket->prev->next = bucket->next;
        bucket->next->prev = bucket->prev;
        delete bucket;
    }

    void deleteBuckets() noexcept {
        for (Bucket* b = head_.next; b != &tail_;) {
            Bucket* next = b->next;
            delete b;
            b = next;
        }
        head_.next = &tail_;
        tail_.prev = &head_;
    }

    // Moves the entry from frequency f to f+1 (creating that bucket if needed).
    void promote(Slot& slot) {
        Bucket* current = slot.bucket;
        if (current->freq == std::numeric_limits<std::uint64_t>::max()) {  // saturated
            current->items.moveToFront(slot.node);
            return;
        }
        const std::uint64_t target = current->freq + 1;
        Bucket* next = current->next;
        if (next == &tail_ || next->freq != target) next = newBucketAfter(current, target);
        next->items.adoptToFront(current->items, slot.node);
        slot.bucket = next;
        if (current->items.empty()) unlinkAndDelete(current);
    }

    // Removes and returns the key of the lowest-frequency, least recently used entry.
    std::string evictOne() {
        Bucket* bucket = head_.next;  // lowest frequency; buckets are never empty
        Node* victim = bucket->items.back();
        std::string key = victim->key;
        bucket->items.erase(victim);
        index_.erase(key);
        if (bucket->items.empty()) unlinkAndDelete(bucket);
        ++stats_.evictions;
        return key;
    }

    void insertNew(const std::string& key, const std::string& value) {
        Bucket* bucket = head_.next;
        if (bucket == &tail_ || bucket->freq != 1) bucket = newBucketAfter(&head_, 1);
        Node* node = bucket->items.pushFront(key, value);
        index_.emplace(key, Slot{node, bucket});
    }

    std::size_t capacity_;
    CacheStats stats_;
    std::unordered_map<std::string, Slot> index_;
    Bucket head_;  // sentinels of the bucket list
    Bucket tail_;
};
} // namespace cham::core
