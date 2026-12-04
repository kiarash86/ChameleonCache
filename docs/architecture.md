# Architecture

The project is organized into four layers:

- **core**: custom doubly linked list, FIFO/LRU caches, shared interfaces and statistics.
- **adaptive**: request window, shadow-cache evaluation and adaptive policy controller.
- **workload**: deterministic request generators, workload file I/O and replay.
- **cli/report**: command parsing, REPL and comparison output.

Dependencies point downward. The core layer must not depend on higher-level modules.
