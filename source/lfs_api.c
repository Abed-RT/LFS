/**
 * @file lfs_api.c
 * @brief POSIX-like file system API implementation
 */

/* ========== Includes ========== */
#include "lfs_api.h"
#include "fs_node.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ========== Type Declarations ========== */

/* Stack entry for iterative rm_recursive */
typedef struct rm_stack_entry {
    node_t *node_p;
    uint8_t state;  /* 0=initial, 1=processing_subdirs, 2=processing_files, 3=cleanup */
    uint8_t padding[7];  /* Explicit padding to avoid -Wpadded warning */
} rm_stack_entry_t;

/* ========== Static Globals ========== */

/* File descriptor table */
static file_descriptor_t fd_table[LFS_CFG_MAX_OPEN_FILES];

/* User table stored in dedicated linker section */
static user_entry_t user_table[LFS_CFG_MAX_USERS] __attribute__((section(".user_table")));

/* Thread safety runtime control */
#if LFS_CFG_THREAD_SAFE
static uint16_t lfs_runtime_lock_enabled = (uint16_t)0;
#endif

/* ========== Static Helper Functions ========== */

/**
 * Update access time of a node
 * @param node_p Node to update
 */
static inline void update_atime(node_t *node_p) {
    if (node_p != NULL) {
        node_p->atime = get_current_time();
    }
}

/**
 * Update modification time and change time of a node
 * @param node_p Node to update
 */
static inline void update_mtime(node_t *node_p) {
    if (node_p != NULL) {
        timestamp_t now = get_current_time();
        node_p->mtime = now;
        node_p->ctime = now;
    }
}

/**
 * Update change time of a node
 * @param node_p Node to update
 */
static inline void update_ctime(node_t *node_p) {
    if (node_p != NULL) {
        node_p->ctime = get_current_time();
    }
}

/**
 * Resolve a path to a node
 * WARNING: Uses strtok which is not thread-safe
 * @param path_p Path to resolve (absolute or relative)
 * @return Pointer to node, NULL if not found
 */
static node_t *resolve_path(const char *path_p) {
    if (path_p == NULL || path_p[0] == '\0') {
        return NULL;
    }

    node_t *current_p;

    /* Start from root or cwd */
    if (path_p[0] == '/') {
        current_p = get_fs_root();
        path_p++;  /* Skip leading '/' */
    } else {
        current_p = get_fs_cwd();
    }

    /* Handle root or empty path */
    if (*path_p == '\0') {
        return current_p;
    }

    /* Tokenize and traverse path */
    char path_copy[LFS_CFG_MAX_PATH_LEN];
    strncpy(path_copy, path_p, (uint32_t)(LFS_CFG_MAX_PATH_LEN - 1));
    path_copy[LFS_CFG_MAX_PATH_LEN - 1] = '\0';

    char *token_p = strtok(path_copy, "/");
    while (token_p != NULL) {
        if (strcmp(token_p, ".") == 0) {
            /* Current directory - no change */
        } else if (strcmp(token_p, "..") == 0) {
            /* Parent directory */
            if (current_p->parent_p != NULL) {
                current_p = current_p->parent_p;
            }
        } else {
            /* Find child */
            uint64_t name = name_to_u64(token_p);
            node_t *child_p = find_child(current_p, name);
            if (child_p == NULL) {
                return NULL;  /* Path not found */
            }
            current_p = child_p;
        }
        token_p = strtok(NULL, "/");
    }

    return current_p;
}

/**
 * Split path into parent path and child name
 * @param path_p Full path
 * @param parent_path_p Buffer for parent path
 * @param child_name_p Buffer for child name
 * @return LFS_OK on success, error code on failure
 */
static lfs_status_e split_path(const char *path_p, char *parent_path_p, char *child_name_p) {
    if (path_p == NULL || parent_path_p == NULL || child_name_p == NULL) {
        return LFS_ERR_NULL_PTR;
    }

    /* Find last '/' */
    const char *last_slash_p = strrchr(path_p, '/');

    if (last_slash_p == NULL) {
        /* No slash - relative path in current directory */
        strcpy(parent_path_p, ".");
        strncpy(child_name_p, path_p, sizeof(uint64_t));
        child_name_p[sizeof(uint64_t)] = '\0';
    } else if (last_slash_p == path_p) {
        /* Root directory */
        strcpy(parent_path_p, "/");
        strncpy(child_name_p, last_slash_p + 1, sizeof(uint64_t));
        child_name_p[sizeof(uint64_t)] = '\0';
    } else {
        /* Copy parent path */
        uint32_t parent_len = (uint32_t)(last_slash_p - path_p);
        if (parent_len >= (uint32_t)LFS_CFG_MAX_PATH_LEN) {
            parent_len = (uint32_t)(LFS_CFG_MAX_PATH_LEN - 1);
        }
        strncpy(parent_path_p, path_p, parent_len);
        parent_path_p[parent_len] = '\0';

        /* Copy child name */
        strncpy(child_name_p, last_slash_p + 1, sizeof(uint64_t));
        child_name_p[sizeof(uint64_t)] = '\0';
    }

    return LFS_OK;
}

/**
 * Allocate a file descriptor
 * @return File descriptor index, negative error code on failure
 */
static int32_t alloc_fd(void) {
    for (uint32_t i = (uint32_t)0; i < (uint32_t)LFS_CFG_MAX_OPEN_FILES; i++) {
        if (fd_table[i].in_use == (uint16_t)0) {
            fd_table[i].in_use = (uint16_t)1;
            return (int32_t)i;
        }
    }
    return (int32_t)LFS_ERR_NO_MEMORY;  /* No free file descriptors */
}

/**
 * Free a file descriptor
 * @param fd File descriptor to free
 */
static void free_fd(int32_t fd) {
    if (fd >= (int32_t)0 && fd < (int32_t)LFS_CFG_MAX_OPEN_FILES) {
        fd_table[fd].in_use = (uint16_t)0;
        fd_table[fd].node_p = NULL;
        fd_table[fd].offset = (uint32_t)0;
        fd_table[fd].flags = (uint16_t)0;
    }
}

/**
 * Handle O_CREAT flag in open()
 * @param path_p Path to file
 * @param perm Permissions for new file
 * @return Pointer to created node, NULL on failure
 */
static node_t *handle_o_creat(const char *path_p, uint16_t perm) {
    char parent_path[LFS_CFG_MAX_PATH_LEN];
    char child_name[sizeof(uint64_t) + 1];

    if (split_path(path_p, parent_path, child_name) != LFS_OK) {
        return NULL;
    }

    node_t *parent_p = resolve_path(parent_path);
    if (parent_p == NULL || !is_dir(parent_p->perm)) {
        return NULL;
    }

    /* Check write permission on parent */
    if (!check_permission(parent_p, PERM_USER_W)) {
        return NULL;
    }

    /* Create new file node */
    node_t *node_p = alloc_node();
    if (node_p == NULL) {
        return NULL;
    }

    node_p->name = name_to_u64(child_name);
    node_p->perm = set_file_type(perm);
    node_p->uid = get_fs_current_uid();
    node_p->gid = get_fs_current_gid();
    node_p->size = (uint32_t)0;
    node_p->data.file.first_block_p = NULL;

    timestamp_t now = get_current_time();
    node_p->atime = now;
    node_p->mtime = now;
    node_p->ctime = now;

    if (add_child(parent_p, node_p) != LFS_OK) {
        free_node(node_p);
        return NULL;
    }

    return node_p;
}

/**
 * Handle O_TRUNC flag in open()
 * @param node_p Node to truncate
 */
static void handle_o_trunc(node_t *node_p) {
    if (node_p == NULL || !is_file(node_p->perm)) {
        return;
    }

    /* Free all blocks */
    file_block_t *block_p = node_p->data.file.first_block_p;
    while (block_p != NULL) {
        file_block_t *next_p = block_p->next_p;
        free_block(block_p);
        block_p = next_p;
    }
    node_p->data.file.first_block_p = NULL;
    node_p->size = (uint32_t)0;
    update_mtime(node_p);
}

/**
 * Handle O_APPEND flag in open()
 * @param fd File descriptor
 * @param node_p Node being opened
 */
static void handle_o_append(int32_t fd, node_t *node_p) {
    if (node_p != NULL) {
        fd_table[fd].offset = node_p->size;
    }
}

/**
 * Copy a file node
 * @param src_p Source file node
 * @param dest_parent_p Destination parent directory
 * @param dest_name_p Destination name
 * @return LFS_OK on success, error code on failure
 */
static lfs_status_e copy_file(node_t *src_p, node_t *dest_parent_p, const char *dest_name_p) {
    /* Create new file */
    node_t *dest_p = alloc_node();
    if (dest_p == NULL) {
        return LFS_ERR_NO_MEMORY;
    }

    dest_p->name = name_to_u64(dest_name_p);
    dest_p->perm = src_p->perm;
    dest_p->uid = get_fs_current_uid();
    dest_p->gid = get_fs_current_gid();
    dest_p->size = src_p->size;
    dest_p->data.file.first_block_p = NULL;

    timestamp_t now = get_current_time();
    dest_p->atime = now;
    dest_p->mtime = now;
    dest_p->ctime = now;

    /* Copy file data */
    file_block_t *src_block_p = src_p->data.file.first_block_p;
    file_block_t **dest_block_pp = &dest_p->data.file.first_block_p;

    while (src_block_p != NULL) {
        *dest_block_pp = alloc_block();
        if (*dest_block_pp == NULL) {
            free_node(dest_p);
            return LFS_ERR_NO_MEMORY;
        }

        memcpy((*dest_block_pp)->data, src_block_p->data, (uint32_t)LFS_CFG_BLOCK_SIZE);
        dest_block_pp = &(*dest_block_pp)->next_p;
        src_block_p = src_block_p->next_p;
    }

    if (add_child(dest_parent_p, dest_p) != LFS_OK) {
        free_node(dest_p);
        return LFS_ERR_ALREADY_EXISTS;
    }

    return LFS_OK;
}

/**
 * Copy a directory node (forward declaration for copy_node)
 */
static lfs_status_e copy_dir(node_t *src_p, node_t *dest_parent_p, const char *dest_name_p);

/**
 * Copy a node (file or directory)
 * @param src_p Source node
 * @param dest_parent_p Destination parent directory
 * @param dest_name_p Destination name
 * @return LFS_OK on success, error code on failure
 */
static lfs_status_e copy_node(node_t *src_p, node_t *dest_parent_p, const char *dest_name_p) {
    if (is_dir(src_p->perm)) {
        return copy_dir(src_p, dest_parent_p, dest_name_p);
    } else {
        return copy_file(src_p, dest_parent_p, dest_name_p);
    }
}

/**
 * Copy a directory node
 * @param src_p Source directory node
 * @param dest_parent_p Destination parent directory
 * @param dest_name_p Destination name
 * @return LFS_OK on success, error code on failure
 */
static lfs_status_e copy_dir(node_t *src_p, node_t *dest_parent_p, const char *dest_name_p) {
    /* Create new directory */
    node_t *dest_p = alloc_node();
    if (dest_p == NULL) {
        return LFS_ERR_NO_MEMORY;
    }

    dest_p->name = name_to_u64(dest_name_p);
    dest_p->perm = src_p->perm;
    dest_p->uid = get_fs_current_uid();
    dest_p->gid = get_fs_current_gid();
    dest_p->size = (uint32_t)0;
    dest_p->data.dir.first_subdir_p = NULL;
    dest_p->data.dir.first_file_p = NULL;

    timestamp_t now = get_current_time();
    dest_p->atime = now;
    dest_p->mtime = now;
    dest_p->ctime = now;

    if (add_child(dest_parent_p, dest_p) != LFS_OK) {
        free_node(dest_p);
        return LFS_ERR_ALREADY_EXISTS;
    }

    /* Recursively copy subdirectories */
    node_t *child_p = src_p->data.dir.first_subdir_p;
    while (child_p != NULL) {
        char child_name[sizeof(uint64_t) + 1];
        u64_to_name(child_p->name, child_name, sizeof(child_name));

        if (copy_node(child_p, dest_p, child_name) != LFS_OK) {
            return LFS_ERR_NO_MEMORY;
        }

        child_p = child_p->next_sibling_p;
    }

    /* Recursively copy files */
    child_p = src_p->data.dir.first_file_p;
    while (child_p != NULL) {
        char child_name[sizeof(uint64_t) + 1];
        u64_to_name(child_p->name, child_name, sizeof(child_name));

        if (copy_node(child_p, dest_p, child_name) != LFS_OK) {
            return LFS_ERR_NO_MEMORY;
        }

        child_p = child_p->next_sibling_p;
    }

    return LFS_OK;
}

/**
 * Remove node recursively (iterative implementation using stack)
 * @param node_p Node to remove
 * @return LFS_OK on success, error code on failure
 */
static lfs_status_e rm_recursive(node_t *node_p) {
    #define RM_STACK_SIZE 64
    rm_stack_entry_t stack[RM_STACK_SIZE];
    uint32_t stack_top = (uint32_t)0;

    /* Push initial node */
    stack[stack_top].node_p = node_p;
    stack[stack_top].state = (uint8_t)0;
    stack_top++;

    while (stack_top > (uint32_t)0) {
        stack_top--;
        rm_stack_entry_t entry = stack[stack_top];

        if (entry.state == (uint8_t)0) {
            /* Initial state: process directories */
            if (is_dir(entry.node_p->perm)) {
                /* Push back for cleanup later */
                stack[stack_top].node_p = entry.node_p;
                stack[stack_top].state = (uint8_t)1;
                stack_top++;

                /* Push subdirectories */
                node_t *child_p = entry.node_p->data.dir.first_subdir_p;
                while (child_p != NULL && stack_top < (uint32_t)RM_STACK_SIZE) {
                    stack[stack_top].node_p = child_p;
                    stack[stack_top].state = (uint8_t)0;
                    stack_top++;
                    child_p = child_p->next_sibling_p;
                }
            } else {
                /* File: push for cleanup */
                stack[stack_top].node_p = entry.node_p;
                stack[stack_top].state = (uint8_t)3;
                stack_top++;
            }
        } else if (entry.state == (uint8_t)1) {
            /* Process files in directory */
            stack[stack_top].node_p = entry.node_p;
            stack[stack_top].state = (uint8_t)2;
            stack_top++;

            /* Push files */
            node_t *child_p = entry.node_p->data.dir.first_file_p;
            while (child_p != NULL && stack_top < (uint32_t)RM_STACK_SIZE) {
                stack[stack_top].node_p = child_p;
                stack[stack_top].state = (uint8_t)0;
                stack_top++;
                child_p = child_p->next_sibling_p;
            }
        } else if (entry.state == (uint8_t)2) {
            /* Cleanup directory */
            stack[stack_top].node_p = entry.node_p;
            stack[stack_top].state = (uint8_t)3;
            stack_top++;
        } else if (entry.state == (uint8_t)3) {
            /* Final cleanup: remove from parent and free */
            if (entry.node_p->parent_p != NULL) {
                remove_child(entry.node_p->parent_p, entry.node_p);
            }
            free_node(entry.node_p);
        }
    }

    return LFS_OK;
    #undef RM_STACK_SIZE
}

/* ========== Public API Functions ========== */

/**
 * Initialize the file system
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e init_fs(void) {
    /* Initialize memory pools */
    init_memory_pools();

    /* Initialize file descriptor table */
    for (uint32_t i = (uint32_t)0; i < (uint32_t)LFS_CFG_MAX_OPEN_FILES; i++) {
        fd_table[i].in_use = (uint16_t)0;
        fd_table[i].node_p = NULL;
        fd_table[i].offset = (uint32_t)0;
        fd_table[i].flags = (uint16_t)0;
    }

    /* Initialize user table */
    for (uint32_t i = (uint32_t)0; i < (uint32_t)LFS_CFG_MAX_USERS; i++) {
        user_table[i].in_use = (uint16_t)0;
    }

    /* Add root user */
    user_table[0].uid = (uint8_t)0;
    user_table[0].gid = (uint8_t)0;
    user_table[0].in_use = (uint16_t)1;

    /* Set current user to root */
    set_fs_current_uid((uint8_t)0);
    set_fs_current_gid((uint8_t)0);

    /* Create root directory */
    node_t *root_p = alloc_node();
    if (root_p == NULL) {
        return LFS_ERR_NO_MEMORY;
    }

    root_p->name = name_to_u64("/");
    root_p->perm = set_dir_type(PERM_755);
    root_p->uid = (uint8_t)0;
    root_p->gid = (uint8_t)0;
    root_p->size = (uint32_t)0;
    root_p->parent_p = NULL;
    root_p->next_sibling_p = NULL;
    root_p->data.dir.first_subdir_p = NULL;
    root_p->data.dir.first_file_p = NULL;

    timestamp_t now = get_current_time();
    root_p->atime = now;
    root_p->mtime = now;
    root_p->ctime = now;

    /* Set root and cwd */
    set_fs_root(root_p);
    set_fs_cwd(root_p);

    return LFS_OK;
}

/**
 * Open a file or directory
 * @param path_p Path to file/directory
 * @param flags Open flags
 * @param perm Permissions if creating new file
 * @return File descriptor on success, negative error code on failure
 */
int32_t open(const char *path_p, uint16_t flags, uint16_t perm) {
    node_t *node_p = resolve_path(path_p);

    /* Handle O_CREAT */
    if (node_p == NULL && ((flags & O_CREAT) != (uint16_t)0)) {
        node_p = handle_o_creat(path_p, perm);
        if (node_p == NULL) {
            return (int32_t)LFS_ERR_NOT_FOUND;
        }
    } else if (node_p == NULL) {
        return (int32_t)LFS_ERR_NOT_FOUND;
    }

    /* Check permissions */
    if (((flags & O_RDONLY) != (uint16_t)0) || ((flags & O_RDWR) != (uint16_t)0)) {
        if (!check_permission(node_p, PERM_USER_R)) {
            return (int32_t)LFS_ERR_PERMISSION;
        }
    }
    if (((flags & O_WRONLY) != (uint16_t)0) || ((flags & O_RDWR) != (uint16_t)0)) {
        if (!check_permission(node_p, PERM_USER_W)) {
            return (int32_t)LFS_ERR_PERMISSION;
        }
    }

    /* Allocate file descriptor */
    int32_t fd = alloc_fd();
    if (fd < (int32_t)0) {
        return (int32_t)LFS_ERR_NO_MEMORY;
    }

    fd_table[fd].node_p = node_p;
    fd_table[fd].flags = flags;

    /* Handle O_TRUNC */
    if (((flags & O_TRUNC) != (uint16_t)0) && is_file(node_p->perm)) {
        handle_o_trunc(node_p);
    }

    /* Handle O_APPEND */
    if ((flags & O_APPEND) != (uint16_t)0) {
        handle_o_append(fd, node_p);
    } else {
        fd_table[fd].offset = (uint32_t)0;
    }

    /* Update timestamps based on open mode */
    if (((flags & O_WRONLY) != (uint16_t)0) || ((flags & O_RDWR) != (uint16_t)0)) {
        /* Open file for writing: update atime + mtime + ctime */
        update_atime(node_p);
        update_mtime(node_p);
    } else {
        /* Open file for reading: update atime only */
        update_atime(node_p);
    }

    return fd;
}

/**
 * Close a file or directory
 * @param fd File descriptor
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e close(int32_t fd) {
    if (fd < (int32_t)0 || fd >= (int32_t)LFS_CFG_MAX_OPEN_FILES || fd_table[fd].in_use == (uint16_t)0) {
        return LFS_ERR_NOT_FOUND;
    }

    free_fd(fd);
    return LFS_OK;
}

/**
 * Read data from a file
 * @param fd File descriptor
 * @param buf_p Buffer to read into
 * @param count Number of bytes to read
 * @return Number of bytes read, negative error code on failure
 */
int32_t read(int32_t fd, void *buf_p, uint32_t count) {
    if (fd < (int32_t)0 || fd >= (int32_t)LFS_CFG_MAX_OPEN_FILES || fd_table[fd].in_use == (uint16_t)0) {
        return (int32_t)LFS_ERR_NOT_FOUND;
    }

    node_t *node_p = fd_table[fd].node_p;
    if (node_p == NULL || is_dir(node_p->perm)) {
        return (int32_t)LFS_ERR_INVALID_TYPE;
    }

    /* Check read permission */
    if (!check_permission(node_p, PERM_USER_R)) {
        return (int32_t)LFS_ERR_PERMISSION;
    }

    uint32_t offset = fd_table[fd].offset;
    uint8_t *dest_p = (uint8_t *)buf_p;
    uint32_t bytes_read = (uint32_t)0;

    /* Read from chained blocks */
    file_block_t *block_p = node_p->data.file.first_block_p;
    uint32_t block_index = (uint32_t)0;

    /* Skip to starting block */
    while (block_p != NULL && offset >= (block_index + (uint32_t)1) * (uint32_t)LFS_CFG_BLOCK_SIZE) {
        block_p = block_p->next_p;
        block_index++;
    }

    /* Read data */
    while (block_p != NULL && bytes_read < count && offset < node_p->size) {
        uint32_t block_offset = offset % (uint32_t)LFS_CFG_BLOCK_SIZE;
        uint32_t bytes_in_block = (uint32_t)LFS_CFG_BLOCK_SIZE - block_offset;
        uint32_t bytes_to_read = count - bytes_read;

        if (bytes_to_read > bytes_in_block) {
            bytes_to_read = bytes_in_block;
        }
        if (offset + bytes_to_read > node_p->size) {
            bytes_to_read = node_p->size - offset;
        }

        memcpy(dest_p + bytes_read, block_p->data + block_offset, bytes_to_read);
        bytes_read += bytes_to_read;
        offset += bytes_to_read;

        block_p = block_p->next_p;
    }

    fd_table[fd].offset = offset;
    update_atime(node_p);

    return (int32_t)bytes_read;
}

/**
 * Write data to a file
 * @param fd File descriptor
 * @param buf_p Buffer to write from
 * @param count Number of bytes to write
 * @return Number of bytes written, negative error code on failure
 */
int32_t write(int32_t fd, const void *buf_p, uint32_t count) {
    if (fd < (int32_t)0 || fd >= (int32_t)LFS_CFG_MAX_OPEN_FILES || fd_table[fd].in_use == (uint16_t)0) {
        return (int32_t)LFS_ERR_NOT_FOUND;
    }

    node_t *node_p = fd_table[fd].node_p;
    if (node_p == NULL || is_dir(node_p->perm)) {
        return (int32_t)LFS_ERR_INVALID_TYPE;
    }

    /* Check write permission */
    if (!check_permission(node_p, PERM_USER_W)) {
        return (int32_t)LFS_ERR_PERMISSION;
    }

    uint32_t offset = fd_table[fd].offset;
    const uint8_t *src_p = (const uint8_t *)buf_p;
    uint32_t bytes_written = (uint32_t)0;

    /* Navigate to starting block */
    file_block_t **block_pp = &node_p->data.file.first_block_p;
    uint32_t block_index = (uint32_t)0;

    /* Find or create blocks as needed */
    while (bytes_written < count) {
        uint32_t target_block = offset / (uint32_t)LFS_CFG_BLOCK_SIZE;

        /* Navigate to target block, creating if necessary */
        while (block_index < target_block) {
            if (*block_pp == NULL) {
                *block_pp = alloc_block();
                if (*block_pp == NULL) {
                    break;  /* Out of memory */
                }
            }
            block_pp = &(*block_pp)->next_p;
            block_index++;
        }

        /* Ensure current block exists */
        if (*block_pp == NULL) {
            *block_pp = alloc_block();
            if (*block_pp == NULL) {
                break;  /* Out of memory */
            }
        }

        /* Write to current block */
        uint32_t block_offset = offset % (uint32_t)LFS_CFG_BLOCK_SIZE;
        uint32_t bytes_in_block = (uint32_t)LFS_CFG_BLOCK_SIZE - block_offset;
        uint32_t bytes_to_write = count - bytes_written;

        if (bytes_to_write > bytes_in_block) {
            bytes_to_write = bytes_in_block;
        }

        memcpy((*block_pp)->data + block_offset, src_p + bytes_written, bytes_to_write);
        bytes_written += bytes_to_write;
        offset += bytes_to_write;

        block_pp = &(*block_pp)->next_p;
        block_index++;
    }

    /* Update file size if we wrote past end */
    if (offset > node_p->size) {
        node_p->size = offset;
    }

    fd_table[fd].offset = offset;
    update_atime(node_p);
    update_mtime(node_p);

    return (int32_t)bytes_written;
}

/**
 * Move file position
 * @param fd File descriptor
 * @param offset Offset to seek to
 * @param whence LFS_SEEK_SET, LFS_SEEK_CUR, or LFS_SEEK_END
 * @return New file position, negative error code on failure
 */
int32_t seek(int32_t fd, int32_t offset, seek_whence_e whence) {
    if (fd < (int32_t)0 || fd >= (int32_t)LFS_CFG_MAX_OPEN_FILES || fd_table[fd].in_use == (uint16_t)0) {
        return (int32_t)LFS_ERR_NOT_FOUND;
    }

    node_t *node_p = fd_table[fd].node_p;
    if (node_p == NULL) {
        return (int32_t)LFS_ERR_NULL_PTR;
    }

    int32_t new_offset;

    switch (whence) {
        case LFS_SEEK_SET:
            new_offset = offset;
            break;
        case LFS_SEEK_CUR:
            new_offset = (int32_t)fd_table[fd].offset + offset;
            break;
        case LFS_SEEK_END:
            new_offset = (int32_t)node_p->size + offset;
            break;
        default:
            return (int32_t)LFS_ERR_NOT_FOUND;
    }

    /* Ensure non-negative offset */
    if (new_offset < (int32_t)0) {
        new_offset = (int32_t)0;
    }

    fd_table[fd].offset = (uint32_t)new_offset;
    return new_offset;
}

/**
 * Reset file pointer to beginning
 * @param fd File descriptor
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e lfs_rewind(int32_t fd) {
    if (fd < (int32_t)0 || fd >= (int32_t)LFS_CFG_MAX_OPEN_FILES || fd_table[fd].in_use == (uint16_t)0) {
        return LFS_ERR_NOT_FOUND;
    }

    fd_table[fd].offset = (uint32_t)0;
    return LFS_OK;
}

/**
 * I/O control
 * @param fd File descriptor
 * @param request Request code
 * @param arg_p Argument
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e ioctl(int32_t fd, uint32_t request, void *arg_p) {
    #if LFS_CFG_THREAD_SAFE
    /* Handle lock control requests */
    if (request == (uint32_t)IOCTL_ENABLE_LOCK) {
        lfs_runtime_lock_enabled = (uint16_t)1;
        return LFS_OK;
    } else if (request == (uint32_t)IOCTL_DISABLE_LOCK) {
        lfs_runtime_lock_enabled = (uint16_t)0;
        return LFS_OK;
    }
    #endif

    /* Suppress unused parameter warnings */
    (void)fd;
    (void)request;
    (void)arg_p;

    return LFS_ERR_NOT_FOUND;
}

/**
 * Create a directory
 * @param path_p Directory path
 * @param perm Permissions for new directory
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e mkdir(const char *path_p, uint16_t perm) {
    char parent_path[LFS_CFG_MAX_PATH_LEN];
    char child_name[sizeof(uint64_t) + 1];

    if (split_path(path_p, parent_path, child_name) != LFS_OK) {
        return LFS_ERR_NOT_FOUND;
    }

    node_t *parent_p = resolve_path(parent_path);
    if (parent_p == NULL || !is_dir(parent_p->perm)) {
        return LFS_ERR_NOT_FOUND;
    }

    /* Check write permission on parent */
    if (!check_permission(parent_p, PERM_USER_W)) {
        return LFS_ERR_PERMISSION;
    }

    /* Check if already exists */
    uint64_t name = name_to_u64(child_name);
    if (find_child(parent_p, name) != NULL) {
        return LFS_ERR_ALREADY_EXISTS;
    }

    /* Create new directory */
    node_t *dir_p = alloc_node();
    if (dir_p == NULL) {
        return LFS_ERR_NO_MEMORY;
    }

    dir_p->name = name;
    dir_p->perm = set_dir_type(perm);
    dir_p->uid = get_fs_current_uid();
    dir_p->gid = get_fs_current_gid();
    dir_p->size = (uint32_t)0;
    dir_p->data.dir.first_subdir_p = NULL;
    dir_p->data.dir.first_file_p = NULL;

    timestamp_t now = get_current_time();
    dir_p->atime = now;
    dir_p->mtime = now;
    dir_p->ctime = now;

    if (add_child(parent_p, dir_p) != LFS_OK) {
        free_node(dir_p);
        return LFS_ERR_ALREADY_EXISTS;
    }

    return LFS_OK;
}

/**
 * Change current working directory
 * @param path_p Directory path
 * @return Pointer to new cwd node on success, NULL on failure
 */
node_t *chdir(const char *path_p) {
    node_t *dir_p = resolve_path(path_p);
    if (dir_p == NULL || !is_dir(dir_p->perm)) {
        return NULL;
    }

    /* Check execute permission */
    if (!check_permission(dir_p, PERM_USER_X)) {
        return NULL;
    }

    set_fs_cwd(dir_p);
    update_atime(dir_p);

    return dir_p;
}

/**
 * Get current working directory
 * @return Pointer to current working directory node
 */
node_t *getcwd(void) {
    return get_fs_cwd();
}

/**
 * Copy file or directory
 * @param src_p Source path
 * @param dest_p Destination path
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e copy(const char *src_p, const char *dest_p) {
    node_t *src_node_p = resolve_path(src_p);
    if (src_node_p == NULL) {
        return LFS_ERR_NOT_FOUND;
    }

    /* Check read permission on source */
    if (!check_permission(src_node_p, PERM_USER_R)) {
        return LFS_ERR_PERMISSION;
    }

    char parent_path[LFS_CFG_MAX_PATH_LEN];
    char child_name[sizeof(uint64_t) + 1];

    if (split_path(dest_p, parent_path, child_name) != LFS_OK) {
        return LFS_ERR_NOT_FOUND;
    }

    node_t *dest_parent_p = resolve_path(parent_path);
    if (dest_parent_p == NULL || !is_dir(dest_parent_p->perm)) {
        return LFS_ERR_NOT_FOUND;
    }

    /* Check write permission on destination parent */
    if (!check_permission(dest_parent_p, PERM_USER_W)) {
        return LFS_ERR_PERMISSION;
    }

    /* Update source ctime per spec */
    update_ctime(src_node_p);

    return copy_node(src_node_p, dest_parent_p, child_name);
}

/**
 * Move/rename file or directory
 * @param src_p Source path
 * @param dest_p Destination path
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e move(const char *src_p, const char *dest_p) {
    /* Copy then remove */
    lfs_status_e result = copy(src_p, dest_p);
    if (result != LFS_OK) {
        return result;
    }

    result = rm(src_p);
    if (result != LFS_OK) {
        return result;
    }

    return LFS_OK;
}

/**
 * Remove file or directory
 * @param path_p Path to remove
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e rm(const char *path_p) {
    node_t *node_p = resolve_path(path_p);
    if (node_p == NULL) {
        return LFS_ERR_NOT_FOUND;
    }

    if (node_p == get_fs_root()) {
        return LFS_ERR_PERMISSION;
    }

    /* Check write permission on parent */
    if (node_p->parent_p != NULL && !check_permission(node_p->parent_p, PERM_USER_W)) {
        return LFS_ERR_PERMISSION;
    }

    return rm_recursive(node_p);
}

/**
 * Rename file or directory
 * @param oldpath_p Old path
 * @param newpath_p New path
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e lfs_rename(const char *oldpath_p, const char *newpath_p) {
    node_t *node_p = resolve_path(oldpath_p);
    if (node_p == NULL) {
        return LFS_ERR_NOT_FOUND;
    }

    char parent_path[LFS_CFG_MAX_PATH_LEN];
    char new_name[sizeof(uint64_t) + 1];

    if (split_path(newpath_p, parent_path, new_name) != LFS_OK) {
        return LFS_ERR_NOT_FOUND;
    }

    node_t *new_parent_p = resolve_path(parent_path);
    if (new_parent_p == NULL || !is_dir(new_parent_p->perm)) {
        return LFS_ERR_NOT_FOUND;
    }

    /* Check permissions */
    if (node_p->parent_p != NULL && !check_permission(node_p->parent_p, PERM_USER_W)) {
        return LFS_ERR_PERMISSION;
    }
    if (!check_permission(new_parent_p, PERM_USER_W)) {
        return LFS_ERR_PERMISSION;
    }

    /* Remove from old parent */
    if (node_p->parent_p != NULL) {
        remove_child(node_p->parent_p, node_p);
    }

    /* Update name */
    node_p->name = name_to_u64(new_name);
    update_ctime(node_p);

    /* Add to new parent */
    return add_child(new_parent_p, node_p);
}

/**
 * Get file/directory metadata
 * @param path_p Path to file/directory
 * @param statbuf_p Buffer to store metadata
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e stat(const char *path_p, stat_t *statbuf_p) {
    if (statbuf_p == NULL) {
        return LFS_ERR_NULL_PTR;
    }

    node_t *node_p = resolve_path(path_p);
    if (node_p == NULL) {
        return LFS_ERR_NOT_FOUND;
    }

    statbuf_p->name = node_p->name;
    statbuf_p->perm = node_p->perm;
    statbuf_p->uid = node_p->uid;
    statbuf_p->gid = node_p->gid;
    statbuf_p->size = node_p->size;
    statbuf_p->atime = node_p->atime;
    statbuf_p->mtime = node_p->mtime;
    statbuf_p->ctime = node_p->ctime;

    update_atime(node_p);

    return LFS_OK;
}

/**
 * Truncate file to specified size
 * @param path_p Path to file
 * @param length New file size
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e truncate(const char *path_p, uint32_t length) {
    node_t *node_p = resolve_path(path_p);
    if (node_p == NULL || is_dir(node_p->perm)) {
        return LFS_ERR_NOT_FOUND;
    }

    /* Check write permission */
    if (!check_permission(node_p, PERM_USER_W)) {
        return LFS_ERR_PERMISSION;
    }

    if (length < node_p->size) {
        /* Shrink file - free blocks beyond new size */
        uint32_t blocks_needed = (length + (uint32_t)LFS_CFG_BLOCK_SIZE - (uint32_t)1) / (uint32_t)LFS_CFG_BLOCK_SIZE;
        file_block_t *block_p = node_p->data.file.first_block_p;
        file_block_t *prev_p = NULL;

        for (uint32_t i = (uint32_t)0; i < blocks_needed && block_p != NULL; i++) {
            prev_p = block_p;
            block_p = block_p->next_p;
        }

        /* Free remaining blocks */
        if (prev_p != NULL) {
            prev_p->next_p = NULL;
        } else {
            node_p->data.file.first_block_p = NULL;
        }

        while (block_p != NULL) {
            file_block_t *next_p = block_p->next_p;
            free_block(block_p);
            block_p = next_p;
        }
    } else if (length > node_p->size) {
        /* Expand file - allocate new blocks */
        uint32_t blocks_needed = (length + (uint32_t)LFS_CFG_BLOCK_SIZE - (uint32_t)1) / (uint32_t)LFS_CFG_BLOCK_SIZE;
        file_block_t **block_pp = &node_p->data.file.first_block_p;

        for (uint32_t i = (uint32_t)0; i < blocks_needed; i++) {
            if (*block_pp == NULL) {
                *block_pp = alloc_block();
                if (*block_pp == NULL) {
                    return LFS_ERR_NO_MEMORY;
                }
            }
            block_pp = &(*block_pp)->next_p;
        }
    }

    node_p->size = length;
    update_mtime(node_p);

    return LFS_OK;
}

/**
 * Change file/directory permissions
 * @param path_p Path to file/directory
 * @param perm New permissions
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e chmod(const char *path_p, uint16_t perm) {
    node_t *node_p = resolve_path(path_p);
    if (node_p == NULL) {
        return LFS_ERR_NOT_FOUND;
    }

    /* Only owner or root can change permissions */
    uint8_t current_uid = get_fs_current_uid();
    if (current_uid != (uint8_t)0 && current_uid != node_p->uid) {
        return LFS_ERR_PERMISSION;
    }

    /* Preserve type bit */
    uint16_t type_bit = node_p->perm & PERM_TYPE_MASK;
    node_p->perm = (perm & (uint16_t)~PERM_TYPE_MASK) | type_bit;
    update_ctime(node_p);

    return LFS_OK;
}

/**
 * Change file/directory ownership
 * @param path_p Path to file/directory
 * @param uid New owner UID
 * @param gid New owner GID
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e chown(const char *path_p, uint8_t uid, uint8_t gid) {
    node_t *node_p = resolve_path(path_p);
    if (node_p == NULL) {
        return LFS_ERR_NOT_FOUND;
    }

    /* Only root can change ownership */
    if (get_fs_current_uid() != (uint8_t)0) {
        return LFS_ERR_PERMISSION;
    }

    node_p->uid = uid;
    node_p->gid = gid;
    update_ctime(node_p);

    return LFS_OK;
}

/**
 * Switch active user
 * @param uid User ID
 * @param gid Group ID
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e chusr(uint8_t uid, uint8_t gid) {
    /* Check if user exists */
    if (user_table[uid].in_use == (uint16_t)0) {
        return LFS_ERR_NOT_FOUND;
    }

    set_fs_current_uid(uid);
    set_fs_current_gid(gid);

    return LFS_OK;
}

/**
 * Add a user to the system
 * @param uid User ID
 * @param gid Group ID
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e addusr(uint8_t uid, uint8_t gid) {
    /* Only root can add users */
    if (get_fs_current_uid() != (uint8_t)0) {
        return LFS_ERR_PERMISSION;
    }

    if (user_table[uid].in_use != (uint16_t)0) {
        return LFS_ERR_ALREADY_EXISTS;
    }

    user_table[uid].uid = uid;
    user_table[uid].gid = gid;
    user_table[uid].in_use = (uint16_t)1;

    return LFS_OK;
}

/**
 * Delete a user from the system
 * @param uid User ID
 * @return LFS_OK on success, error code on failure
 */
lfs_status_e delusr(uint8_t uid) {
    /* Only root can delete users */
    if (get_fs_current_uid() != (uint8_t)0) {
        return LFS_ERR_PERMISSION;
    }

    if (uid == (uint8_t)0) {
        return LFS_ERR_PERMISSION;
    }

    if (user_table[uid].in_use == (uint16_t)0) {
        return LFS_ERR_NOT_FOUND;
    }

    user_table[uid].in_use = (uint16_t)0;

    return LFS_OK;
}
