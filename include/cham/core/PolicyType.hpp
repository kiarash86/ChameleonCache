#pragma once
namespace cham::core {
// LFU is appended last so the numeric values of the original policies do not change.
enum class PolicyType { FIFO, LRU, ADAPTIVE, LFU };
} // namespace cham::core
