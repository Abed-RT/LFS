# Makefile for LFS (Linux-like File System)
# Author: Abed Alnkib
# Description: Builds the POSIX-like filesystem implementation per specification

# Compiler and flags
CC = gcc
CPPFLAGS = -D_GNU_SOURCE
CFLAGS = -std=gnu99 -Wall -Wextra -Werror -Winline -Wconversion -Wpadded -Wshadow -Wundef \
         -Wdouble-promotion -fno-common -fstack-usage -ffunction-sections -fdata-sections -O2 -Isource
CFLAGS_DEBUG = -std=gnu99 -Wall -Wextra -Winline -Wconversion -Wpadded -Wshadow -Wundef \
               -Wdouble-promotion -fno-common -fstack-usage -ffunction-sections -fdata-sections \
               -g -O0 -DDEBUG -Isource
LDFLAGS = -lrt -Wl,--gc-sections -Wl,--print-gc-sections -Wl,-Map=$(BIN_DIR)/lfs.map

# Directories
SRC_DIR = source
BUILD_DIR = build
OBJ_DIR = $(BUILD_DIR)/obj
BIN_DIR = $(BUILD_DIR)/bin

# Source files
SOURCES = fs_node.c lfs_api.c
MAIN_SOURCE = main.c

# Object files
OBJS = $(SOURCES:%.c=$(OBJ_DIR)/%.o)
MAIN_OBJ = $(OBJ_DIR)/main.o
ALL_OBJS = $(OBJS) $(MAIN_OBJ)

# Target executable
TARGET = $(BIN_DIR)/lfs

# Default target
all: directories $(TARGET)

# Build debug version
debug: CFLAGS = $(CFLAGS_DEBUG)
debug: clean all

# Create necessary directories
directories:
	@mkdir -p $(BUILD_DIR)
	@mkdir -p $(OBJ_DIR)
	@mkdir -p $(BIN_DIR)

# Link executable
$(TARGET): $(ALL_OBJS)
	@echo "Linking $@..."
	@$(CC) $(ALL_OBJS) -o $@ $(LDFLAGS)
	@echo "Build complete: $@"
	@echo ""
	@echo "Run with: ./$(TARGET)"
	@echo "Or: make run"

# Compile main.c from root directory
$(OBJ_DIR)/main.o: $(MAIN_SOURCE)
	@echo "Compiling $<..."
	@$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# Compile source files from source directory
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@echo "Compiling $<..."
	@$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	@echo "Cleaning..."
	@rm -rf $(BUILD_DIR)
	@echo "Clean complete"

# Run the program
run: all
	@echo "Running LFS demo..."
	@echo ""
	@./$(TARGET)

# Show help
help:
	@echo "Available targets:"
	@echo "  all (default)  - Build the filesystem"
	@echo "  debug          - Build with debug symbols"
	@echo "  clean          - Remove build artifacts"
	@echo "  run            - Build and run"
	@echo "  help           - Show this help"
	@echo ""
	@echo "Build directories:"
	@echo "  Source files:  $(SRC_DIR)/"
	@echo "  Object files:  $(OBJ_DIR)/"
	@echo "  Executable:    $(TARGET)"

# Phony targets
.PHONY: all debug directories clean run help

# Dependencies
$(OBJ_DIR)/main.o: main.c $(SRC_DIR)/lfs_api.h $(SRC_DIR)/fs_node.h $(SRC_DIR)/lfs_cfg.h
$(OBJ_DIR)/fs_node.o: $(SRC_DIR)/fs_node.c $(SRC_DIR)/fs_node.h $(SRC_DIR)/lfs_cfg.h
$(OBJ_DIR)/lfs_api.o: $(SRC_DIR)/lfs_api.c $(SRC_DIR)/lfs_api.h $(SRC_DIR)/fs_node.h $(SRC_DIR)/lfs_cfg.h
