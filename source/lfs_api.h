/**
 * @file lfs_api.h
 * @brief POSIX-like file system API per specification
 */

#ifndef LFS_API_H
#define LFS_API_H

#include "fs_node.h"

/* ========== File Descriptor Management ========== */

/* File descriptor structure */
typedef struct {
    node_t *node_p;       /* Pointer to the open file/directory node */
    uint32_t offset;      /* Current file position */
    uint16_t flags;       /* Open flags */
    uint16_t in_use;      /* Whether this FD is active */
} file_descriptor_t;

/* Open flags */
#define O_RDONLY    (uint16_t)(0x01)
#define O_WRONLY    (uint16_t)(0x02)
#define O_RDWR      (uint16_t)(0x03)
#define O_CREAT     (uint16_t)(0x04)
#define O_TRUNC     (uint16_t)(0x08)
#define O_APPEND    (uint16_t)(0x10)

/* Seek whence */
typedef enum {
    LFS_SEEK_SET = 0,
    LFS_SEEK_CUR = 1,
    LFS_SEEK_END = 2
} seek_whence_e;

/* ========== ioctl Request Codes ========== */
typedef enum {
    IOCTL_ENABLE_LOCK = 1,
    IOCTL_DISABLE_LOCK = 2
} ioctl_request_e;

/* ========== User Management Structure ========== */

typedef struct {
    uint8_t uid;
    uint8_t gid;
    uint16_t in_use;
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
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e init_fs(void);

/* ========== File Operations ========== */

/**
 * Open a file or directory
 * @param path_p Path to file/directory (relative to cwd or absolute)
 * @param flags Open flags (O_RDONLY, O_WRONLY, O_RDWR, O_CREAT, O_TRUNC, O_APPEND)
 * @param perm Permissions if creating new file (only with O_CREAT)
 * @return File descriptor on success, -1 on failure
 */
int32_t open(const char *path_p, uint16_t flags, uint16_t perm);

/**
 * Close a file or directory
 * @param fd File descriptor
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e close(int32_t fd);

/**
 * Read data from a file
 * @param fd File descriptor
 * @param buf_p Buffer to read into
 * @param count Number of bytes to read
 * @return Number of bytes read, negative error code on failure
 */
int32_t read(int32_t fd, void *buf_p, uint32_t count);

/**
 * Write data to a file
 * @param fd File descriptor
 * @param buf_p Buffer to write from
 * @param count Number of bytes to write
 * @return Number of bytes written, negative error code on failure
 */
int32_t write(int32_t fd, const void *buf_p, uint32_t count);

/**
 * Move file position
 * @param fd File descriptor
 * @param offset Offset to seek to
 * @param whence SEEK_SET, SEEK_CUR, or SEEK_END
 * @return New file position, negative error code on failure
 */
int32_t seek(int32_t fd, int32_t offset, seek_whence_e whence);

/**
 * Reset file pointer to beginning
 * @param fd File descriptor
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e lfs_rewind(int32_t fd);

/**
 * I/O control
 * @param fd File descriptor
 * @param request Request code (IOCTL_ENABLE_LOCK, IOCTL_DISABLE_LOCK)
 * @param arg_p Argument
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e ioctl(int32_t fd, uint32_t request, void *arg_p);

/* ========== Directory Operations ========== */

/**
 * Create a directory
 * @param path_p Directory path (relative to cwd or absolute)
 * @param perm Permissions for new directory
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e mkdir(const char *path_p, uint16_t perm);

/**
 * Change current working directory
 * @param path_p Directory path
 * @return Pointer to new cwd node on success, NULL on failure
 */
node_t *chdir(const char *path_p);

/**
 * Get current working directory
 * @return Pointer to current working directory node
 */
node_t *getcwd(void);

/* ========== File/Directory Manipulation ========== */

/**
 * Copy file or directory (recursive for directories)
 * @param src_p Source path
 * @param dest_p Destination path
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e copy(const char *src_p, const char *dest_p);

/**
 * Move/rename file or directory
 * @param src_p Source path
 * @param dest_p Destination path
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e move(const char *src_p, const char *dest_p);

/**
 * Remove file or directory (recursive for directories)
 * @param path_p Path to remove
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e rm(const char *path_p);

/**
 * Rename file or directory
 * @param oldpath_p Old path
 * @param newpath_p New path
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e lfs_rename(const char *oldpath_p, const char *newpath_p);

/* ========== Metadata Operations ========== */

/**
 * Get file/directory metadata
 * @param path_p Path to file/directory
 * @param statbuf_p Buffer to store metadata
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e stat(const char *path_p, stat_t *statbuf_p);

/**
 * Truncate file to specified size
 * @param path_p Path to file
 * @param length New file size
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e truncate(const char *path_p, uint32_t length);

/* ========== Permission/Ownership Operations ========== */

/**
 * Change file/directory permissions
 * @param path_p Path to file/directory
 * @param perm New permissions
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e chmod(const char *path_p, uint16_t perm);

/**
 * Change file/directory ownership
 * @param path_p Path to file/directory
 * @param uid New owner UID
 * @param gid New owner GID
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e chown(const char *path_p, uint8_t uid, uint8_t gid);

/* ========== User Management ========== */

/**
 * Switch active user
 * @param uid User ID
 * @param gid Group ID
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e chusr(uint8_t uid, uint8_t gid);

/**
 * Add a user to the system
 * @param uid User ID
 * @param gid Group ID
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e addusr(uint8_t uid, uint8_t gid);

/**
 * Delete a user from the system
 * @param uid User ID
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e delusr(uint8_t uid);

#endif /* LFS_API_H */
