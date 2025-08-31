CC := gcc
CFLAGS := -Wall -Wextra -O2

SRC_DIR := src
BUILD_DIR := build

TARGETS := $(BUILD_DIR)/sender $(BUILD_DIR)/receiver

all: $(TARGETS)

$(BUILD_DIR)/sender: $(SRC_DIR)/sender.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $<

$(BUILD_DIR)/receiver: $(SRC_DIR)/receiver.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $<

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean
