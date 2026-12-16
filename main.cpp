#include "logger.h"

#include <chrono>
#include <cstdio>
#include <iostream>
#include <thread>

int main() {
    Logger logger(
        "app.log",
        1000,
        std::chrono::seconds(5)
    );

    char buf[256];

    // 1. Market data messages with different prices.
    // All five messages should be logged.
    for (int i = 0; i < 5; ++i) {
        snprintf(buf, sizeof(buf),
                 "AAPL 261218C00200000 bid=%.2f ask=%.2f",
                 5.10 + i * 0.01,
                 5.20 + i * 0.01);

        logger.log(LogLevel::DEBUG, "MarketData", buf);
    }

    // 2. Order rejection messages.
    snprintf(buf, sizeof(buf),
             "Order %d rejected for client %s: %s",
             10001, "ACME", "price out of range");

    logger.log(LogLevel::ERROR, "OrderRouter", buf);

    snprintf(buf, sizeof(buf),
             "Order %d rejected for client %s: %s",
             10002, "GLOBEX", "price out of range");

    logger.log(LogLevel::ERROR, "OrderRouter", buf);

    // 3. Duplicate messages.
    // Only the first of these 100 messages should be logged.
    for (int i = 0; i < 100; ++i) {
        logger.log(LogLevel::INFO,
                   "Session",
                   "Heartbeat from exchange CBOE");
    }

    // 4. Same message from a different component.
    // This should not be suppressed.
    logger.log(LogLevel::INFO,
               "ExchangeConnection",
               "Heartbeat from exchange CBOE");

    // 5. Duplicate ERROR messages.
    // All five messages should be logged.
    for (int i = 0; i < 5; ++i) {
        logger.log(LogLevel::ERROR,
                   "OrderRouter",
                   "Exchange connection failed");
    }

    // Display statistics.
    std::cout << "Messages in last second: "
              << logger.getMessagesLastSecond() << '\n';

    const auto lastError = logger.getLastError();

    if (lastError.has_value()) {
        std::cout << "Last error: "
                  << *lastError << '\n';
    }

    // 6. Wait for the duplicate window to expire.
    std::cout << "Waiting for duplicate window to expire...\n";

    std::this_thread::sleep_for(std::chrono::seconds(6));

    // The rolling message count should now be zero.
    std::cout << "Messages in last second: "
              << logger.getMessagesLastSecond() << '\n';

    // This message should now be logged again.
    logger.log(LogLevel::INFO,
               "Session",
               "Heartbeat from exchange CBOE");

    std::cout << "Messages in last second: "
              << logger.getMessagesLastSecond() << '\n';

    return 0;
}