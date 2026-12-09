#pragma once
#include "cham/core/ICache.hpp"
#include "cham/core/doubly_linked_list.hpp"
#include "cham/core/key_index.hpp"
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace cham::core {

struct FreqEntry {
    std::string key;
    std::string value;
    std::uint64_t frequency = 0;
};

// Least Frequently Used with LRU tie-breaking. Every operation is O(1) on average.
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
//  * index_   : key -> (node, bucket), O(1) lookup (average)
//  * buckets  : doubly linked list of frequency buckets in strictly ascending frequency.
//               Each bucket owns a doubly linked list of its entries (front = most recent).
//               Buckets are never empty, so the first bucket always holds the minimum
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
    using Index = KeyIndex<Slot>;

public:
    explicit LfuCache(std::size_t capacity) : capacity_(capacity) {
        if (capacity == 0) throw std::invalid_argument("cache capacity must be positive");
        head_.next = &tail_;
        tail_.prev = &head_;
        reserveForCapacity(index_, capacity_);
    }
    ~LfuCache() override { deleteBuckets(); }
    LfuCache(const LfuCache&) = delete;
    LfuCache& operator=(const LfuCache&) = delete;

    std::optional<std::string> get(const std::string& key) override {
        const auto it = index_.find(key);
        if (it == index_.end()) {
            ++stats_.misses;
            return std::nullopt;
        }
        std::string value = it->second.node->value();  // may throw: nothing has changed yet
        promote(it->second);  // may throw, but only before changing anything
        ++stats_.hits;
        return value;
    }

    PutResult put(const std::string& key, const std::string& value) override {
        if (const auto it = index_.find(key); it != index_.end()) {
            Slot& slot = it->second;
            slot.node->value() = value;  // std::string assignment: no effect if it throws
            slot.bucket->items.moveToFront(slot.node);  // counts as a use, for recency only
            return {false, std::nullopt};
        }
        return index_.size() < capacity_ ? insertNew(key, value) : replaceVictim(key, value);
    }

    bool remove(const std::string& key) override {
        const auto it = index_.find(key);
        if (it == index_.end()) return false;
        const Slot slot = it->second;
        index_.erase(it);  // the index key points into the node, so erase it first
        slot.bucket->items.erase(slot.node);
        if (slot.bucket->items.empty()) unlinkAndDelete(slot.bucket);
        return true;
    }

    // Order: highest frequency first; within one frequency, most recently used first.
    // The last element is therefore the next eviction victim.
    [[nodiscard]] std::vector<Entry> snapshot() const override {
        std::vector<Entry> result;
        result.reserve(index_.size());
        for (const Bucket* b = tail_.prev; b != &head_; b = b->prev)
            b->items.forEach([&](const Node& n) { result.push_back({n.key(), n.value()}); });
        return result;
    }

    // Same order as snapshot(), with each entry's frequency.
    [[nodiscard]] std::vector<FreqEntry> frequencySnapshot() const {
        std::vector<FreqEntry> result;
        result.reserve(index_.size());
        for (const Bucket* b = tail_.prev; b != &head_; b = b->prev)
            b->items.forEach(
                [&](const Node& n) { result.push_back({n.key(), n.value(), b->freq}); });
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

    // Replaces entries and statistics with those of `other`; this cache keeps its own
    // capacity. From another LFU cache the frequencies are kept; from FIFO/LRU every entry
    // gets frequency 1 and `other`'s snapshot order is kept. Throws std::invalid_argument,
    // changing nothing, if `other` holds more entries than this cache's capacity.
    void assignFrom(const ICache& other) {
        if (&other == this) return;
        if (const auto* lfu = dynamic_cast<const LfuCache*>(&other))
            restoreWithFrequencies(lfu->frequencySnapshot(), lfu->stats());
        else
            restore(other.snapshot(), other.stats());
    }

    // Replaces entries and statistics; `newestFirst` uses snapshot() order, all frequencies
    // become 1. All-or-nothing, like restoreWithFrequencies.
    void restore(std::vector<Entry> newestFirst, const CacheStats& stats) {
        std::vector<FreqEntry> converted;
        converted.reserve(newestFirst.size());
        for (Entry& e : newestFirst) converted.push_back({std::move(e.key), std::move(e.value), 1});
        restoreWithFrequencies(std::move(converted), stats);
    }

    // Replaces entries and statistics. `entries` uses frequencySnapshot() order (among equal
    // frequencies, most recently used first). All-or-nothing: on std::invalid_argument (too
    // many entries, frequency 0, duplicate key) or std::bad_alloc nothing is changed.
    void restoreWithFrequencies(std::vector<FreqEntry> entries, const CacheStats& stats) {
        if (entries.size() > capacity_)
            throw std::invalid_argument("restore: more entries than capacity");
        for (const FreqEntry& e : entries)
            if (e.frequency == 0) throw std::invalid_argument("restore: frequency must be >= 1");

        LfuCache staged(capacity_);  // built on the side, swapped in at the end
        std::stable_sort(entries.begin(), entries.end(),
                         [](const FreqEntry& a, const FreqEntry& b) {
                             return a.frequency < b.frequency;
                         });
        Bucket* bucket = nullptr;
        for (FreqEntry& e : entries) {
            if (bucket == nullptr || bucket->freq != e.frequency)
                bucket = staged.appendBucket(e.frequency);
            Node* node = bucket->items.pushBack(std::move(e.key), std::move(e.value));
            if (!staged.index_.emplace(std::string_view(node->key()), Slot{node, bucket}).second)
                throw std::invalid_argument("restore: duplicate key");
        }
        // Commit. Nothing below can throw; the old state is destroyed together with `staged`.
        swapState(staged);
        stats_ = stats;
    }

    // O(n); intended for tests and debugging.
    [[nodiscard]] bool checkInvariants() const {
        if (index_.size() > capacity_ || head_.prev != nullptr || tail_.next != nullptr)
            return false;
        std::size_t counted = 0;
        std::uint64_t previousFreq = 0;
        const Bucket* previous = &head_;
        for (const Bucket* b = head_.next; b != &tail_; b = b->next) {
            if (b == nullptr || b->prev != previous) return false;
            // frequencies are >= 1 and strictly ascending
            if (b->freq <= previousFreq) return false;
            if (b->items.empty() || !b->items.isConsistent()) return false;
            bool consistent = true;
            b->items.forEach([&](const Node& n) {
                const auto it = index_.find(n.key());
                if (it == index_.end() || it->second.node != &n || it->second.bucket != b ||
                    it->first.data() != n.key().data() || it->first.size() != n.key().size())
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
    // ---- bucket list ------------------------------------------------------------------
    static void linkAfter(Bucket* before, Bucket* bucket) noexcept {
        bucket->prev = before;
        bucket->next = before->next;
        before->next->prev = bucket;
        before->next = bucket;
    }
    static void unlinkAndDelete(Bucket* bucket) noexcept {
        bucket->prev->next = bucket->next;
        bucket->next->prev = bucket->prev;
        delete bucket;
    }
    Bucket* appendBucket(std::uint64_t freq) {
        Bucket* bucket = new Bucket;
        bucket->freq = freq;
        linkAfter(tail_.prev, bucket);
        return bucket;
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
    // Makes first..last the bucket chain; nullptr empties it.
    void setChain(Bucket* first, Bucket* last) noexcept {
        if (first == nullptr) {
            head_.next = &tail_;
            tail_.prev = &head_;
            return;
        }
        head_.next = first;
        first->prev = &head_;
        tail_.prev = last;
        last->next = &tail_;
    }
    // Exchanges index and buckets with `other` (capacity and statistics stay).
    void swapState(LfuCache& other) noexcept {
        Bucket* myFirst = head_.next == &tail_ ? nullptr : head_.next;
        Bucket* myLast = tail_.prev;
        Bucket* theirFirst = other.head_.next == &other.tail_ ? nullptr : other.head_.next;
        Bucket* theirLast = other.tail_.prev;
        index_.swap(other.index_);
        setChain(theirFirst, theirLast);
        other.setChain(myFirst, myLast);
    }

    // ---- operations -------------------------------------------------------------------

    // Moves the entry from frequency f to f+1. May throw std::bad_alloc, but only before
    // anything has been changed.
    void promote(Slot& slot) {
        Bucket* current = slot.bucket;
        if (current->freq == std::numeric_limits<std::uint64_t>::max()) {  // saturated
            current->items.moveToFront(slot.node);
            return;
        }
        const std::uint64_t target = current->freq + 1;
        Bucket* next = current->next;
        const bool nextIsTarget = next != &tail_ && next->freq == target;
        if (!nextIsTarget && current->items.size() == 1) {
            current->freq = target;  // alone in its bucket: relabel it, no allocation, no move
            return;
        }
        std::unique_ptr<Bucket> fresh;
        if (!nextIsTarget) {
            fresh.reset(new Bucket);
            fresh->freq = target;
        }
        Bucket* destination = nextIsTarget ? next : fresh.get();
        destination->items.adoptToFront(current->items, slot.node);
        if (fresh) linkAfter(current, fresh.release());
        slot.bucket = destination;
        if (current->items.empty()) unlinkAndDelete(current);
    }

    // Room left: allocate a node, put it at the front of the frequency-1 bucket and index it.
    PutResult insertNew(const std::string& key, const std::string& value) {
        Bucket* first = head_.next;
        std::unique_ptr<Bucket> fresh;
        Bucket* bucket = first;
        if (first == &tail_ || first->freq != 1) {
            fresh.reset(new Bucket);
            fresh->freq = 1;
            bucket = fresh.get();
        }
        Node* node = bucket->items.pushFront(key, value);  // may throw: `fresh` cleans up
        try {
            index_.emplace(std::string_view(node->key()), Slot{node, bucket});
        } catch (...) {
            bucket->items.erase(node);
            throw;
        }
        if (fresh) linkAfter(&head_, fresh.release());
        return {true, std::nullopt};
    }

    // Cache full: reuse the victim's node and index entry for the new key instead of freeing
    // and allocating. Nothing after the preparation step can throw, so the operation is
    // all-or-nothing.
    PutResult replaceVictim(const std::string& key, const std::string& value) {
        Bucket* victimBucket = head_.next;  // lowest frequency; buckets are never empty
        Node* victim = victimBucket->items.back();
        std::string newKey(key);  // preparation: may throw, nothing has changed yet
        std::string newValue(value);
        std::unique_ptr<Bucket> fresh;
        if (victimBucket->freq != 1) {  // every entry was read before: frequency 1 needs a bucket
            fresh.reset(new Bucket);
            fresh->freq = 1;
        }
        Bucket* target = fresh ? fresh.get() : victimBucket;

        auto handle = index_.extract(std::string_view(victim->key()));
        assert(!handle.empty());
        target->items.adoptToFront(victimBucket->items, victim);
        std::string evicted = target->items.replace(victim, std::move(newKey), std::move(newValue));
        handle.key() = std::string_view(victim->key());
        handle.mapped() = Slot{victim, target};
        [[maybe_unused]] const auto reinserted = index_.insert(std::move(handle));
        assert(reinserted.inserted);
        if (fresh) {
            linkAfter(&head_, fresh.release());
            if (victimBucket->items.empty()) unlinkAndDelete(victimBucket);
        }
        ++stats_.evictions;

        PutResult result;
        result.inserted = true;
        result.evictedKey = std::move(evicted);
        return result;
    }

    Index index_;
    CacheStats stats_;
    std::size_t capacity_;
    Bucket head_;  // sentinels of the bucket list
    Bucket tail_;
};
} // namespace cham::core
