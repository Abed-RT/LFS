/**
 * @file fs_ops.h
 * @brief High-level filesystem operations interface
 * 
 * Provides user-facing filesystem operations like mkdir, touch,
 * read, write, etc.
 */

#ifndef FS_OPS_H
#define FS_OPS_H

#include "fs_node.h"

/**
 * @brief Initialize the filesystem
 * 
 * Creates the root directory and sets it as the current working directory.
 * Must be called before any other filesystem operations.
 * 
 * @return 0 on success, -1 on failure
 */
int fs_init(void);

/**
 * @brief Create a new directory
 * 
 * Creates a directory with the given name in the current working directory.
 * Requires write permission on the current directory.
 * 
 * @param name Directory name (max MAX_NAME_LEN characters)
 * @param mode Permission mode (e.g., 0755)
 * @return 0 on success, -1 on failure
 */
int fs_mkdir(const char *name, mode_t mode);

/**
 * @brief Change to parent directory
 * 
 * Moves the current working directory to its parent. Fails if
 * already at root or if no execute permission on parent.
 * 
 * @return 0 on success, -1 on failure
 */
int fs_cd_up(void);

/**
 * @brief Change to child directory
 * 
 * Moves the current working directory to the named child directory.
 * Requires execute permission on the target directory.
 * 
 * @param name Name of child directory to enter
 * @return 0 on success, -1 on failure
 */
int fs_cd_down(const char *name);

/**
 * @brief Create a new empty file
 * 
 * Creates a file with the given name in the current working directory.
 * Requires write permission on the current directory.
 * 
 * @param name File name (max MAX_NAME_LEN characters)
 * @param mode Permission mode (e.g., 0644)
 * @return 0 on success, -1 on failure
 */
int fs_touch(const char *name, mode_t mode);

/**
 * @brief Write data to a file
 * 
 * Writes the given string data to the named file in the current
 * working directory. Requires write permission on the file.
 * 
 * @param name File name
 * @param data String data to write (null-terminated)
 * @return 0 on success, -1 on failure
 */
int fs_write(const char *name, const char *data);

/**
 * @brief Read data from a file
 * 
 * Reads the contents of the named file into the provided buffer.
 * Requires read permission on the file.
 * 
 * @param name File name
 * @param buf Buffer to read data into
 * @param bufsize Size of buffer (must be larger than file size)
 * @return 0 on success, -1 on failure
 */
int fs_read(const char *name, char *buf, size_t bufsize);

/**
 * @brief List directory contents
 * 
 * Prints the contents of the current working directory to stdout.
 * Requires read permission on the directory.
 * 
 * @return 0 on success, -1 on failure
 */
int fs_ls(void);

/**
 * @brief Delete a file or empty directory
 * 
 * Removes the named file or directory from the current working directory.
 * Directories must be empty. Requires write permission on the parent directory.
 * 
 * @param name Name of file or directory to delete
 * @return 0 on success, -1 on failure
 */
int fs_unlink(const char *name);

/**
 * @brief Get current working directory node
 * 
 * @return Pointer to current directory node
 */
fs_node_t* fs_get_current_dir(void);

/**
 * @brief Get current working directory path
 * 
 * Builds the full path from root to current directory.
 * 
 * @param buf Buffer to store path string
 * @param bufsize Size of buffer
 * @return Pointer to buf on success, NULL on failure
 */
const char* fs_get_pwd(char *buf, size_t bufsize);

/**
 * @brief Get the current working directory
 * 
 * Returns a pointer to the current working directory node.
 * This is useful for displaying the current path or checking
 * the current location in the filesystem hierarchy.
 * 
 * @return Pointer to the current directory node, or NULL if not initialized
 * 
 * @note The returned pointer should not be modified directly
 * @see fs_cd_up(), fs_cd_down()
 * 
 * @example
 * fs_node_t *cwd = fs_get_current_dir();
 * if (cwd == fs_root) {
 *     printf("Currently at root\n");
 * }
 */
fs_node_t* fs_get_current_dir(void);

#endif /* FS_OPS_H */