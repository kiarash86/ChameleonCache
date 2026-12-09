# Architecture

The project is organized into four layers:

- **core**: custom doubly linked list, FIFO/LRU/LFU caches, shared interfaces and statistics.
- **adaptive**: request window, shadow-cache evaluation and adaptive policy controller.
- **workload**: deterministic request generators, workload file I/O and replay.
- **cli/report**: command parsing, REPL and comparison output.

Dependencies point downward. The core layer must not depend on higher-level modules.

## Core

```
ICache  (get / put / remove / clear / snapshot / stats ...)
 |-- ListBackedCache  (shared FIFO/LRU logic; subclass decides what a hit does)
 |     |-- FifoCache
 |     `-- LruCache
 `-- LfuCache         (frequency buckets, LRU tie-breaking)

CacheFactory   create(policy, capacity), convert(source, policy), checkedCapacity(n)
```

FIFO and LRU keep entries in a `DoublyLinkedList` (front = newest / most recently used, back =
next victim) plus a hash index `key -> node`. The index stores each key once, as a
`std::string_view` into the node that owns it (see decisions.md, ADR 18). LFU keeps a list of
frequency buckets, each holding a list of its entries.

Invariants (checked by `checkInvariants()` in tests): the list is structurally sound, list and
index hold the same entries, every index key points at its own node's key, and `size() <=
capacity()`.

All operations are all-or-nothing (ADR 16): copies and allocations that may throw happen first,
then the state is changed with operations that cannot throw. When a full cache needs room, the
victim's node and index entry are reused for the new key, so evicting allocates nothing.

Not thread-safe by design (out of scope for the project).

See docs/core-audit.md for the audit that led to this design and docs/report/core.md for the
complexity analysis and measurements.
