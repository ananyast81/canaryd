CC        := gcc
CFLAGS    := -Wall -Wextra -g -std=c11 -Iinclude -MMD -MP
SRC_DIR   := src
HOOK_DIR  := hook
BUILD_DIR := build

DAEMON_TARGET := $(BUILD_DIR)/canaryd
HOOK_TARGET   := $(BUILD_DIR)/pushd-hook

COMMON_SRCS := $(SRC_DIR)/protocol.c
COMMON_OBJS := $(COMMON_SRCS:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)

DAEMON_SRCS := $(SRC_DIR)/main.c $(SRC_DIR)/daemonize.c $(SRC_DIR)/socket_server.c $(SRC_DIR)/build_runner.c $(SRC_DIR)/checkout.c
DAEMON_OBJS := $(DAEMON_SRCS:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o) $(COMMON_OBJS)

HOOK_SRCS   := $(HOOK_DIR)/pre_push.c
HOOK_OBJS   := $(HOOK_SRCS:$(HOOK_DIR)/%.c=$(BUILD_DIR)/%.o) $(COMMON_OBJS)


ALL_OBJS    := $(DAEMON_OBJS) $(HOOK_OBJS)
# Creates dependecy (.d) files for all object files and sorts and removes duplicates
DEPS        := $(sort $(ALL_OBJS:.o=.d))

.PHONY: all clean run

all: $(DAEMON_TARGET) $(HOOK_TARGET)

$(DAEMON_TARGET): $(DAEMON_OBJS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $(DAEMON_OBJS)

$(HOOK_TARGET): $(HOOK_OBJS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $(HOOK_OBJS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: $(HOOK_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

run: all
	./$(DAEMON_TARGET)

clean:
	rm -rf $(BUILD_DIR)