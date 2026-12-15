// Rolling window : keeps the last N keys, the oldest key goes out when it is full
#ifndef CHAM_ADAPTIVE_RING_BUFFER_HPP
#define CHAM_ADAPTIVE_RING_BUFFER_HPP

#include <cstddef>
#include <string>
#include <vector>

namespace cham::adaptive
{

//////////////////////////////////////////////////////////
// circular array : front_ is the oldest key, count_ is how many keys we have
class RingBuffer
{
    private:
        std::vector<std::string> buffer_;
        std::size_t front_=0;
        std::size_t count_=0;

    public:
        // throws std::invalid_argument if capacity is 0
        explicit RingBuffer(std::size_t capacity);

        void push(const std::string &key);
        std::vector<std::string> toVector() const;     // oldest first
        void clear();

        bool isEmpty() const;
        bool isFull() const ;
        std::size_t size() const;
        std::size_t capacity() const;
};

}

#endif
