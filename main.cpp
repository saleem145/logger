#include "logger.h"

#include <cstdio>
#include <iostream>

int main() {
    Logger logger("app.log");

    char buf[256];

    for (int i = 0; i < 5; ++i) {
        snprintf(buf, sizeof(buf),
                 "AAPL 261218C00200000 bid=%.2f ask=%.2f",
                 5.10 + i * 0.01,
                 5.20 + i * 0.01);

        logger.log(LogLevel::DEBUG, "MarketData", buf);
    }

    snprintf(buf, sizeof(buf),
             "Order %d rejected for client %s: %s",
             10001, "ACME", "price out of range");

    logger.log(LogLevel::ERROR, "OrderRouter", buf);

    snprintf(buf, sizeof(buf),
             "Order %d rejected for client %s: %s",
             10002, "GLOBEX", "price out of range");

    logger.log(LogLevel::ERROR, "OrderRouter", buf);

    snprintf(buf, sizeof(buf),
             "Heartbeat from exchange %s", "CBOE");

    logger.log(LogLevel::INFO, "Session", buf);

    std::cout << "Messages in last second: "
              << logger.getMessagesLastSecond() << '\n';

    const auto lastError = logger.getLastError();

    if (lastError.has_value()) {
        std::cout << "Last error: "
                  << *lastError << '\n';
    }

    return 0;
}
