// rolling window (circular array)
#include "cham/adaptive/ringbuffer.hpp"

#include <stdexcept>
#include <utility>

using namespace std;

namespace cham::adaptive
{

//////////////////////////////////////////////////////////
RingBuffer::RingBuffer(size_t capacity)
    : buffer_(capacity)
{
    if(capacity==0)
        throw invalid_argument("RingBuffer capacity must be positive");
}

//////////////////////////////////////////////////////////
void RingBuffer::push(string key) noexcept
{
    size_t n=buffer_.size();

    if(count_<n)                            // there is a free place
    {
        buffer_[(front_+count_)%n]=move(key);
        count_++;
    }
    else                                    // full : the oldest key is replaced
    {
        buffer_[front_]=move(key);
        front_=(front_+1)%n;
    }
}

//////////////////////////////////////////////////////////
vector<string> RingBuffer::toVector() const
{
    vector<string> result;
    size_t i;

    for(i=0;i<count_;i++)
        result.push_back(buffer_[(front_+i)%buffer_.size()]);

    return result;
}

////////////////////////////////////////////////////////
void RingBuffer::clear()
{
    front_=0;
    count_=0;
}

//////////////////////////////////////////////////////////
bool RingBuffer::isEmpty() const
{
    return count_==0;
}

//////////////////////////////////////////////////////////
bool RingBuffer::isFull() const
{
    return count_==buffer_.size();
}

//////////////////////////////////////////////////////////
size_t RingBuffer::size() const
{
    return count_;
}

//////////////////////////////////////////////////////////
size_t RingBuffer::capacity() const
{
    return buffer_.size();
}

}
