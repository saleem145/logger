#include "logger.h"

#include <cassert>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include <cstdlib>

using namespace std::chrono_literals;

// Create an isolated temporary directory for each test.
class TestDirectory {
public:
    TestDirectory() {
        char pattern[] = "/tmp/logger_tests_XXXXXX";

        const char* directory = mkdtemp(pattern);

        if (directory == nullptr) {
            throw std::runtime_error(
                "Unable to create test directory"
            );
        }

        m_path = directory;
    }

    ~TestDirectory() {
        std::error_code ec;
        std::filesystem::remove_all(m_path, ec);
    }

    std::string filename() const {
        return (m_path / "test.log").string();
    }

private:
    std::filesystem::path m_path;
};

// Helper function to read a log file.
std::vector<std::string> readLog(
    const std::string& filename
) {
    std::ifstream file(filename);

    if (!file.is_open()) {
        throw std::runtime_error(
            "Unable to read test log"
        );
    }

    std::vector<std::string> lines;
    std::string line;

    while (std::getline(file, line)) {
        lines.push_back(line);
    }

    return lines;
}

// Test that a new logger has no last error.
void testInitialError() {
    TestDirectory directory;
    Logger logger(directory.filename());

    assert(!logger.getLastError().has_value());
}

// Test that a new logger has no recent messages.
void testInitialCount() {
    TestDirectory directory;
    Logger logger(directory.filename());

    assert(logger.getMessagesLastSecond() == 0);
}

// Test ownership of the last error message.
void testLastErrorOwnership() {
    TestDirectory directory;
    Logger logger(directory.filename());

    char buffer[100];

    snprintf(buffer, sizeof(buffer), "Original error");

    logger.log(LogLevel::ERROR, "Test", buffer);

    // Overwrite the original buffer.
    snprintf(buffer, sizeof(buffer), "New message");

    logger.log(LogLevel::INFO, "Test", buffer);

    const auto error = logger.getLastError();

    assert(error.has_value());
    assert(*error == "Original error");
}

// Test that the most recent error is retained.
void testLastErrorUpdate() {
    TestDirectory directory;
    Logger logger(directory.filename());

    logger.log(LogLevel::ERROR, "Test", "First error");
    logger.log(LogLevel::ERROR, "Test", "Second error");

    const auto error = logger.getLastError();

    assert(error.has_value());
    assert(*error == "Second error");
}

// Test the rolling message count.
void testMessageCount() {
    TestDirectory directory;
    Logger logger(directory.filename());

    for (int i = 0; i < 10; ++i) {
        logger.log(LogLevel::INFO, "Test", "Message");
    }

    // Suppressed messages are included in the count.
    assert(logger.getMessagesLastSecond() == 10);
}

// Test expiration during inactivity.
void testMessageCountExpiration() {
    TestDirectory directory;
    Logger logger(directory.filename());

    for (int i = 0; i < 10; ++i) {
        logger.log(LogLevel::INFO, "Test", "Message");
    }

    std::this_thread::sleep_for(1100ms);

    assert(logger.getMessagesLastSecond() == 0);
}

// Test that all expired messages are removed on insertion.
void testExpiredMessageRemoval() {
    TestDirectory directory;
    Logger logger(directory.filename());

    for (int i = 0; i < 10; ++i) {
        logger.log(LogLevel::INFO, "Test", "Message");
    }

    std::this_thread::sleep_for(1100ms);

    logger.log(LogLevel::INFO, "Test", "New message");

    assert(logger.getMessagesLastSecond() == 1);
}

// Test the log format.
void testLogFormat() {
    TestDirectory directory;

    {
        Logger logger(directory.filename());

        logger.log(LogLevel::INFO, "Session", "Connected");
    }

    const auto lines = readLog(directory.filename());

    assert(lines.size() == 1);

    assert(
        lines[0].find("[INFO] Session: Connected")
        != std::string::npos
    );
}

// Test duplicate suppression.
void testDuplicateSuppression() {
    TestDirectory directory;

    {
        Logger logger(directory.filename(), 100, 60s);

        for (int i = 0; i < 100; ++i) {
            logger.log(
                LogLevel::INFO,
                "Session",
                "Heartbeat"
            );
        }
    }

    const auto lines = readLog(directory.filename());

    assert(lines.size() == 1);
}

// Test that different messages are not suppressed.
void testDifferentMessages() {
    TestDirectory directory;

    {
        Logger logger(directory.filename());

        logger.log(LogLevel::INFO, "Test", "Message A");
        logger.log(LogLevel::INFO, "Test", "Message B");
    }

    const auto lines = readLog(directory.filename());

    assert(lines.size() == 2);
}

// Test that different components are independent.
void testDifferentComponents() {
    TestDirectory directory;

    {
        Logger logger(directory.filename());

        logger.log(LogLevel::INFO, "SessionA", "Heartbeat");
        logger.log(LogLevel::INFO, "SessionB", "Heartbeat");
    }

    const auto lines = readLog(directory.filename());

    assert(lines.size() == 2);
}

// Test that different severity levels are independent.
void testDifferentLevels() {
    TestDirectory directory;

    {
        Logger logger(directory.filename());

        logger.log(LogLevel::DEBUG, "Test", "Message");
        logger.log(LogLevel::INFO, "Test", "Message");
        logger.log(LogLevel::WARN, "Test", "Message");
    }

    const auto lines = readLog(directory.filename());

    assert(lines.size() == 3);
}

// Test that ERROR messages are never suppressed.
void testErrorExemption() {
    TestDirectory directory;

    {
        Logger logger(directory.filename());

        for (int i = 0; i < 10; ++i) {
            logger.log(
                LogLevel::ERROR,
                "OrderRouter",
                "Connection failed"
            );
        }
    }

    const auto lines = readLog(directory.filename());

    assert(lines.size() == 10);
}

// Test duplicate window expiration.
void testDuplicateExpiration() {
    TestDirectory directory;

    {
        Logger logger(directory.filename(), 100, 100ms);

        logger.log(LogLevel::INFO, "Test", "Message");

        std::this_thread::sleep_for(150ms);

        logger.log(LogLevel::INFO, "Test", "Message");
    }

    const auto lines = readLog(directory.filename());

    assert(lines.size() == 2);
}

// Test LRU eviction through the logger.
void testCacheEviction() {
    TestDirectory directory;

    {
        Logger logger(directory.filename(), 2, 60s);

        logger.log(LogLevel::INFO, "Test", "A");
        logger.log(LogLevel::INFO, "Test", "B");

        // Move A to the front.
        logger.log(LogLevel::INFO, "Test", "A");

        // Evict B.
        logger.log(LogLevel::INFO, "Test", "C");

        // B should be logged again.
        logger.log(LogLevel::INFO, "Test", "B");
    }

    const auto lines = readLog(directory.filename());

    assert(lines.size() == 4);
}

// Test that the file is opened in append mode.
void testAppendMode() {
    TestDirectory directory;

    {
        Logger logger(directory.filename());
        logger.log(LogLevel::INFO, "Test", "First message");
    }

    {
        Logger logger(directory.filename());
        logger.log(LogLevel::INFO, "Test", "Second message");
    }

    const auto lines = readLog(directory.filename());

    assert(lines.size() == 2);
}

// Test invalid file path.
void testInvalidFile() {
    TestDirectory directory;

    bool caught = false;

    try {
        Logger logger(directory.filename() + "/missing.log");
    } catch (const std::runtime_error&) {
        caught = true;
    }

    assert(caught);
}

// Test invalid log level.
void testInvalidLevel() {
    TestDirectory directory;
    Logger logger(directory.filename());

    bool caught = false;

    try {
        logger.log(
            static_cast<LogLevel>(100),
            "Test",
            "Message"
        );
    } catch (const std::invalid_argument&) {
        caught = true;
    }

    assert(caught);
    assert(logger.getMessagesLastSecond() == 0);
}

// Test null message handling.
void testNullMessage() {
    TestDirectory directory;
    Logger logger(directory.filename());

    bool caught = false;

    try {
        logger.log(LogLevel::INFO, "Test", nullptr);
    } catch (const std::invalid_argument&) {
        caught = true;
    }

    assert(caught);
    assert(logger.getMessagesLastSecond() == 0);
}

// Test immediate flushing of ERROR messages.
void testErrorFlush() {
    TestDirectory directory;
    Logger logger(directory.filename());

    logger.log(LogLevel::ERROR, "Test", "Error message");

    // Read the file while the logger is still alive.
    const auto lines = readLog(directory.filename());

    assert(lines.size() == 1);
}

// Test write failure using the Linux /dev/full device.
void testWriteFailure() {
    bool caught = false;

    try {
        Logger logger("/dev/full");

        logger.log(LogLevel::ERROR, "Test", "Error message");
    } catch (const std::runtime_error&) {
        caught = true;
    }

    assert(caught);
}

// Test concurrent logging and record integrity.
void testConcurrentLogging() {
    TestDirectory directory;

    constexpr int numThreads = 8;
    constexpr int numMessages = 100;

    {
        Logger logger(directory.filename());

        std::vector<std::thread> threads;

        for (int i = 0; i < numThreads; ++i) {
            threads.emplace_back([&, i]() {
                for (int j = 0; j < numMessages; ++j) {
                    const std::string message =
                        std::to_string(i) + ":" +
                        std::to_string(j);

                    logger.log(
                        LogLevel::INFO,
                        "ConcurrentTest",
                        message.c_str()
                    );
                }
            });
        }

        for (auto& thread : threads) {
            thread.join();
        }
    }

    const auto lines = readLog(directory.filename());

    assert(lines.size() == numThreads * numMessages);

    for (const auto& line : lines) {
        assert(
            line.find("[INFO] ConcurrentTest: ")
            != std::string::npos
        );
    }
}

int main() {
    testInitialError();
    testInitialCount();
    testLastErrorOwnership();
    testLastErrorUpdate();
    testMessageCount();
    testMessageCountExpiration();
    testExpiredMessageRemoval();
    testLogFormat();
    testDuplicateSuppression();
    testDifferentMessages();
    testDifferentComponents();
    testDifferentLevels();
    testErrorExemption();
    testDuplicateExpiration();
    testCacheEviction();
    testAppendMode();
    testInvalidFile();
    testInvalidLevel();
    testNullMessage();
    testErrorFlush();
    testWriteFailure();
    testConcurrentLogging();

    std::cout << "All Logger tests passed.\n";

    return 0;
}