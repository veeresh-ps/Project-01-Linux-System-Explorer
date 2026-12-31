CC ?= gcc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -Werror -g -O0
CPPFLAGS ?= -D_POSIX_C_SOURCE=200809L

TARGET := build/system-info

# The /proc/meminfo parser. Module 02 learners can build the program and all
# tests with their own implementation:
#   make clean test MEMINFO_IMPL=evidence/local/meminfo.c
MEMINFO_IMPL ?= src/meminfo.c

# The /proc/PID/stat parser. Module 03 learners swap in their own the same way:
#   make clean test PROCSTAT_IMPL=evidence/local/proc_stat.c
PROCSTAT_IMPL ?= src/proc_stat.c

PROCESS_SOURCES := src/process_info.c src/runtime_info.c src/proc_file.c $(PROCSTAT_IMPL)
SOURCES := src/main.c src/cpu_info.c src/memory_info.c $(MEMINFO_IMPL) $(PROCESS_SOURCES)
HEADERS := src/cpu_info.h src/memory_info.h src/meminfo.h \
           src/process_info.h src/runtime_info.h src/proc_file.h src/proc_stat.h

.PHONY: all test test-meminfo test-units test-proc-stat test-process-units clean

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

# Always rebuilt, so switching PROCSTAT_IMPL can never test a stale binary.
test-proc-stat:
	@mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) -Isrc tests/test_proc_stat.c $(PROCSTAT_IMPL) -o build/test-proc-stat
	@./build/test-proc-stat

test-process-units:
	@mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) -Isrc tests/test_process_units.c $(PROCESS_SOURCES) $(MEMINFO_IMPL) -o build/test-process-units
	@./build/test-process-units

test: $(TARGET) test-meminfo test-units test-proc-stat test-process-units
	@sh tests/test-system-info.sh ./$(TARGET)
	@sh tests/test-cpu-memory.sh ./$(TARGET)
	@sh tests/test-process-runtime.sh ./$(TARGET)

clean:
	rm -rf build
