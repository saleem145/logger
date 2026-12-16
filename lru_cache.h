#pragma once

#include <chrono>
#include <cstddef>
#include <list>
#include <mutex>
#include <string>
#include <unordered_map>

class LRUCache {
public:
    explicit LRUCache(
        std::size_t capacity,
        std::chrono::milliseconds duplicateWindow =
            std::chrono::seconds(5)
    );

    bool isDuplicate(const std::string& message);

    std::size_t size() const;

    void clear();

private:
    using Clock = std::chrono::steady_clock;

    struct Entry {
        std::string message;
        Clock::time_point timestamp;
    };

    using ListIterator = std::list<Entry>::iterator;

    const std::size_t m_capacity;
    const std::chrono::milliseconds m_duplicateWindow;

    std::list<Entry> m_entries;
    std::unordered_map<std::string, ListIterator> m_index;

    mutable std::mutex m_mutex;
};