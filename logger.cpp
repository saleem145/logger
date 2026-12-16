#include "logger.h"

#include <cstdio>
#include <ctime>
#include <stdexcept>

Logger::Logger(
    const std::string& filename,
    std::size_t cacheCapacity,
    std::chrono::milliseconds duplicateWindow
)
    : m_file(filename, std::ios::app),
      m_duplicateCache(cacheCapacity, duplicateWindow) {

    if (!m_file.is_open()) {
        throw std::runtime_error(
            "Unable to open log file: " + filename
        );
    }
}

const char* Logger::getLevelName(LogLevel level) {
    switch (level) {
        case LogLevel::DEBUG:
            return "DEBUG";

        case LogLevel::INFO:
            return "INFO";

        case LogLevel::WARN:
            return "WARN";

        case LogLevel::ERROR:
            return "ERROR";
    }

    throw std::invalid_argument("Invalid log level");
}

void Logger::log(LogLevel level,
                 std::string component,
                 const char* message) {

    // Validate inputs before modifying logger state.
    const char* levelName = getLevelName(level);

    if (message == nullptr) {
        throw std::invalid_argument("Null log message");
    }

    // Protect shared logger state.
    std::lock_guard<std::mutex> lock(m_mutex);

    // Update the rolling count of incoming messages.
    const auto now = Clock::now();

    removeExpiredMessages(now);
    m_recent.push_back(now);

    // Store an independent copy of the last error.
    if (level == LogLevel::ERROR) {
        m_lastError = message;
    }

    // Suppress duplicate messages, except ERROR messages.
    if (level != LogLevel::ERROR) {

        // Include severity and component in the cache key.
        const std::string key =
            std::string(levelName) + ":" +
            std::to_string(component.size()) + ":" +
            component + message;

        if (m_duplicateCache.isDuplicate(key)) {
            return;
        }
    }

    // Use wall-clock time for the log timestamp.
    struct timeval tv;

    if (gettimeofday(&tv, nullptr) != 0) {
        throw std::runtime_error(
            "Unable to obtain timestamp"
        );
    }

    m_file << getTimestamp(tv)
           << " [" << levelName << "] "
           << component << ": " << message << '\n';

    // Immediately flush higher-severity messages.
    if (level >= LogLevel::WARN) {
        m_file.flush();
    }

    // Check for file write or flush failures.
    if (!m_file) {
        throw std::runtime_error(
            "Unable to write to log file"
        );
    }
}

void Logger::removeExpiredMessages(Clock::time_point now) {
    while (!m_recent.empty() &&
           now - m_recent.front() >= std::chrono::seconds(1)) {
        m_recent.pop_front();
    }
}

int Logger::getMessagesLastSecond() {
    std::lock_guard<std::mutex> lock(m_mutex);

    removeExpiredMessages(Clock::now());

    return m_recent.size();
}

std::optional<std::string> Logger::getLastError() const {
    std::lock_guard<std::mutex> lock(m_mutex);

    return m_lastError;
}

std::string Logger::getTimestamp(struct timeval tv) {
    time_t seconds = tv.tv_sec;

    struct tm timeInfo;

    // Thread-safe conversion to local time.
    if (localtime_r(&seconds, &timeInfo) == nullptr) {
        throw std::runtime_error(
            "Unable to convert timestamp"
        );
    }

    char timeOfDay[16];

    if (strftime(timeOfDay, sizeof(timeOfDay),
                 "%H:%M:%S", &timeInfo) == 0) {
        throw std::runtime_error(
            "Unable to format timestamp"
        );
    }

    char result[32];

    snprintf(result, sizeof(result), "%s.%06ld",
             timeOfDay, static_cast<long>(tv.tv_usec));

    return result;
}