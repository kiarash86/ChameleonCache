// Rolling window (circular array).
#include "cham/adaptive/ringbuffer.hpp"

#include <stdexcept>
#include <utility>

namespace cham::adaptive {

RingBuffer::RingBuffer(std::size_t capacity) : buffer_(capacity) {
    if (capacity == 0)
        throw std::invalid_argument("RingBuffer capacity must be positive");
}

void RingBuffer::push(std::string key) noexcept {
    std::size_t n = buffer_.size();

    if (count_ < n) {
        // There is a free place.
        buffer_[(front_ + count_) % n] = std::move(key);
        count_++;
    } else {
        // Full: the oldest key is replaced.
        buffer_[front_] = std::move(key);
        front_ = (front_ + 1) % n;
    }
}

std::vector<std::string> RingBuffer::toVector() const {
    std::vector<std::string> result;
    std::size_t i;

    for (i = 0; i < count_; i++)
        result.push_back(buffer_[(front_ + i) % buffer_.size()]);

    return result;
}

void RingBuffer::clear() {
    front_ = 0;
    count_ = 0;
}

bool RingBuffer::isEmpty() const {
    return count_ == 0;
}

bool RingBuffer::isFull() const {
    return count_ == buffer_.size();
}

std::size_t RingBuffer::size() const {
    return count_;
}

std::size_t RingBuffer::capacity() const {
    return buffer_.size();
}

} // namespace cham::adaptive
