/**
 * @file system_ops.h
 * @brief System information and utility functions
 * @author Filesystem Project
 * @date 2024
 */

#ifndef SYSTEM_OPS_H
#define SYSTEM_OPS_H

/**
 * @brief Display filesystem system information
 * 
 * Shows configuration limits:
 * - Maximum files and directories
 * - Maximum nodes
 * - Maximum file size
 * - Maximum name length
 * - Current node usage and percentage
 */
void show_system_info(void);

/**
 * @brief Clear the terminal screen
 * 
 * Uses system() call to clear screen:
 * - Windows: cls
 * - Unix/Linux: clear
 */
void clear_screen(void);

/**
 * @brief Display command history
 * 
 * Shows the last commands executed (up to 50 entries)
 * with numbered list for reference.
 */
void show_history(void);

/**
 * @brief Display help information
 * 
 * Shows comprehensive help with all available commands
 * organized by category:
 * - File Operations
 * - Directory Operations
 * - Permissions
 * - Information
 * - Search
 * - User Management
 * - System
 */
void show_help(void);

/**
 * @brief Display about/version information
 * 
 * Shows program information:
 * - Program name and version
 * - Description
 * - Feature list
 * - Author and date
 */
void show_about(void);

#endif /* SYSTEM_OPS_H */