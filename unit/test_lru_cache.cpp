#include "lru_cache.h"

#include <atomic>
#include <cassert>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <vector>

using namespace std::chrono_literals;

// Test that a new cache is empty.
void testEmptyCache() {
    LRUCache cache(3);

    assert(cache.size() == 0);
}

// Test insertion of a new message.
void testInsertion() {
    LRUCache cache(3);

    assert(!cache.isDuplicate("A"));
    assert(cache.size() == 1);

    assert(!cache.isDuplicate("B"));
    assert(cache.size() == 2);
}

// Test duplicate detection.
void testDuplicate() {
    LRUCache cache(3);

    assert(!cache.isDuplicate("A"));
    assert(cache.isDuplicate("A"));
    assert(cache.isDuplicate("A"));

    assert(cache.size() == 1);
}

// Test eviction when capacity is exceeded.
void testCapacity() {
    LRUCache cache(2);

    assert(!cache.isDuplicate("A"));
    assert(!cache.isDuplicate("B"));
    assert(!cache.isDuplicate("C"));

    assert(cache.size() == 2);

    // A should have been evicted.
    assert(!cache.isDuplicate("A"));
}

// Test that accessing an entry updates its LRU position.
void testLRUOrdering() {
    LRUCache cache(3);

    assert(!cache.isDuplicate("A"));
    assert(!cache.isDuplicate("B"));
    assert(!cache.isDuplicate("C"));

    // Move A to the front.
    assert(cache.isDuplicate("A"));

    // B is now the least recently used entry.
    assert(!cache.isDuplicate("D"));

    // A and C should still exist.
    assert(cache.isDuplicate("A"));
    assert(cache.isDuplicate("C"));

    // B should have been evicted.
    assert(!cache.isDuplicate("B"));

    assert(cache.size() == 3);
}

// Test a cache with capacity of one.
void testSingleEntryCache() {
    LRUCache cache(1);

    assert(!cache.isDuplicate("A"));
    assert(cache.isDuplicate("A"));

    assert(!cache.isDuplicate("B"));
    assert(!cache.isDuplicate("A"));

    assert(cache.size() == 1);
}

// Test expiration of the duplicate window.
void testExpiration() {
    LRUCache cache(3, 100ms);

    assert(!cache.isDuplicate("A"));
    assert(cache.isDuplicate("A"));

    std::this_thread::sleep_for(150ms);

    assert(!cache.isDuplicate("A"));
    assert(cache.isDuplicate("A"));

    assert(cache.size() == 1);
}

// Test clearing the cache.
void testClear() {
    LRUCache cache(3);

    cache.isDuplicate("A");
    cache.isDuplicate("B");

    cache.clear();

    assert(cache.size() == 0);
    assert(!cache.isDuplicate("A"));
}

// Test invalid cache capacity.
void testInvalidCapacity() {
    bool caught = false;

    try {
        LRUCache cache(0);
    } catch (const std::invalid_argument&) {
        caught = true;
    }

    assert(caught);
}

// Test invalid duplicate window.
void testInvalidWindow() {
    bool caught = false;

    try {
        LRUCache cache(3, 0ms);
    } catch (const std::invalid_argument&) {
        caught = true;
    }

    assert(caught);
}

// Test concurrent access to the same message.
void testConcurrentDuplicates() {
    LRUCache cache(100, 60s);

    constexpr int numThreads = 8;
    constexpr int numMessages = 1000;

    std::atomic<int> uniqueCount{0};
    std::atomic<int> duplicateCount{0};

    std::vector<std::thread> threads;

    for (int i = 0; i < numThreads; ++i) {
        threads.emplace_back([&]() {
            for (int j = 0; j < numMessages; ++j) {
                if (cache.isDuplicate("Shared message")) {
                    ++duplicateCount;
                } else {
                    ++uniqueCount;
                }
            }
        });
    }

    for (auto& thread : threads) {
        thread.join();
    }

    assert(uniqueCount == 1);
    assert(duplicateCount == numThreads * numMessages - 1);
    assert(cache.size() == 1);
}

// Test concurrent insertion and eviction.
void testConcurrentEviction() {
    constexpr std::size_t capacity = 100;

    LRUCache cache(capacity);

    std::vector<std::thread> threads;

    for (int i = 0; i < 8; ++i) {
        threads.emplace_back([&, i]() {
            for (int j = 0; j < 1000; ++j) {
                cache.isDuplicate(
                    std::to_string(i) + ":" +
                    std::to_string(j)
                );
            }
        });
    }

    for (auto& thread : threads) {
        thread.join();
    }

    assert(cache.size() == capacity);
}

int main() {
    testEmptyCache();
    testInsertion();
    testDuplicate();
    testCapacity();
    testLRUOrdering();
    testSingleEntryCache();
    testExpiration();
    testClear();
    testInvalidCapacity();
    testInvalidWindow();
    testConcurrentDuplicates();
    testConcurrentEviction();

    std::cout << "All LRUCache tests passed.\n";

    return 0;
}