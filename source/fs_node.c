/**
 * @file fs_node.c
 * @brief File system node implementation
 */

/* ========== Includes ========== */
#include "fs_node.h"
#include <string.h>
#include <time.h>
#include <limits.h>

/* ========== Type Declarations ========== */
/* None */

/* ========== Static Globals ========== */

/* Node pool (static allocation in .file_system_base section) */
__attribute__((section(".file_system_base")))
static node_t node_pool[LFS_CFG_MAX_NODES];

/* Block pool for file data */
static file_block_t block_pool[LFS_CFG_MAX_BLOCKS];

/* Free lists */
static node_t *free_node_list_p = NULL;
static file_block_t *free_block_list_p = NULL;

/* File system state globals */
static node_t *fs_root_p = NULL;
static node_t *fs_cwd_p = NULL;
static uint8_t fs_current_uid = 0;
static uint8_t fs_current_gid = 0;

/* Time hook function pointer */
static get_time_tfp time_hook_p = NULL;

/* ========== Static Helper Functions ========== */

/**
 * Default time function (uses system time)
 */
static timestamp_t default_get_time(void) {
    timestamp_t ts;
    struct timespec current;
    clock_gettime(CLOCK_REALTIME, &current);
    ts.seconds = (uint32_t)current.tv_sec;
    ts.nanoseconds = (uint32_t)current.tv_nsec;
    return ts;
}

/**
 * Initialize memory pools (called by init_fs)
 * Note: This function checks if pools are already initialized (for restore from linker section)
 */
void init_memory_pools(void) {
    /* Check if node pool is already initialized (restore scenario) */
    bool pool_initialized = false;
    uint32_t i;

    for (i = 0; i < (uint32_t)LFS_CFG_MAX_NODES; i++) {
        if (node_pool[i].name != (uint64_t)0 || node_pool[i].perm != (uint16_t)0) {
            pool_initialized = true;
            break;
        }
    }

    if (!pool_initialized) {
        /* Initialize node pool as free list */
        free_node_list_p = NULL;
        for (i = (uint32_t)LFS_CFG_MAX_NODES; i > (uint32_t)0; i--) {
            uint32_t idx = i - (uint32_t)1;
            memset(&node_pool[idx], 0, sizeof(node_t));
            node_pool[idx].parent_p = free_node_list_p;
            free_node_list_p = &node_pool[idx];
        }

        /* Initialize block pool as free list */
        free_block_list_p = NULL;
        for (i = (uint32_t)LFS_CFG_MAX_BLOCKS; i > (uint32_t)0; i--) {
            uint32_t idx = i - (uint32_t)1;
            memset(&block_pool[idx], 0, sizeof(file_block_t));
            block_pool[idx].next_p = free_block_list_p;
            free_block_list_p = &block_pool[idx];
        }
    }
}

/* ========== Public API Functions ========== */

void set_time_hook(get_time_tfp time_func_p) {
    time_hook_p = time_func_p;
}

uint64_t name_to_u64(const char *str_p) {
    uint64_t result = 0;
    uint32_t max_len = (uint32_t)sizeof(uint64_t);
    uint32_t i;

    /* Pack up to 8 ASCII characters into uint64_t */
    for (i = (uint32_t)0; i < max_len && str_p[i] != '\0'; i++) {
        uint64_t char_val = (uint64_t)(uint8_t)str_p[i];
        uint32_t shift = i * (uint32_t)CHAR_BIT;
        result |= char_val << shift;
    }

    return result;
}

void u64_to_name(uint64_t name, char *buf_p, uint32_t bufsize) {
    if (bufsize == (uint32_t)0) {
        return;
    }

    uint32_t max_len = (uint32_t)sizeof(uint64_t);
    uint32_t len = (bufsize - (uint32_t)1 < max_len) ? bufsize - (uint32_t)1 : max_len;
    uint32_t i;

    for (i = (uint32_t)0; i < len; i++) {
        uint32_t shift = i * (uint32_t)CHAR_BIT;
        uint8_t c = (uint8_t)((name >> shift) & (uint64_t)0xFF);
        if (c == (uint8_t)0) {
            buf_p[i] = '\0';
            return;
        }
        buf_p[i] = (char)c;
    }
    buf_p[len] = '\0';
}

timestamp_t get_current_time(void) {
    if (time_hook_p != NULL) {
        return time_hook_p();
    }
    return default_get_time();
}

node_t *alloc_node(void) {
    if (free_node_list_p == NULL) {
        return NULL;
    }

    node_t *node_p = free_node_list_p;
    free_node_list_p = node_p->parent_p;

    memset(node_p, 0, sizeof(node_t));

    return node_p;
}

void free_node(node_t *node_p) {
    if (node_p == NULL) {
        return;
    }

    /* If it's a file, free all data blocks */
    if (is_file(node_p->perm)) {
        file_block_t *block_p = node_p->data.file.first_block_p;
        while (block_p != NULL) {
            file_block_t *next_p = block_p->next_p;
            free_block(block_p);
            block_p = next_p;
        }
    }

    /* Return node to free list */
    node_p->parent_p = free_node_list_p;
    free_node_list_p = node_p;
}

file_block_t *alloc_block(void) {
    if (free_block_list_p == NULL) {
        return NULL;
    }

    file_block_t *block_p = free_block_list_p;
    free_block_list_p = block_p->next_p;

    memset(block_p, 0, sizeof(file_block_t));

    return block_p;
}

void free_block(file_block_t *block_p) {
    if (block_p == NULL) {
        return;
    }

    block_p->next_p = free_block_list_p;
    free_block_list_p = block_p;
}

node_t *find_child(node_t *dir_p, uint64_t name) {
    if (dir_p == NULL || is_file(dir_p->perm)) {
        return NULL;
    }

    /* Search in subdirectories */
    node_t *child_p = dir_p->data.dir.first_subdir_p;
    while (child_p != NULL) {
        if (child_p->name == name) {
            return child_p;
        }
        child_p = child_p->next_sibling_p;
    }

    /* Search in files */
    child_p = dir_p->data.dir.first_file_p;
    while (child_p != NULL) {
        if (child_p->name == name) {
            return child_p;
        }
        child_p = child_p->next_sibling_p;
    }

    return NULL;
}

lfs_status_e add_child(node_t *dir_p, node_t *child_p) {
    if (dir_p == NULL || child_p == NULL) {
        return LFS_ERR_NULL_PTR;
    }

    if (is_file(dir_p->perm)) {
        return LFS_ERR_INVALID_TYPE;
    }

    child_p->parent_p = dir_p;
    child_p->next_sibling_p = NULL;

    /* Add to appropriate list based on type */
    if (is_dir(child_p->perm)) {
        /* Add to subdirectory list */
        child_p->next_sibling_p = dir_p->data.dir.first_subdir_p;
        dir_p->data.dir.first_subdir_p = child_p;
    } else {
        /* Add to file list */
        child_p->next_sibling_p = dir_p->data.dir.first_file_p;
        dir_p->data.dir.first_file_p = child_p;
    }

    /* Per spec: parent directory gets mtime + ctime only (never atime) */
    timestamp_t now = get_current_time();
    dir_p->mtime = now;
    dir_p->ctime = now;

    return LFS_OK;
}

lfs_status_e remove_child(node_t *dir_p, node_t *child_p) {
    if (dir_p == NULL || child_p == NULL) {
        return LFS_ERR_NULL_PTR;
    }

    if (is_file(dir_p->perm)) {
        return LFS_ERR_INVALID_TYPE;
    }

    node_t **list_head_p;

    /* Determine which list to search */
    if (is_dir(child_p->perm)) {
        list_head_p = &dir_p->data.dir.first_subdir_p;
    } else {
        list_head_p = &dir_p->data.dir.first_file_p;
    }

    /* Find and remove from list */
    node_t **current_p = list_head_p;
    while (*current_p != NULL) {
        if (*current_p == child_p) {
            *current_p = child_p->next_sibling_p;
            child_p->parent_p = NULL;
            child_p->next_sibling_p = NULL;

            /* Update directory timestamps */
            timestamp_t now = get_current_time();
            dir_p->mtime = now;
            dir_p->ctime = now;

            return LFS_OK;
        }
        current_p = &(*current_p)->next_sibling_p;
    }

    return LFS_ERR_NOT_FOUND;
}

bool check_permission(node_t *node_p, uint16_t required_perm) {
    if (node_p == NULL) {
        return false;
    }

    /* Root user (UID 0) has all permissions */
    if (fs_current_uid == (uint8_t)0) {
        return true;
    }

    uint16_t effective_perm = (uint16_t)0;

    /* Check owner permissions */
    if (node_p->uid == fs_current_uid) {
        if ((node_p->perm & PERM_USER_R) != (uint16_t)0) {
            effective_perm |= PERM_USER_R;
        }
        if ((node_p->perm & PERM_USER_W) != (uint16_t)0) {
            effective_perm |= PERM_USER_W;
        }
        if ((node_p->perm & PERM_USER_X) != (uint16_t)0) {
            effective_perm |= PERM_USER_X;
        }
    }
    /* Check group permissions */
    else if (node_p->gid == fs_current_gid) {
        if ((node_p->perm & PERM_GROUP_R) != (uint16_t)0) {
            effective_perm |= PERM_USER_R;
        }
        if ((node_p->perm & PERM_GROUP_W) != (uint16_t)0) {
            effective_perm |= PERM_USER_W;
        }
        if ((node_p->perm & PERM_GROUP_X) != (uint16_t)0) {
            effective_perm |= PERM_USER_X;
        }
    }
    /* Check others permissions */
    else {
        if ((node_p->perm & PERM_OTHER_R) != (uint16_t)0) {
            effective_perm |= PERM_USER_R;
        }
        if ((node_p->perm & PERM_OTHER_W) != (uint16_t)0) {
            effective_perm |= PERM_USER_W;
        }
        if ((node_p->perm & PERM_OTHER_X) != (uint16_t)0) {
            effective_perm |= PERM_USER_X;
        }
    }

    /* Check if required permissions are satisfied */
    return (bool)((effective_perm & required_perm) == required_perm);
}

node_t *get_fs_root(void) {
    return fs_root_p;
}

void set_fs_root(node_t *root_p) {
    fs_root_p = root_p;
}

node_t *get_fs_cwd(void) {
    return fs_cwd_p;
}

void set_fs_cwd(node_t *cwd_p) {
    fs_cwd_p = cwd_p;
}

uint8_t get_fs_current_uid(void) {
    return fs_current_uid;
}

void set_fs_current_uid(uint8_t uid) {
    fs_current_uid = uid;
}

uint8_t get_fs_current_gid(void) {
    return fs_current_gid;
}

void set_fs_current_gid(uint8_t gid) {
    fs_current_gid = gid;
}
