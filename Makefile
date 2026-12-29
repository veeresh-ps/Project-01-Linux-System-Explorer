CC ?= gcc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -Werror -g -O0
CPPFLAGS ?= -D_POSIX_C_SOURCE=200809L

TARGET := build/system-info

# The /proc/meminfo parser. Module 02 learners can build the program and all
# tests with their own implementation:
#   make clean test MEMINFO_IMPL=evidence/local/meminfo.c
MEMINFO_IMPL ?= src/meminfo.c

SOURCES := src/main.c src/cpu_info.c src/memory_info.c $(MEMINFO_IMPL)
HEADERS := src/cpu_info.h src/memory_info.h src/meminfo.h

.PHONY: all test test-meminfo test-units clean

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	@mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) -Isrc $(SOURCES) -o $(TARGET)

# Always rebuilt, so switching MEMINFO_IMPL can never test a stale binary.
test-meminfo:
	@mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) -Isrc tests/test_meminfo.c $(MEMINFO_IMPL) -o build/test-meminfo
	@./build/test-meminfo tests/fixtures/meminfo

test-units: $(HEADERS) src/memory_info.c $(MEMINFO_IMPL) tests/test_memory_units.c
	@mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) -Isrc tests/test_memory_units.c src/memory_info.c $(MEMINFO_IMPL) -o build/test-memory-units
	@./build/test-memory-units

test: $(TARGET) test-meminfo test-units
	@sh tests/test-system-info.sh ./$(TARGET)
	@sh tests/test-cpu-memory.sh ./$(TARGET)

clean:
	rm -rf build
