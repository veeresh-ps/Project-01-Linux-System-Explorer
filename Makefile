CC ?= gcc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -Werror -g -O0
CPPFLAGS ?= -D_POSIX_C_SOURCE=200809L

TARGET := build/system-info
SOURCE := src/main.c

.PHONY: all test clean

all: $(TARGET)

$(TARGET): $(SOURCE)
	@mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCE) -o $(TARGET)

test: $(TARGET)
	@./$(TARGET) > build/system-info.out
	@grep -q '^System name:' build/system-info.out
	@grep -q '^Kernel release:' build/system-info.out
	@grep -q '^Machine architecture:' build/system-info.out
	@echo "PASS: system identity report contains the required fields"

clean:
	rm -rf build
