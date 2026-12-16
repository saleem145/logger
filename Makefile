CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -pthread -I.
COVERAGE_FLAGS = --coverage -g -O0

TARGET = logger

SOURCES = main.cpp logger.cpp lru_cache.cpp
HEADERS = logger.h lru_cache.h

UNIT_DIR = unit
COVERAGE_SOURCES = logger.cpp lru_cache.cpp

.PHONY: all run test coverage clean

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $(TARGET)

test_lru_cache: $(UNIT_DIR)/test_lru_cache.cpp lru_cache.cpp lru_cache.h
	$(CXX) $(CXXFLAGS) $(UNIT_DIR)/test_lru_cache.cpp lru_cache.cpp -o test_lru_cache

test_logger: $(UNIT_DIR)/test_logger.cpp logger.cpp lru_cache.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) $(UNIT_DIR)/test_logger.cpp logger.cpp lru_cache.cpp -o test_logger

run: $(TARGET)
	./$(TARGET)

test: test_lru_cache test_logger
	./test_lru_cache
	./test_logger

coverage:
	@rm -f *.gcda *.gcno *.gcov
	@$(CXX) $(CXXFLAGS) $(COVERAGE_FLAGS) -c $(COVERAGE_SOURCES)
	@$(CXX) $(CXXFLAGS) $(COVERAGE_FLAGS) $(UNIT_DIR)/test_lru_cache.cpp lru_cache.o -o coverage_cache
	@$(CXX) $(CXXFLAGS) $(COVERAGE_FLAGS) $(UNIT_DIR)/test_logger.cpp logger.o lru_cache.o -o coverage_logger
	@./coverage_cache
	@./coverage_logger
	@gcov -r $(COVERAGE_SOURCES) > /dev/null
	@echo ""
	@echo "========== CODE COVERAGE =========="
	@for file in $(COVERAGE_SOURCES); do \
		echo ""; \
		echo "=== $$file ==="; \
		awk -F: '/^[[:space:]]*([0-9]+|#####|=====)[[:space:]]*:/ { \
			total++; if ($$1 + 0 > 0) covered++ \
		} END { \
			printf "Coverage: %.2f%% (%d/%d lines)\n", \
			total ? 100 * covered / total : 0, covered, total \
		}' $$file.gcov; \
		echo "Uncovered lines:"; \
		grep -E '^[[:space:]]*(#####|=====):' $$file.gcov || echo "None"; \
	done

clean:
	rm -f $(TARGET) test_lru_cache test_logger
	rm -f coverage_cache coverage_logger
	rm -f *.o *.gcda *.gcno *.gcov
