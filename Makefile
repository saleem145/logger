CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -pthread

TARGET = logger
SOURCES = main.cpp logger.cpp

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SOURCES) logger.h
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
