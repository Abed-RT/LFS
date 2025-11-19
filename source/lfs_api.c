/**
 * @file lfs_api.c
 * @brief POSIX-like file system API implementation
 */

#include "lfs_api.h"
#include "fs_node.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ========== File Descriptor Table ========== */
static file_descriptor_t fd_table[MAX_OPEN_FILES];

/* ========== User Table ========== */
static user_entry_t user_table[MAX_USERS];

/* ========== Forward Declarations ========== */
void init_memory_pools(void);
static void update_atime(node_t *node);
static void update_mtime(node_t *node);
static void update_ctime(node_t *node);

/* ========== Initialization ========== */

int init_fs(void) {
    /* Initialize memory pools */
    init_memory_pools();

    /* Initialize file descriptor table */
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        fd_table[i].in_use = false;
        fd_table[i].node = NULL;
        fd_table[i].offset = 0;
        fd_table[i].flags = 0;
    }

    /* Initialize user table */
    for (int i = 0; i < MAX_USERS; i++) {
        user_table[i].in_use = false;
    }

    /* Add root user */
    user_table[0].uid = 0;
    user_table[0].gid = 0;
    user_table[0].in_use = true;

    /* Set current user to root */
    fs_current_uid = 0;
    fs_current_gid = 0;

    /* Create root directory */
    fs_root = alloc_node();
    if (fs_root == NULL) {
        return -1;
    }

    fs_root->name = name_to_u64("/");
    fs_root->perm = SET_DIR_TYPE(PERM_755);
    fs_root->uid = 0;
    fs_root->gid = 0;
    fs_root->size = 0;
    fs_root->parent = NULL;
    fs_root->next_sibling = NULL;
    fs_root->data.dir.first_subdir = NULL;
    fs_root->data.dir.first_file = NULL;

    timestamp_t now = get_current_time();
    fs_root->atime = now;
    fs_root->mtime = now;
    fs_root->ctime = now;

    /* Set current working directory to root */
    fs_cwd = fs_root;

    return 0;
}

/* ========== Timestamp Update Helpers ========== */

static void update_atime(node_t *node) {
    if (node) {
        node->atime = get_current_time();
    }
}

static void update_mtime(node_t *node) {
    if (node) {
        timestamp_t now = get_current_time();
        node->mtime = now;
        node->ctime = now;
    }
}

static void update_ctime(node_t *node) {
    if (node) {
        node->ctime = get_current_time();
    }
}

/* ========== Path Resolution ========== */

node_t *resolve_path(const char *path) {
    if (path == NULL || path[0] == '\0') {
        return NULL;
    }

    node_t *current;

    /* Start from root or cwd */
    if (path[0] == '/') {
        current = fs_root;
        path++;  /* Skip leading '/' */
    } else {
        current = fs_cwd;
    }

    /* Handle root or empty path */
    if (*path == '\0') {
        return current;
    }

    /* Tokenize and traverse path */
    char path_copy[256];
    strncpy(path_copy, path, sizeof(path_copy) - 1);
    path_copy[sizeof(path_copy) - 1] = '\0';

    char *token = strtok(path_copy, "/");
    while (token != NULL) {
        if (strcmp(token, ".") == 0) {
            /* Current directory - no change */
        } else if (strcmp(token, "..") == 0) {
            /* Parent directory */
            if (current->parent != NULL) {
                current = current->parent;
            }
        } else {
            /* Find child */
            uint64_t name = name_to_u64(token);
            node_t *child = find_child(current, name);
            if (child == NULL) {
                return NULL;  /* Path not found */
            }
            current = child;
        }
        token = strtok(NULL, "/");
    }

    return current;
}

int split_path(const char *path, char *parent_path, char *child_name) {
    if (path == NULL || parent_path == NULL || child_name == NULL) {
        return -1;
    }

    /* Find last '/' */
    const char *last_slash = strrchr(path, '/');

    if (last_slash == NULL) {
        /* No slash - relative path in current directory */
        strcpy(parent_path, ".");
        strncpy(child_name, path, MAX_NAME_LEN);
        child_name[MAX_NAME_LEN] = '\0';
    } else if (last_slash == path) {
        /* Root directory */
        strcpy(parent_path, "/");
        strncpy(child_name, last_slash + 1, MAX_NAME_LEN);
        child_name[MAX_NAME_LEN] = '\0';
    } else {
        /* Copy parent path */
        size_t parent_len = last_slash - path;
        if (parent_len >= 256) parent_len = 255;
        strncpy(parent_path, path, parent_len);
        parent_path[parent_len] = '\0';

        /* Copy child name */
        strncpy(child_name, last_slash + 1, MAX_NAME_LEN);
        child_name[MAX_NAME_LEN] = '\0';
    }

    return 0;
}

/* ========== File Descriptor Management ========== */

static int alloc_fd(void) {
    for (int i = 0; i < MAX_OPEN_FILES; i++) {
        if (!fd_table[i].in_use) {
            fd_table[i].in_use = true;
            return i;
        }
    }
    return -1;  /* No free file descriptors */
}

static void free_fd(int fd) {
    if (fd >= 0 && fd < MAX_OPEN_FILES) {
        fd_table[fd].in_use = false;
        fd_table[fd].node = NULL;
        fd_table[fd].offset = 0;
        fd_table[fd].flags = 0;
    }
}

/* ========== File Operations ========== */

int open(const char *path, int flags, uint16_t perm) {
    node_t *node = resolve_path(path);

    /* Handle O_CREAT */
    if (node == NULL && (flags & O_CREAT)) {
        /* Create new file */
        char parent_path[256];
        char child_name[MAX_NAME_LEN + 1];

        if (split_path(path, parent_path, child_name) != 0) {
            return -1;
        }

        node_t *parent = resolve_path(parent_path);
        if (parent == NULL || !IS_DIR(parent->perm)) {
            return -1;
        }

        /* Check write permission on parent */
        if (!check_permission(parent, PERM_USER_W)) {
            return -1;
        }

        /* Create new file node */
        node = alloc_node();
        if (node == NULL) {
            return -1;
        }

        node->name = name_to_u64(child_name);
        node->perm = SET_FILE_TYPE(perm);
        node->uid = fs_current_uid;
        node->gid = fs_current_gid;
        node->size = 0;
        node->data.file.first_block = NULL;

        timestamp_t now = get_current_time();
        node->atime = now;
        node->mtime = now;
        node->ctime = now;

        if (add_child(parent, node, true) != 0) {  /* true = new creation */
            free_node(node);
            return -1;
        }
    } else if (node == NULL) {
        return -1;  /* File not found */
    }

    /* Check permissions */
    if (flags & O_RDONLY || flags & O_RDWR) {
        if (!check_permission(node, PERM_USER_R)) {
            return -1;
        }
    }
    if (flags & O_WRONLY || flags & O_RDWR) {
        if (!check_permission(node, PERM_USER_W)) {
            return -1;
        }
    }

    /* Allocate file descriptor */
    int fd = alloc_fd();
    if (fd < 0) {
        return -1;
    }

    fd_table[fd].node = node;
    fd_table[fd].flags = flags;

    /* Handle O_TRUNC */
    if ((flags & O_TRUNC) && IS_FILE(node->perm)) {
        /* Free all blocks */
        file_block_t *block = node->data.file.first_block;
        while (block != NULL) {
            file_block_t *next = block->next;
            free_block(block);
            block = next;
        }
        node->data.file.first_block = NULL;
        node->size = 0;
        update_mtime(node);
    }

    /* Handle O_APPEND */
    if (flags & O_APPEND) {
        fd_table[fd].offset = node->size;
    } else {
        fd_table[fd].offset = 0;
    }

    /* Update timestamps based on open mode */
    if (flags & O_WRONLY || flags & O_RDWR) {
        /* Open file for writing: update atime + mtime + ctime */
        update_atime(node);
        update_mtime(node);
    } else {
        /* Open file for reading: update atime only */
        update_atime(node);
    }

    return fd;
}

int close(int fd) {
    if (fd < 0 || fd >= MAX_OPEN_FILES || !fd_table[fd].in_use) {
        return -1;
    }

    free_fd(fd);
    return 0;
}

ssize_t read(int fd, void *buf, size_t count) {
    if (fd < 0 || fd >= MAX_OPEN_FILES || !fd_table[fd].in_use) {
        return -1;
    }

    node_t *node = fd_table[fd].node;
    if (node == NULL || IS_DIR(node->perm)) {
        return -1;  /* Cannot read directory */
    }

    /* Check read permission */
    if (!check_permission(node, PERM_USER_R)) {
        return -1;
    }

    uint32_t offset = fd_table[fd].offset;
    uint8_t *dest = (uint8_t *)buf;
    size_t bytes_read = 0;

    /* Read from chained blocks */
    file_block_t *block = node->data.file.first_block;
    uint32_t block_index = 0;

    /* Skip to starting block */
    while (block != NULL && offset >= (block_index + 1) * BLOCK_SIZE) {
        block = block->next;
        block_index++;
    }

    /* Read data */
    while (block != NULL && bytes_read < count && offset < node->size) {
        uint32_t block_offset = offset % BLOCK_SIZE;
        uint32_t bytes_in_block = BLOCK_SIZE - block_offset;
        uint32_t bytes_to_read = count - bytes_read;

        if (bytes_to_read > bytes_in_block) {
            bytes_to_read = bytes_in_block;
        }
        if (offset + bytes_to_read > node->size) {
            bytes_to_read = node->size - offset;
        }

        memcpy(dest + bytes_read, block->data + block_offset, bytes_to_read);
        bytes_read += bytes_to_read;
        offset += bytes_to_read;

        block = block->next;
    }

    fd_table[fd].offset = offset;
    update_atime(node);

    return bytes_read;
}

ssize_t write(int fd, const void *buf, size_t count) {
    if (fd < 0 || fd >= MAX_OPEN_FILES || !fd_table[fd].in_use) {
        return -1;
    }

    node_t *node = fd_table[fd].node;
    if (node == NULL || IS_DIR(node->perm)) {
        return -1;  /* Cannot write to directory */
    }

    /* Check write permission */
    if (!check_permission(node, PERM_USER_W)) {
        return -1;
    }

    uint32_t offset = fd_table[fd].offset;
    const uint8_t *src = (const uint8_t *)buf;
    size_t bytes_written = 0;

    /* Navigate to starting block */
    file_block_t **block_ptr = &node->data.file.first_block;
    uint32_t block_index = 0;

    /* Find or create blocks as needed */
    while (bytes_written < count) {
        uint32_t target_block = offset / BLOCK_SIZE;

        /* Navigate to target block, creating if necessary */
        while (block_index < target_block) {
            if (*block_ptr == NULL) {
                *block_ptr = alloc_block();
                if (*block_ptr == NULL) {
                    break;  /* Out of memory */
                }
            }
            block_ptr = &(*block_ptr)->next;
            block_index++;
        }

        /* Ensure current block exists */
        if (*block_ptr == NULL) {
            *block_ptr = alloc_block();
            if (*block_ptr == NULL) {
                break;  /* Out of memory */
            }
        }

        /* Write to current block */
        uint32_t block_offset = offset % BLOCK_SIZE;
        uint32_t bytes_in_block = BLOCK_SIZE - block_offset;
        uint32_t bytes_to_write = count - bytes_written;

        if (bytes_to_write > bytes_in_block) {
            bytes_to_write = bytes_in_block;
        }

        memcpy((*block_ptr)->data + block_offset, src + bytes_written, bytes_to_write);
        bytes_written += bytes_to_write;
        offset += bytes_to_write;

        block_ptr = &(*block_ptr)->next;
        block_index++;
    }

    /* Update file size if we wrote past end */
    if (offset > node->size) {
        node->size = offset;
    }

    fd_table[fd].offset = offset;
    update_atime(node);
    update_mtime(node);

    return bytes_written;
}

off_t seek(int fd, off_t offset, int whence) {
    if (fd < 0 || fd >= MAX_OPEN_FILES || !fd_table[fd].in_use) {
        return -1;
    }

    node_t *node = fd_table[fd].node;
    if (node == NULL) {
        return -1;
    }

    uint32_t new_offset;

    switch (whence) {
        case SEEK_SET:
            new_offset = offset;
            break;
        case SEEK_CUR:
            new_offset = fd_table[fd].offset + offset;
            break;
        case SEEK_END:
            new_offset = node->size + offset;
            break;
        default:
            return -1;
    }

    fd_table[fd].offset = new_offset;
    return new_offset;
}

int lfs_rewind(int fd) {
    if (fd < 0 || fd >= MAX_OPEN_FILES || !fd_table[fd].in_use) {
        return -1;
    }

    fd_table[fd].offset = 0;
    return 0;
}

int ioctl(int fd, unsigned long request, void *arg) {
    /* Hook for future implementation */
    (void)fd;
    (void)request;
    (void)arg;
    return -1;
}

/* ========== Directory Operations ========== */

int mkdir(const char *path, uint16_t perm) {
    char parent_path[256];
    char child_name[MAX_NAME_LEN + 1];

    if (split_path(path, parent_path, child_name) != 0) {
        return -1;
    }

    node_t *parent = resolve_path(parent_path);
    if (parent == NULL || !IS_DIR(parent->perm)) {
        return -1;
    }

    /* Check write permission on parent */
    if (!check_permission(parent, PERM_USER_W)) {
        return -1;
    }

    /* Check if already exists */
    uint64_t name = name_to_u64(child_name);
    if (find_child(parent, name) != NULL) {
        return -1;  /* Already exists */
    }

    /* Create new directory */
    node_t *dir = alloc_node();
    if (dir == NULL) {
        return -1;
    }

    dir->name = name;
    dir->perm = SET_DIR_TYPE(perm);
    dir->uid = fs_current_uid;
    dir->gid = fs_current_gid;
    dir->size = 0;
    dir->data.dir.first_subdir = NULL;
    dir->data.dir.first_file = NULL;

    timestamp_t now = get_current_time();
    dir->atime = now;
    dir->mtime = now;
    dir->ctime = now;

    if (add_child(parent, dir, true) != 0) {  /* true = new creation */
        free_node(dir);
        return -1;
    }

    return 0;
}

int chdir(const char *path) {
    node_t *dir = resolve_path(path);
    if (dir == NULL || !IS_DIR(dir->perm)) {
        return -1;
    }

    /* Check execute permission */
    if (!check_permission(dir, PERM_USER_X)) {
        return -1;
    }

    fs_cwd = dir;
    update_atime(dir);

    return 0;
}

char *getcwd(char *buf, size_t size) {
    if (buf == NULL || size == 0) {
        return NULL;
    }

    /* Build path from root to cwd */
    if (fs_cwd == fs_root) {
        if (size < 2) return NULL;
        strcpy(buf, "/");
        return buf;
    }

    /* Build path by traversing up to root */
    char temp[256];
    char result[256];
    result[0] = '\0';

    node_t *current = fs_cwd;
    while (current != fs_root && current != NULL) {
        char name_str[MAX_NAME_LEN + 1];
        u64_to_name(current->name, name_str, sizeof(name_str));

        snprintf(temp, sizeof(temp), "/%s%s", name_str, result);
        strcpy(result, temp);

        current = current->parent;
    }

    if (strlen(result) >= size) {
        return NULL;
    }

    strcpy(buf, result);
    return buf;
}

/* ========== File/Directory Manipulation ========== */

static int copy_node(node_t *src, node_t *dest_parent, const char *dest_name);

static int copy_file(node_t *src, node_t *dest_parent, const char *dest_name) {
    /* Create new file */
    node_t *dest = alloc_node();
    if (dest == NULL) {
        return -1;
    }

    dest->name = name_to_u64(dest_name);
    dest->perm = src->perm;
    dest->uid = fs_current_uid;
    dest->gid = fs_current_gid;
    dest->size = src->size;
    dest->data.file.first_block = NULL;

    timestamp_t now = get_current_time();
    dest->atime = now;
    dest->mtime = now;
    dest->ctime = now;

    /* Copy file data */
    file_block_t *src_block = src->data.file.first_block;
    file_block_t **dest_block_ptr = &dest->data.file.first_block;

    while (src_block != NULL) {
        *dest_block_ptr = alloc_block();
        if (*dest_block_ptr == NULL) {
            free_node(dest);
            return -1;
        }

        memcpy((*dest_block_ptr)->data, src_block->data, BLOCK_SIZE);
        dest_block_ptr = &(*dest_block_ptr)->next;
        src_block = src_block->next;
    }

    if (add_child(dest_parent, dest, false) != 0) {  /* false = copy, not creation */
        free_node(dest);
        return -1;
    }

    return 0;
}

static int copy_dir(node_t *src, node_t *dest_parent, const char *dest_name) {
    /* Create new directory */
    node_t *dest = alloc_node();
    if (dest == NULL) {
        return -1;
    }

    dest->name = name_to_u64(dest_name);
    dest->perm = src->perm;
    dest->uid = fs_current_uid;
    dest->gid = fs_current_gid;
    dest->size = 0;
    dest->data.dir.first_subdir = NULL;
    dest->data.dir.first_file = NULL;

    timestamp_t now = get_current_time();
    dest->atime = now;
    dest->mtime = now;
    dest->ctime = now;

    if (add_child(dest_parent, dest, false) != 0) {  /* false = copy, not creation */
        free_node(dest);
        return -1;
    }

    /* Recursively copy subdirectories */
    node_t *child = src->data.dir.first_subdir;
    while (child != NULL) {
        char child_name[MAX_NAME_LEN + 1];
        u64_to_name(child->name, child_name, sizeof(child_name));

        if (copy_node(child, dest, child_name) != 0) {
            return -1;
        }

        child = child->next_sibling;
    }

    /* Recursively copy files */
    child = src->data.dir.first_file;
    while (child != NULL) {
        char child_name[MAX_NAME_LEN + 1];
        u64_to_name(child->name, child_name, sizeof(child_name));

        if (copy_node(child, dest, child_name) != 0) {
            return -1;
        }

        child = child->next_sibling;
    }

    return 0;
}

static int copy_node(node_t *src, node_t *dest_parent, const char *dest_name) {
    if (IS_DIR(src->perm)) {
        return copy_dir(src, dest_parent, dest_name);
    } else {
        return copy_file(src, dest_parent, dest_name);
    }
}

int copy(const char *src_path, const char *dest_path) {
    node_t *src = resolve_path(src_path);
    if (src == NULL) {
        return -1;
    }

    /* Check read permission on source */
    if (!check_permission(src, PERM_USER_R)) {
        return -1;
    }

    char parent_path[256];
    char child_name[MAX_NAME_LEN + 1];

    if (split_path(dest_path, parent_path, child_name) != 0) {
        return -1;
    }

    node_t *dest_parent = resolve_path(parent_path);
    if (dest_parent == NULL || !IS_DIR(dest_parent->perm)) {
        return -1;
    }

    /* Check write permission on destination parent */
    if (!check_permission(dest_parent, PERM_USER_W)) {
        return -1;
    }

    /* Update source ctime per spec: "Copy file/directory" updates ctime */
    update_ctime(src);

    return copy_node(src, dest_parent, child_name);
}

int move(const char *src_path, const char *dest_path) {
    /* Copy then remove */
    if (copy(src_path, dest_path) != 0) {
        return -1;
    }

    if (rm(src_path) != 0) {
        return -1;
    }

    return 0;
}

static int rm_recursive(node_t *node) {
    if (IS_DIR(node->perm)) {
        /* Remove all subdirectories */
        while (node->data.dir.first_subdir != NULL) {
            node_t *child = node->data.dir.first_subdir;
            if (rm_recursive(child) != 0) {
                return -1;
            }
        }

        /* Remove all files */
        while (node->data.dir.first_file != NULL) {
            node_t *child = node->data.dir.first_file;
            if (rm_recursive(child) != 0) {
                return -1;
            }
        }
    }

    /* Remove from parent */
    if (node->parent != NULL) {
        remove_child(node->parent, node);
    }

    /* Free the node */
    free_node(node);

    return 0;
}

int rm(const char *path) {
    node_t *node = resolve_path(path);
    if (node == NULL) {
        return -1;
    }

    if (node == fs_root) {
        return -1;  /* Cannot remove root */
    }

    /* Check write permission on parent */
    if (node->parent != NULL && !check_permission(node->parent, PERM_USER_W)) {
        return -1;
    }

    return rm_recursive(node);
}

int rename(const char *oldpath, const char *newpath) {
    node_t *node = resolve_path(oldpath);
    if (node == NULL) {
        return -1;
    }

    char parent_path[256];
    char new_name[MAX_NAME_LEN + 1];

    if (split_path(newpath, parent_path, new_name) != 0) {
        return -1;
    }

    node_t *new_parent = resolve_path(parent_path);
    if (new_parent == NULL || !IS_DIR(new_parent->perm)) {
        return -1;
    }

    /* Check permissions */
    if (node->parent != NULL && !check_permission(node->parent, PERM_USER_W)) {
        return -1;
    }
    if (!check_permission(new_parent, PERM_USER_W)) {
        return -1;
    }

    /* Remove from old parent */
    if (node->parent != NULL) {
        remove_child(node->parent, node);
    }

    /* Update name */
    node->name = name_to_u64(new_name);
    update_ctime(node);

    /* Add to new parent */
    return add_child(new_parent, node, false);  /* false = moving existing node */
}

/* ========== Metadata Operations ========== */

int stat(const char *path, stat_t *statbuf) {
    if (statbuf == NULL) {
        return -1;
    }

    node_t *node = resolve_path(path);
    if (node == NULL) {
        return -1;
    }

    statbuf->name = node->name;
    statbuf->perm = node->perm;
    statbuf->uid = node->uid;
    statbuf->gid = node->gid;
    statbuf->size = node->size;
    statbuf->atime = node->atime;
    statbuf->mtime = node->mtime;
    statbuf->ctime = node->ctime;

    update_atime(node);

    return 0;
}

int truncate(const char *path, uint32_t length) {
    node_t *node = resolve_path(path);
    if (node == NULL || IS_DIR(node->perm)) {
        return -1;
    }

    /* Check write permission */
    if (!check_permission(node, PERM_USER_W)) {
        return -1;
    }

    if (length < node->size) {
        /* Shrink file - free blocks beyond new size */
        uint32_t blocks_needed = (length + BLOCK_SIZE - 1) / BLOCK_SIZE;
        file_block_t *block = node->data.file.first_block;
        file_block_t *prev = NULL;

        for (uint32_t i = 0; i < blocks_needed && block != NULL; i++) {
            prev = block;
            block = block->next;
        }

        /* Free remaining blocks */
        if (prev != NULL) {
            prev->next = NULL;
        } else {
            node->data.file.first_block = NULL;
        }

        while (block != NULL) {
            file_block_t *next = block->next;
            free_block(block);
            block = next;
        }
    } else if (length > node->size) {
        /* Expand file - allocate new blocks */
        uint32_t blocks_needed = (length + BLOCK_SIZE - 1) / BLOCK_SIZE;
        file_block_t **block_ptr = &node->data.file.first_block;

        for (uint32_t i = 0; i < blocks_needed; i++) {
            if (*block_ptr == NULL) {
                *block_ptr = alloc_block();
                if (*block_ptr == NULL) {
                    return -1;  /* Out of memory */
                }
            }
            block_ptr = &(*block_ptr)->next;
        }
    }

    node->size = length;
    update_mtime(node);

    return 0;
}

/* ========== Permission/Ownership Operations ========== */

int chmod(const char *path, uint16_t perm) {
    node_t *node = resolve_path(path);
    if (node == NULL) {
        return -1;
    }

    /* Only owner or root can change permissions */
    if (fs_current_uid != 0 && fs_current_uid != node->uid) {
        return -1;
    }

    /* Preserve type bit */
    uint16_t type_bit = node->perm & PERM_TYPE_MASK;
    node->perm = (perm & ~PERM_TYPE_MASK) | type_bit;
    update_ctime(node);

    return 0;
}

int chown(const char *path, uint8_t uid, uint8_t gid) {
    node_t *node = resolve_path(path);
    if (node == NULL) {
        return -1;
    }

    /* Only root can change ownership */
    if (fs_current_uid != 0) {
        return -1;
    }

    node->uid = uid;
    node->gid = gid;
    update_ctime(node);

    return 0;
}

/* ========== User Management ========== */

int chusr(uint8_t uid, uint8_t gid) {
    /* Check if user exists */
    if (!user_table[uid].in_use) {
        return -1;
    }

    fs_current_uid = uid;
    fs_current_gid = gid;

    return 0;
}

int addusr(uint8_t uid, uint8_t gid) {
    /* Only root can add users */
    if (fs_current_uid != 0) {
        return -1;
    }

    /* uid is uint8_t (0-255), always < MAX_USERS (256) */

    if (user_table[uid].in_use) {
        return -1;  /* User already exists */
    }

    user_table[uid].uid = uid;
    user_table[uid].gid = gid;
    user_table[uid].in_use = true;

    return 0;
}

int delusr(uint8_t uid) {
    /* Only root can delete users */
    if (fs_current_uid != 0) {
        return -1;
    }

    if (uid == 0) {
        return -1;  /* Cannot delete root */
    }

    /* uid is uint8_t (0-255), always < MAX_USERS (256) */
    if (!user_table[uid].in_use) {
        return -1;
    }

    user_table[uid].in_use = false;

    return 0;
}
