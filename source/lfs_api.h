/**
 * @file lfs_api.h
 * @brief POSIX-like file system API per specification
 */

#ifndef LFS_API_H
#define LFS_API_H

#include "fs_node.h"
#include <stddef.h>
#include <sys/types.h>

/* ========== File Descriptor Management ========== */

#define MAX_OPEN_FILES 32

/* File descriptor structure */
typedef struct {
    node_t *node;         /* Pointer to the open file/directory node */
    uint32_t offset;      /* Current file position */
    int flags;            /* Open flags */
    bool in_use;          /* Whether this FD is active */
} file_descriptor_t;

/* Open flags */
#define O_RDONLY    0x01
#define O_WRONLY    0x02
#define O_RDWR      0x03
#define O_CREAT     0x04
#define O_TRUNC     0x08
#define O_APPEND    0x10

/* Seek whence */
#define SEEK_SET    0
#define SEEK_CUR    1
#define SEEK_END    2

/* ========== User Management Structure ========== */

#define MAX_USERS 256

typedef struct {
    uint8_t uid;
    uint8_t gid;
    bool in_use;
} user_entry_t;

/* ========== stat structure ========== */

typedef struct {
    uint64_t name;
    uint16_t perm;
    uint8_t uid;
    uint8_t gid;
    uint32_t size;
    timestamp_t atime;
    timestamp_t mtime;
    timestamp_t ctime;
} stat_t;

/* ========== File System Initialization ========== */

/**
 * Initialize the file system
 * Loads from persistent memory (linker section .file_system_base)
 * @return 0 on success, -1 on failure
 */
int init_fs(void);

/* ========== File Operations ========== */

/**
 * Open a file or directory
 * @param path Path to file/directory (relative to cwd or absolute)
 * @param flags Open flags (O_RDONLY, O_WRONLY, O_RDWR, O_CREAT, O_TRUNC, O_APPEND)
 * @param perm Permissions if creating new file (only with O_CREAT)
 * @return File descriptor on success, -1 on failure
 */
int open(const char *path, int flags, uint16_t perm);

/**
 * Close a file or directory
 * @param fd File descriptor
 * @return 0 on success, -1 on failure
 */
int close(int fd);

/**
 * Read data from a file
 * @param fd File descriptor
 * @param buf Buffer to read into
 * @param count Number of bytes to read
 * @return Number of bytes read, -1 on failure
 */
ssize_t read(int fd, void *buf, size_t count);

/**
 * Write data to a file
 * @param fd File descriptor
 * @param buf Buffer to write from
 * @param count Number of bytes to write
 * @return Number of bytes written, -1 on failure
 */
ssize_t write(int fd, const void *buf, size_t count);

/**
 * Move file position
 * @param fd File descriptor
 * @param offset Offset to seek to
 * @param whence SEEK_SET, SEEK_CUR, or SEEK_END
 * @return New file position, -1 on failure
 */
off_t seek(int fd, off_t offset, int whence);

/**
 * Reset file pointer to beginning
 * @param fd File descriptor
 * @return 0 on success, -1 on failure
 */
int lfs_rewind(int fd);

/**
 * I/O control (hook for future use)
 * @param fd File descriptor
 * @param request Request code
 * @param arg Argument
 * @return Implementation-defined
 */
int ioctl(int fd, unsigned long request, void *arg);

/* ========== Directory Operations ========== */

/**
 * Create a directory
 * @param path Directory path (relative to cwd or absolute)
 * @param perm Permissions for new directory
 * @return 0 on success, -1 on failure
 */
int mkdir(const char *path, uint16_t perm);

/**
 * Change current working directory
 * @param path Directory path
 * @return 0 on success, -1 on failure
 */
int chdir(const char *path);

/**
 * Get current working directory
 * @param buf Buffer to store path
 * @param size Buffer size
 * @return buf on success, NULL on failure
 */
char *getcwd(char *buf, size_t size);

/* ========== File/Directory Manipulation ========== */

/**
 * Copy file or directory (recursive for directories)
 * @param src Source path
 * @param dest Destination path
 * @return 0 on success, -1 on failure
 */
int copy(const char *src, const char *dest);

/**
 * Move/rename file or directory
 * @param src Source path
 * @param dest Destination path
 * @return 0 on success, -1 on failure
 */
int move(const char *src, const char *dest);

/**
 * Remove file or directory (recursive for directories)
 * @param path Path to remove
 * @return 0 on success, -1 on failure
 */
int rm(const char *path);

/**
 * Rename file or directory
 * @param oldpath Old path
 * @param newpath New path
 * @return 0 on success, -1 on failure
 */
int rename(const char *oldpath, const char *newpath);

/* ========== Metadata Operations ========== */

/**
 * Get file/directory metadata
 * @param path Path to file/directory
 * @param statbuf Buffer to store metadata
 * @return 0 on success, -1 on failure
 */
int stat(const char *path, stat_t *statbuf);

/**
 * Truncate file to specified size
 * @param path Path to file
 * @param length New file size
 * @return 0 on success, -1 on failure
 */
int truncate(const char *path, uint32_t length);

/* ========== Permission/Ownership Operations ========== */

/**
 * Change file/directory permissions
 * @param path Path to file/directory
 * @param perm New permissions
 * @return 0 on success, -1 on failure
 */
int chmod(const char *path, uint16_t perm);

/**
 * Change file/directory ownership
 * @param path Path to file/directory
 * @param uid New owner UID
 * @param gid New owner GID
 * @return 0 on success, -1 on failure
 */
int chown(const char *path, uint8_t uid, uint8_t gid);

/* ========== User Management ========== */

/**
 * Switch active user
 * @param uid User ID
 * @param gid Group ID
 * @return 0 on success, -1 on failure
 */
int chusr(uint8_t uid, uint8_t gid);

/**
 * Add a user to the system
 * @param uid User ID
 * @param gid Group ID
 * @return 0 on success, -1 on failure
 */
int addusr(uint8_t uid, uint8_t gid);

/**
 * Delete a user from the system
 * @param uid User ID
 * @return 0 on success, -1 on failure
 */
int delusr(uint8_t uid);

/* ========== Helper Functions ========== */

/**
 * Resolve path to node
 * @param path Path string (absolute or relative)
 * @return Pointer to node, NULL if not found
 */
node_t *resolve_path(const char *path);

/**
 * Split path into parent and child name
 * @param path Full path
 * @param parent_path Buffer for parent path
 * @param child_name Buffer for child name
 * @return 0 on success, -1 on failure
 */
int split_path(const char *path, char *parent_path, char *child_name);

#endif /* LFS_API_H */
