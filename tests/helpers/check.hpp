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
