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
	@sh tests/test-system-info.sh ./$(TARGET)

clean:
	rm -rf build
