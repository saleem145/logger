# C++ Logger

A thread-safe C++17 logger with duplicate suppression using a Least Recently Used (LRU) cache. Uses only the C++ standard library and Linux/POSIX facilities.

## Build and Run

Requirements: Linux, GCC with C++17 support, GNU Make, and GCOV for coverage.

```bash
make
make run
make test
make coverage
make clean
```

Exact application build command:

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -pthread -I. main.cpp logger.cpp lru_cache.cpp -o logger
```

Exact test build and run commands:

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -pthread -I. unit/test_lru_cache.cpp lru_cache.cpp -o test_lru_cache
g++ -std=c++17 -Wall -Wextra -Wpedantic -pthread -I. unit/test_logger.cpp logger.cpp lru_cache.cpp -o test_logger
./test_lru_cache
./test_logger
```

The application writes to `app.log` in append mode.

## Design Decisions

### Correctness and Reliability

- **Ownership:** Store the last error in `std::optional<std::string>` to prevent dangling pointers and unintended changes when callers reuse buffers.
- **Message counting:** Remove all expired timestamps on insertion and query. Use `steady_clock` for elapsed time and wall-clock time for log timestamps.
- **Thread safety:** Protect shared state and file operations with mutexes and RAII locking. Use `localtime_r()` for calendar conversion.
- **File handling:** Check opening, writing and severity-based flushing failures. Flush WARN and ERROR immediately; buffer lower severities to reduce I/O overhead.
- **Type safety:** Replace severity macros and map with a scoped enum and validated conversion. Replace `sprintf()` with `snprintf()`.

### Duplicate Suppression

A separate thread-safe `LRUCache` uses an `unordered_map` for lookup and a doubly linked `list` for access order. The map stores list iterators. Existing entries have their timestamps checked and updated and are moved to the front using `splice()`. New entries are inserted at the front; exceeding capacity evicts the least recently used entry from both containers.

Lookup, insertion and eviction take average O(1) container operations, and moving a list entry takes O(1). Hashing and copying depend on key length. The entry count is bounded, but memory consumption also depends on message lengths. Capacity and duplicate window are configurable (defaults: 1,000 entries and five seconds). The key includes severity, component and message. ERROR messages bypass suppression to preserve important order execution information.

## Assumptions

- Multiple threads may share one logger instance within a process; callers provide valid buffers throughout each call.
- Duplicates are exact matches of severity, component and message, seen within the configured window and still cached.
- The rolling count includes valid incoming requests, even suppressed ones; the last error is the latest valid ERROR request.
- Logging failures are reported through exceptions rather than silently ignored. Buffered failures may be detected late; flushing does not guarantee disk persistence.

## Alternatives Considered

**Global rate limiting:** Simple, but noisy components could suppress unrelated messages. Per-message suppression provides isolation.

**Unbounded duplicate tracking:** Simpler retention, but potentially excessive memory use. LRU limits the entry count.

**Fixed-size time buckets:** Constant-memory approximate rolling counts. Retained the deque for exact counts and simplicity.

**Asynchronous logging:** Could reduce caller latency, but introduces queue capacity, backpressure and shutdown complexity. Retained synchronous logging for the exercise.

## Testing

Two independent assertion-based test suites cover cache insertion, duplicates, expiration, eviction, concurrent access, last-error ownership, rolling counts, component and severity isolation, ERROR exemption, append mode, formatting, invalid inputs, file failures (`/dev/full`) and basic concurrent record integrity.

All 34 unit tests passed in the reported run. GCOV line coverage:

| Source | Covered lines | Coverage |
|---|---:|---:|
| logger.cpp | 66/69 | 95.65% |
| lru_cache.cpp | 38/42 | 90.48% |
| **Combined** | **104/111** | **93.69%** |

Coverage excludes standard library code, tests and the demonstration program.

## Limitations and Future Work

- Add optional event identifiers to suppress repetitive messages with changing values, such as quote updates.
- Track last permitted logging time to avoid indefinite suppression of continuously recurring messages; add suppression counters and summaries.
- Add configurable minimum severity, explicit flush and full UTC timestamps.
- Benchmark mutex contention and synchronous I/O before considering bounded asynchronous logging; consider fixed-size counting buckets and log rotation.
- Inject a clock for deterministic tests, add fault injection for exceptional paths, and run memory and thread sanitizers.

The implementation prioritizes correctness, simplicity, bounded cache entry count and testability over complex performance optimizations.
