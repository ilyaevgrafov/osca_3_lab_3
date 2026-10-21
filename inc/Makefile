CC = gcc
CFLAGS = -O2 -std=c11 -Wall -Wextra -Wpedantic -Werror -D_GNU_SOURCE -pthread

BUILD_DIR = build
TARGET = $(BUILD_DIR)/lab3
SOURCES = main.c simulation.c

all: $(TARGET)

$(TARGET): $(SOURCES) simulation.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

clean:
	rm -f $(TARGET)

.PHONY: all clean
