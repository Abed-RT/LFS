# Makefile for Simple Filesystem Project
# Author: Abed Alnkib
# Description: Builds the filesystem demo application with modular API structure

# Compiler and flags
CC = gcc
CFLAGS = -Wall -Wextra -Werror -std=c11 -pedantic -O2 -Isource -Iapi
CFLAGS_DEBUG = -Wall -Wextra -std=c11 -pedantic -g -O0 -DDEBUG -Isource -Iapi
LDFLAGS = 

# Directories
SRC_DIR = source
API_DIR = api
BUILD_DIR = build
OBJ_DIR = $(BUILD_DIR)/obj
BIN_DIR = $(BUILD_DIR)/bin

# Source files
SRC_SOURCES = auth_layer.c fs_node.c fs_ops.c lfs_util.c
API_SOURCES = utils.c file_ops.c dir_ops.c permission_ops.c user_ops.c system_ops.c
MAIN_SOURCE = main.c

# Object files
SRC_OBJS = $(SRC_SOURCES:%.c=$(OBJ_DIR)/%.o)
API_OBJS = $(API_SOURCES:%.c=$(OBJ_DIR)/%.o)
MAIN_OBJ = $(OBJ_DIR)/main.o
OBJS = $(SRC_OBJS) $(API_OBJS) $(MAIN_OBJ)

# Target executable
TARGET = $(BIN_DIR)/filesystem

# Default target
all: directories $(TARGET)

# Build original version
original: all

# Build debug version
debug: CFLAGS = $(CFLAGS_DEBUG)
debug: clean all

# Create necessary directories
directories:
	@mkdir -p $(BUILD_DIR)
	@mkdir -p $(OBJ_DIR)
	@mkdir -p $(BIN_DIR)

# Link executable
$(TARGET): $(OBJS)
	@echo "Linking $@..."
	@$(CC) $(OBJS) -o $@ $(LDFLAGS)
	@echo "Build complete: $@"
	@echo ""
	@echo "Run with: ./$(TARGET)"
	@echo "Or: make run"

# Compile main.c from root directory
$(OBJ_DIR)/main.o: $(MAIN_SOURCE)
	@echo "Compiling $<..."
	@$(CC) $(CFLAGS) -c $< -o $@

# Compile source files from source directory
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@echo "Compiling $<..."
	@$(CC) $(CFLAGS) -c $< -o $@

# Compile API files from api directory
$(OBJ_DIR)/%.o: $(API_DIR)/%.c
	@echo "Compiling $<..."
	@$(CC) $(CFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	@echo "Cleaning..."
	@rm -rf $(BUILD_DIR)
	@echo "Clean complete"

# Run the program
run: all
	@echo "Running filesystem demo..."
	@echo ""
	@./$(TARGET)

# Static analysis with cppcheck (if available)
check:
	@which cppcheck > /dev/null && cppcheck --enable=all --suppress=missingIncludeSystem \
		$(MAIN_SOURCE) $(SRC_DIR)/*.c $(API_DIR)/*.c || echo "cppcheck not installed"

# Format code with clang-format (if available)
format:
	@which clang-format > /dev/null && clang-format -i \
		$(MAIN_SOURCE) $(SRC_DIR)/*.c $(SRC_DIR)/*.h $(API_DIR)/*.c $(API_DIR)/*.h \
		|| echo "clang-format not installed"

# Generate documentation with Doxygen (if available)
docs:
	@which doxygen > /dev/null && doxygen Doxyfile || echo "doxygen not installed"

# Install target (optional)
install: all
	@echo "Installing to /usr/local/bin..."
	@sudo cp $(TARGET) /usr/local/bin/filesystem-demo
	@echo "Installation complete"

# Uninstall target
uninstall:
	@echo "Uninstalling from /usr/local/bin..."
	@sudo rm -f /usr/local/bin/filesystem-demo
	@echo "Uninstall complete"

# Show project structure
tree:
	@echo "Project Structure:"
	@echo "."
	@echo "├── main.c"
	@echo "├── Makefile"
	@echo "├── source/"
	@echo "│   ├── auth_layer.c"
	@echo "│   ├── auth_layer.h"
	@echo "│   ├── config.h"
	@echo "│   ├── fs_node.c"
	@echo "│   ├── fs_node.h"
	@echo "│   ├── fs_ops.c"
	@echo "│   ├── fs_ops.h"
	@echo "│   ├── lfs_util.c"
	@echo "│   └── lfs_util.h"
	@echo "├── api/"
	@echo "│   ├── utils.c"
	@echo "│   ├── utils.h"
	@echo "│   ├── file_ops.c"
	@echo "│   ├── file_ops.h"
	@echo "│   ├── dir_ops.c"
	@echo "│   ├── dir_ops.h"
	@echo "│   ├── permission_ops.c"
	@echo "│   ├── permission_ops.h"
	@echo "│   ├── user_ops.c"
	@echo "│   ├── user_ops.h"
	@echo "│   ├── system_ops.c"
	@echo "│   └── system_ops.h"
	@echo "└── build/"
	@echo "    ├── obj/       (object files)"
	@echo "    └── bin/       (executable)"

# Show help
help:
	@echo "Available targets:"
	@echo "  all (default)  - Build the filesystem"
	@echo "  original       - Build original version (same as all)"
	@echo "  debug          - Build with debug symbols"
	@echo "  clean          - Remove build artifacts"
	@echo "  run            - Build and run"
	@echo "  check          - Run static analysis (cppcheck)"
	@echo "  format         - Format code (clang-format)"
	@echo "  docs           - Generate documentation (Doxygen)"
	@echo "  install        - Install to system"
	@echo "  uninstall      - Remove from system"
	@echo "  tree           - Show project structure"
	@echo "  help           - Show this help"
	@echo ""
	@echo "Build directories:"
	@echo "  Source files:  $(SRC_DIR)/"
	@echo "  API files:     $(API_DIR)/"
	@echo "  Object files:  $(OBJ_DIR)/"
	@echo "  Executable:    $(TARGET)"

# Phony targets
.PHONY: all original debug directories clean run check format docs install uninstall tree help

# Dependencies
$(OBJ_DIR)/main.o: main.c \
	$(SRC_DIR)/auth_layer.h $(SRC_DIR)/fs_ops.h \
	$(API_DIR)/utils.h $(API_DIR)/file_ops.h $(API_DIR)/dir_ops.h \
	$(API_DIR)/permission_ops.h $(API_DIR)/user_ops.h $(API_DIR)/system_ops.h

$(OBJ_DIR)/auth_layer.o: $(SRC_DIR)/auth_layer.c $(SRC_DIR)/auth_layer.h $(SRC_DIR)/config.h
$(OBJ_DIR)/fs_node.o: $(SRC_DIR)/fs_node.c $(SRC_DIR)/fs_node.h $(SRC_DIR)/config.h
$(OBJ_DIR)/fs_ops.o: $(SRC_DIR)/fs_ops.c $(SRC_DIR)/fs_ops.h $(SRC_DIR)/fs_node.h $(SRC_DIR)/auth_layer.h
$(OBJ_DIR)/lfs_util.o: $(SRC_DIR)/lfs_util.c $(SRC_DIR)/lfs_util.h

$(OBJ_DIR)/utils.o: $(API_DIR)/utils.c $(API_DIR)/utils.h \
	$(SRC_DIR)/fs_node.h $(SRC_DIR)/auth_layer.h $(SRC_DIR)/fs_ops.h $(SRC_DIR)/config.h
$(OBJ_DIR)/file_ops.o: $(API_DIR)/file_ops.c $(API_DIR)/file_ops.h $(API_DIR)/utils.h \
	$(SRC_DIR)/fs_ops.h $(SRC_DIR)/fs_node.h $(SRC_DIR)/config.h
$(OBJ_DIR)/dir_ops.o: $(API_DIR)/dir_ops.c $(API_DIR)/dir_ops.h $(API_DIR)/utils.h \
	$(SRC_DIR)/fs_ops.h $(SRC_DIR)/fs_node.h $(SRC_DIR)/auth_layer.h $(SRC_DIR)/config.h
$(OBJ_DIR)/permission_ops.o: $(API_DIR)/permission_ops.c $(API_DIR)/permission_ops.h $(API_DIR)/utils.h \
	$(SRC_DIR)/fs_ops.h $(SRC_DIR)/fs_node.h $(SRC_DIR)/auth_layer.h
$(OBJ_DIR)/user_ops.o: $(API_DIR)/user_ops.c $(API_DIR)/user_ops.h $(API_DIR)/utils.h \
	$(SRC_DIR)/auth_layer.h
$(OBJ_DIR)/system_ops.o: $(API_DIR)/system_ops.c $(API_DIR)/system_ops.h $(API_DIR)/utils.h \
	$(SRC_DIR)/config.h $(SRC_DIR)/fs_node.h
