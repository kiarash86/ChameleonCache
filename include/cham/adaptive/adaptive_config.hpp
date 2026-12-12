// Settings of the adaptive policy (W, E and the first policy)
#ifndef CHAM_ADAPTIVE_ADAPTIVE_CONFIG_HPP
#define CHAM_ADAPTIVE_ADAPTIVE_CONFIG_HPP

#include "cham/core/PolicyType.hpp"

#include <cstddef>
#include <stdexcept>

namespace cham::adaptive
{

struct AdaptiveConfig
{
    std::size_t windowSize=100;
    std::size_t interval=25;
    cham::core::PolicyType initialPolicy=cham::core::PolicyType::FIFO;

    void validate() const
    {
        if(windowSize==0)
            throw std::invalid_argument("window size (W) must be positive");

        if(interval==0)
            throw std::invalid_argument("evaluation interval (E) must be positive");

        if(initialPolicy!=cham::core::PolicyType::FIFO &&
           initialPolicy!=cham::core::PolicyType::LRU)
            throw std::invalid_argument("initial policy must be FIFO or LRU");
    }
};

}

#endif
