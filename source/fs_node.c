/**
 * @file fs_node.c
 * @brief File system node implementation
 */

#define _POSIX_C_SOURCE 199309L
#include "fs_node.h"
#include <string.h>
#include <time.h>

/* ========== Memory Pools ========== */

/* Node pool (static allocation in .file_system_base section) */
__attribute__((section(".file_system_base")))
static node_t node_pool[MAX_NODES];

/* Block pool for file data */
#define MAX_BLOCKS 1024
static file_block_t block_pool[MAX_BLOCKS];

/* Free lists */
static node_t *free_node_list = NULL;
static file_block_t *free_block_list = NULL;

/* Globals */
node_t *fs_root = NULL;
node_t *fs_cwd = NULL;
uint8_t fs_current_uid = 0;
uint8_t fs_current_gid = 0;

/* ========== Memory Pool Initialization ========== */

/**
 * Initialize memory pools (called by init_fs)
 */
void init_memory_pools(void) {
    /* Initialize node pool as free list */
    free_node_list = NULL;
    for (int i = MAX_NODES - 1; i >= 0; i--) {
        memset(&node_pool[i], 0, sizeof(node_t));
        node_pool[i].parent = free_node_list;  /* Use parent as next pointer */
        free_node_list = &node_pool[i];
    }

    /* Initialize block pool as free list */
    free_block_list = NULL;
    for (int i = MAX_BLOCKS - 1; i >= 0; i--) {
        memset(&block_pool[i], 0, sizeof(file_block_t));
        block_pool[i].next = free_block_list;
        free_block_list = &block_pool[i];
    }
}

/* ========== Name Conversion ========== */

uint64_t name_to_u64(const char *str) {
    uint64_t result = 0;
    int len = 0;

    /* Pack up to 8 ASCII characters into uint64_t */
    for (int i = 0; i < MAX_NAME_LEN && str[i] != '\0'; i++) {
        result |= ((uint64_t)(unsigned char)str[i]) << (i * 8);
        len++;
    }

    return result;
}

void u64_to_name(uint64_t name, char *buf, size_t bufsize) {
    if (bufsize == 0) return;

    size_t len = (bufsize - 1 < MAX_NAME_LEN) ? bufsize - 1 : MAX_NAME_LEN;

    for (size_t i = 0; i < len; i++) {
        unsigned char c = (name >> (i * 8)) & 0xFF;
        if (c == '\0') {
            buf[i] = '\0';
            return;
        }
        buf[i] = c;
    }
    buf[len] = '\0';
}

/* ========== Timestamp Hook ========== */

/**
 * Get current system timestamp
 * This is a hook - will be provided externally or can use system time
 */
timestamp_t get_current_time(void) {
    timestamp_t ts;

    /* Simple implementation using C standard library */
    struct timespec current;
    clock_gettime(CLOCK_REALTIME, &current);

    ts.seconds = (uint32_t)current.tv_sec;
    ts.nanoseconds = (uint32_t)current.tv_nsec;

    return ts;
}

/* ========== Node Memory Management ========== */

node_t *alloc_node(void) {
    if (free_node_list == NULL) {
        return NULL;  /* Out of nodes */
    }

    node_t *node = free_node_list;
    free_node_list = node->parent;  /* parent was used as next pointer */

    /* Clear the node */
    memset(node, 0, sizeof(node_t));

    return node;
}

void free_node(node_t *node) {
    if (node == NULL) return;

    /* If it's a file, free all data blocks */
    if (IS_FILE(node->perm)) {
        file_block_t *block = node->data.file.first_block;
        while (block != NULL) {
            file_block_t *next = block->next;
            free_block(block);
            block = next;
        }
    }

    /* Return node to free list */
    node->parent = free_node_list;  /* Use parent as next pointer */
    free_node_list = node;
}

/* ========== Block Memory Management ========== */

file_block_t *alloc_block(void) {
    if (free_block_list == NULL) {
        return NULL;  /* Out of blocks */
    }

    file_block_t *block = free_block_list;
    free_block_list = block->next;

    /* Clear the block */
    memset(block, 0, sizeof(file_block_t));

    return block;
}

void free_block(file_block_t *block) {
    if (block == NULL) return;

    /* Return block to free list */
    block->next = free_block_list;
    free_block_list = block;
}

/* ========== Directory Operations ========== */

node_t *find_child(node_t *dir, uint64_t name) {
    if (dir == NULL || !IS_DIR(dir->perm)) {
        return NULL;
    }

    /* Search in subdirectories */
    node_t *child = dir->data.dir.first_subdir;
    while (child != NULL) {
        if (child->name == name) {
            return child;
        }
        child = child->next_sibling;
    }

    /* Search in files */
    child = dir->data.dir.first_file;
    while (child != NULL) {
        if (child->name == name) {
            return child;
        }
        child = child->next_sibling;
    }

    return NULL;
}

int add_child(node_t *dir, node_t *child, bool is_creation) {
    if (dir == NULL || child == NULL || !IS_DIR(dir->perm)) {
        return -1;
    }

    child->parent = dir;
    child->next_sibling = NULL;

    /* Add to appropriate list based on type */
    if (IS_DIR(child->perm)) {
        /* Add to subdirectory list */
        child->next_sibling = dir->data.dir.first_subdir;
        dir->data.dir.first_subdir = child;
    } else {
        /* Add to file list */
        child->next_sibling = dir->data.dir.first_file;
        dir->data.dir.first_file = child;
    }

    /* Update directory timestamps based on operation type */
    timestamp_t now = get_current_time();
    if (is_creation) {
        /* Create new file/directory: atime + mtime + ctime */
        dir->atime = now;
        dir->mtime = now;
        dir->ctime = now;
    } else {
        /* Add existing/copied node: mtime + ctime only */
        dir->mtime = now;
        dir->ctime = now;
    }

    return 0;
}

int remove_child(node_t *dir, node_t *child) {
    if (dir == NULL || child == NULL || !IS_DIR(dir->perm)) {
        return -1;
    }

    node_t **list_head;

    /* Determine which list to search */
    if (IS_DIR(child->perm)) {
        list_head = &dir->data.dir.first_subdir;
    } else {
        list_head = &dir->data.dir.first_file;
    }

    /* Find and remove from list */
    node_t **current = list_head;
    while (*current != NULL) {
        if (*current == child) {
            *current = child->next_sibling;
            child->parent = NULL;
            child->next_sibling = NULL;

            /* Update directory timestamps */
            timestamp_t now = get_current_time();
            dir->mtime = now;
            dir->ctime = now;

            return 0;
        }
        current = &(*current)->next_sibling;
    }

    return -1;  /* Not found */
}

/* ========== Permission Checking ========== */

bool check_permission(node_t *node, uint16_t required_perm) {
    if (node == NULL) {
        return false;
    }

    /* Root user (UID 0) has all permissions */
    if (fs_current_uid == 0) {
        return true;
    }

    uint16_t effective_perm = 0;

    /* Check owner permissions */
    if (node->uid == fs_current_uid) {
        if (node->perm & PERM_USER_R) effective_perm |= PERM_USER_R;
        if (node->perm & PERM_USER_W) effective_perm |= PERM_USER_W;
        if (node->perm & PERM_USER_X) effective_perm |= PERM_USER_X;
    }
    /* Check group permissions */
    else if (node->gid == fs_current_gid) {
        if (node->perm & PERM_GROUP_R) effective_perm |= PERM_USER_R;
        if (node->perm & PERM_GROUP_W) effective_perm |= PERM_USER_W;
        if (node->perm & PERM_GROUP_X) effective_perm |= PERM_USER_X;
    }
    /* Check others permissions */
    else {
        if (node->perm & PERM_OTHER_R) effective_perm |= PERM_USER_R;
        if (node->perm & PERM_OTHER_W) effective_perm |= PERM_USER_W;
        if (node->perm & PERM_OTHER_X) effective_perm |= PERM_USER_X;
    }

    /* Check if required permissions are satisfied */
    return (effective_perm & required_perm) == required_perm;
}
