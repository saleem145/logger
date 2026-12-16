#pragma once

#include "lru_cache.h"

#include <sys/time.h>
#include <chrono>
#include <deque>
#include <fstream>
#include <mutex>
#include <optional>
#include <string>

enum class LogLevel {
    DEBUG = 0,
    INFO  = 1,
    WARN  = 2,
    ERROR = 3
};

class Logger {
public:
    explicit Logger(
        const std::string& filename,
        std::size_t cacheCapacity = 1000,
        std::chrono::milliseconds duplicateWindow =
            std::chrono::seconds(5)
    );

    void log(LogLevel level,
             std::string component,
             const char* message);

    int getMessagesLastSecond();

    std::optional<std::string> getLastError() const;

private:
    using Clock = std::chrono::steady_clock;

    static const char* getLevelName(LogLevel level);

    std::string getTimestamp(struct timeval tv);

    void removeExpiredMessages(Clock::time_point now);

    std::ofstream m_file;
    std::deque<Clock::time_point> m_recent;
    std::optional<std::string> m_lastError;

    LRUCache m_duplicateCache;

    mutable std::mutex m_mutex;
};