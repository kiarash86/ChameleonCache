#pragma once

// Rolling window: keeps the last N keys; the oldest key goes out when it is full.

#include <cstddef>
#include <string>
#include <vector>

namespace cham::adaptive {

// Circular array: front_ is the index of the oldest key, count_ is the number of
// stored keys.
class RingBuffer {
  private:
    std::vector<std::string> buffer_;
    std::size_t front_ = 0;
    std::size_t count_ = 0;

  public:
    // throws std::invalid_argument if capacity is 0
    explicit RingBuffer(std::size_t capacity);

    // The key is taken by value: the copy (which may throw) is made by the caller;
    // inside push() nothing can throw.
    void push(std::string key) noexcept;
    std::vector<std::string> toVector() const; // oldest first
    void clear();

    bool isEmpty() const;
    bool isFull() const;
    std::size_t size() const;
    std::size_t capacity() const;
};

} // namespace cham::adaptive
