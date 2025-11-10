/**
 * @file dir_ops.h
 * @brief Directory operation functions
 * @author Filesystem Project
 * @date 2024
 */

#ifndef DIR_OPS_H
#define DIR_OPS_H

/**
 * @brief List directory with detailed permissions
 * 
 * Displays directory contents with permission strings (e.g., drwxr-xr-x),
 * owner information (UID/GID), and file/directory names.
 */
void list_directory_detailed(void);

/**
 * @brief Count files and directories in current directory
 * 
 * Counts the number of files and directories in the current
 * working directory and displays statistics.
 */
void count_files(void);

/**
 * @brief Show disk usage statistics
 * 
 * Recursively counts all files and directories starting from root,
 * calculates total size, and shows node usage statistics.
 */
void show_disk_usage(void);

/**
 * @brief Show detailed file/directory information (stat)
 * 
 * Prompts for a file or directory name and displays:
 * - Type (file or directory)
 * - Permissions (octal format)
 * - Owner (UID/GID)
 * - Size (for files)
 * - Access, modify, and change times
 */
void show_file_info(void);

/**
 * @brief Run filesystem demonstration
 * 
 * Executes a series of filesystem operations to demonstrate
 * functionality including:
 * - Creating directories and files
 * - Writing and reading files
 * - Listing contents
 * - Testing directory deletion protection
 * - Cleanup operations
 */
void run_demo(void);

#endif /* DIR_OPS_H */