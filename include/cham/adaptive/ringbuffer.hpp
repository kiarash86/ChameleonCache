#ifndef CHAM_ADAPTIVE_RING_BUFFER_HPP
#define CHAM_ADAPTIVE_RING_BUFFER_HPP

#include <cstddef>
#include <string>
#include <vector>

namespace cham::adaptive 
{

class RingBuffer 
{
        std::vector<std::string> buffer_;
        std::size_t front_ = 0;
        std::size_t count_ = 0;
public:
    explicit RingBuffer(std::size_t capacity);

    void push(const std::string& key);

    [[nodiscard]] std::vector<std::string> toVector() const;

    void clear();

    [[nodiscard]] bool isEmpty() const noexcept;
    [[nodiscard]] bool isFull() const noexcept;
    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] std::size_t capacity() const noexcept;

};

} 

#endif 