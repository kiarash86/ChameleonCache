#include "cham/adaptive/ringbuffer.hpp"

#include <stdexcept>

namespace cham::adaptive 
{

RingBuffer::RingBuffer(std::size_t capacity)
    : buffer_(capacity) {
    if (capacity == 0) {
        throw std::invalid_argument(
            "RingBuffer capacity must be positive");
    }
}

void RingBuffer::push(const std::string& key) 
{
    if (count_ < buffer_.size()) 
    {
        const std::size_t index =
            (front_ + count_) % buffer_.size();

        buffer_[index] = key;
        ++count_;
    } else
     {
        buffer_[front_] = key;
        front_ = (front_ + 1) % buffer_.size();
    }
}

std::vector<std::string> RingBuffer::toVector() const
 {
    std::vector<std::string> result;
    result.reserve(count_);

    for (std::size_t i = 0; i < count_; ++i)
     {
        const std::size_t index =
            (front_ + i) % buffer_.size();

        result.push_back(buffer_[index]);
    }

    return result;
}

void RingBuffer::clear() 
{
    for (auto& key : buffer_)
     {
        key.clear();
    }

    front_ = 0;
    count_ = 0;
}

bool RingBuffer::isEmpty() const noexcept 
{
    return count_ == 0;
}

bool RingBuffer::isFull() const noexcept 
{
    return count_ == buffer_.size();
}

std::size_t RingBuffer::size() const noexcept
 {
    return count_;
}

std::size_t RingBuffer::capacity() const noexcept 
{
    return buffer_.size();
}

} 