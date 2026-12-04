# ChameleonCache

A C++17 cache engine implementing FIFO, LRU, and an adaptive replacement policy.

## Project status

Initial repository scaffold. Core implementation and tests will be added incrementally.

## Build

```bash
cmake -S . -B build -DCHAM_SANITIZE=ON
cmake --build build
ctest --test-dir build --output-on-failure
```
