CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -pthread

TARGET = logger
SOURCES = main.cpp logger.cpp lru_cache.cpp
HEADERS = logger.h lru_cache.h

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
