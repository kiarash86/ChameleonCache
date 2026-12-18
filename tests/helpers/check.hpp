#pragma once
#include <cstdlib>
#include <iostream>

// Unlike assert(), CHECK is never compiled out by NDEBUG (e.g. Release builds).
#define CHECK(cond)                                                                  \
    do {                                                                             \
        if (!(cond)) {                                                               \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK failed: " #cond "\n"; \
            std::exit(1);                                                            \
        }                                                                            \
    } while (0)

#define CHECK_THROWS(expr, ExType)                                                   \
    do {                                                                             \
        bool thrown_ = false;                                                        \
        try { expr; } catch (const ExType&) { thrown_ = true; }                      \
        CHECK(thrown_);                                                              \
    } while (0)

// Compares two values and prints both when they differ (CHECK only prints the expression).
// Use it for exact output checks: the failure message shows what the program really printed.
#define CHECK_EQ(actual, expected)                                                   \
    do {                                                                             \
        const auto& actual_ = (actual);                                              \
        const auto& expected_ = (expected);                                          \
        if (!(actual_ == expected_)) {                                               \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK_EQ failed: " #actual \
                      << " == " #expected "\n  actual:   [" << actual_               \
                      << "]\n  expected: [" << expected_ << "]\n";                   \
            std::exit(1);                                                            \
        }                                                                            \
    } while (0)
