/**
 * @file file_ops.h
 * @brief File operation functions
 * @author Filesystem Project
 * @date 2024
 */

#ifndef FILE_OPS_H
#define FILE_OPS_H

/**
 * @brief Copy a file to another location
 * 
 * Prompts user for source and destination file names,
 * reads the source file and creates a copy with the same permissions.
 */
void copy_file(void);

/**
 * @brief Move or rename a file/directory
 * 
 * Prompts user for source and destination names,
 * changes the name of the filesystem node.
 */
void move_file(void);

/**
 * @brief View file contents (cat command)
 * 
 * Prompts for filename and displays the entire file content.
 */
void view_file(void);

/**
 * @brief Simple text editor for files
 * 
 * Prompts for filename, shows current content if exists,
 * and allows user to enter new content line by line.
 */
void edit_file(void);

/**
 * @brief Append data to end of file
 * 
 * Prompts for filename and data to append,
 * preserves existing content.
 */
void append_to_file(void);

/**
 * @brief Show first N lines of a file
 * 
 * Prompts for filename and number of lines (default 10),
 * displays the first N lines of the file.
 */
void show_head(void);

/**
 * @brief Show last N lines of a file
 * 
 * Prompts for filename and number of lines (default 10),
 * displays the last N lines of the file.
 */
void show_tail(void);

/**
 * @brief Count lines, words, and characters in a file
 * 
 * Prompts for filename and displays statistics
 * about the file content.
 */
void word_count(void);

/**
 * @brief Compare two files for differences
 * 
 * Prompts for two filenames and compares their content,
 * showing whether they are identical or different.
 */
void compare_files(void);

/**
 * @brief Concatenate two files into a destination file
 * 
 * Prompts for two source files and a destination file,
 * combines the content of both source files.
 */
void concatenate_files(void);

/**
 * @brief Search for pattern in files (grep)
 * 
 * Prompts for a search pattern and searches through
 * all files in current directory for matches.
 */
void grep_files(void);

#endif /* FILE_OPS_H */