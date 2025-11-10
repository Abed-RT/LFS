/**
 * @file utils.h
 * @brief Utility functions for filesystem operations
 * @author Filesystem Project
 * @date 2024
 */

#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>
#include <stdint.h>
#include "../source/fs_node.h"

/* Command history configuration */
#define MAX_HISTORY 50

/* External variables for command history */
extern char command_history[MAX_HISTORY][100];
extern int history_count;

/**
 * @brief Clear input buffer
 * 
 * Reads and discards characters from stdin until newline or EOF
 */
void clear_input(void);

/**
 * @brief Read a line of input safely
 * 
 * @param prompt The prompt to display to the user
 * @param buf Buffer to store the input
 * @param size Size of the buffer
 * @return 0 on success, -1 on failure
 */
int read_line(const char *prompt, char *buf, size_t size);

/**
 * @brief Add command to history
 * 
 * @param cmd Command string to add to history
 */
void add_to_history(const char *cmd);

/**
 * @brief Convert uint64_t name to string
 * 
 * @param name The uint64_t encoded name
 * @param buf Buffer to store the string
 * @param bufsize Size of the buffer
 */
void u64_to_name(uint64_t name, char *buf, size_t bufsize);

/**
 * @brief Get current working directory as string
 * 
 * @param path Buffer to store the path
 * @param size Size of the buffer
 */
void get_pwd(char *path, size_t size);

/**
 * @brief Display current path and user information
 */
void show_path(void);

/**
 * @brief Show file/directory permissions in human-readable format
 * 
 * @param node The filesystem node to display permissions for
 */
void show_permissions(fs_node_t *node);

/**
 * @brief Display the main menu
 */
void show_menu(void);

#endif /* UTILS_H */