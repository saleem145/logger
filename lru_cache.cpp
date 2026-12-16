#include "lru_cache.h"

#include <stdexcept>

LRUCache::LRUCache(
    std::size_t capacity,
    std::chrono::milliseconds duplicateWindow
)
    : m_capacity(capacity),
      m_duplicateWindow(duplicateWindow) {

    if (capacity == 0) {
        throw std::invalid_argument(
            "Cache capacity must be positive"
        );
    }

    if (duplicateWindow <= std::chrono::milliseconds::zero()) {
        throw std::invalid_argument(
            "Duplicate window must be positive"
        );
    }

    m_index.reserve(capacity);
}

bool LRUCache::isDuplicate(const std::string& message) {
    std::lock_guard<std::mutex> lock(m_mutex);

    const auto now = Clock::now();

    auto it = m_index.find(message);

    // Message already exists.
    if (it != m_index.end()) {
        auto entry = it->second;

        const bool duplicate =
            now - entry->timestamp < m_duplicateWindow;

        // Update the timestamp.
        entry->timestamp = now;

        // Move the existing entry to the front.
        m_entries.splice(
            m_entries.begin(),
            m_entries,
            entry
        );

        return duplicate;
    }

    // Insert the new message at the front.
    m_entries.push_front({message, now});

    try {
        m_index.emplace(message, m_entries.begin());
    } catch (...) {
        // Maintain consistency if insertion fails.
        m_entries.pop_front();
        throw;
    }

    // Evict the least recently used entry.
    if (m_entries.size() > m_capacity) {
        m_index.erase(m_entries.back().message);
        m_entries.pop_back();
    }

    return false;
}

std::size_t LRUCache::size() const {
    std::lock_guard<std::mutex> lock(m_mutex);

    return m_entries.size();
}

void LRUCache::clear() {
    std::lock_guard<std::mutex> lock(m_mutex);

    m_index.clear();
    m_entries.clear();
}