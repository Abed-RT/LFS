/**
 * @file fs_node.h
 * @brief File system node structures and utilities per specification
 */

#ifndef FS_NODE_H
#define FS_NODE_H

#include "lfs_cfg.h"
#include <stdint.h>
#include <stdbool.h>

/* ========== Timestamp Structure ========== */
/**
 * Timestamp with seconds and nanoseconds since epoch
 */
typedef struct timestamp_t {
    uint32_t seconds;
    uint32_t nanoseconds;
} timestamp_t;

/* ========== Node Type ========== */
/**
 * Node type values (used in permission field bit 9)
 */
typedef enum {
    NODE_TYPE_FILE = 0,
    NODE_TYPE_DIR = 1
} node_type_e;

/* ========== Permission Bits ========== */
/**
 * Permission bit layout (16-bit):
 * Bits 15-10: Reserved
 * Bit  9:     Node type (0=file, 1=directory)
 * Bits 8-6:   User permissions (rwx)
 * Bits 5-3:   Group permissions (rwx)
 * Bits 2-0:   Others permissions (rwx)
 */

/* Individual permission bit masks */
#define PERM_TYPE_MASK      (uint16_t)(0x0200)  /* Bit 9: node type */
#define PERM_USER_R         (uint16_t)(0x0100)  /* Bit 8: user read */
#define PERM_USER_W         (uint16_t)(0x0080)  /* Bit 7: user write */
#define PERM_USER_X         (uint16_t)(0x0040)  /* Bit 6: user execute */
#define PERM_GROUP_R        (uint16_t)(0x0020)  /* Bit 5: group read */
#define PERM_GROUP_W        (uint16_t)(0x0010)  /* Bit 4: group write */
#define PERM_GROUP_X        (uint16_t)(0x0008)  /* Bit 3: group execute */
#define PERM_OTHER_R        (uint16_t)(0x0004)  /* Bit 2: others read */
#define PERM_OTHER_W        (uint16_t)(0x0002)  /* Bit 1: others write */
#define PERM_OTHER_X        (uint16_t)(0x0001)  /* Bit 0: others execute */

/* Permission group masks (OR'ed from individual bits) */
#define PERM_USER_MASK      (uint16_t)(PERM_USER_R | PERM_USER_W | PERM_USER_X)
#define PERM_GROUP_MASK     (uint16_t)(PERM_GROUP_R | PERM_GROUP_W | PERM_GROUP_X)
#define PERM_OTHER_MASK     (uint16_t)(PERM_OTHER_R | PERM_OTHER_W | PERM_OTHER_X)

/* Common permission patterns (OR'ed from individual bits) */
#define PERM_644            (uint16_t)(PERM_USER_R | PERM_USER_W | PERM_GROUP_R | PERM_OTHER_R)
#define PERM_755            (uint16_t)(PERM_USER_R | PERM_USER_W | PERM_USER_X | PERM_GROUP_R | PERM_GROUP_X | PERM_OTHER_R | PERM_OTHER_X)
#define PERM_600            (uint16_t)(PERM_USER_R | PERM_USER_W)
#define PERM_700            (uint16_t)(PERM_USER_R | PERM_USER_W | PERM_USER_X)

/* Inline functions to work with permissions */
static inline bool is_dir(uint16_t perm) {
    return (bool)((perm & PERM_TYPE_MASK) != (uint16_t)0);
}

static inline bool is_file(uint16_t perm) {
    return (bool)((perm & PERM_TYPE_MASK) == (uint16_t)0);
}

static inline uint16_t set_dir_type(uint16_t perm) {
    return (uint16_t)(perm | PERM_TYPE_MASK);
}

static inline uint16_t set_file_type(uint16_t perm) {
    return (uint16_t)(perm & (uint16_t)~PERM_TYPE_MASK);
}

/* ========== File Data Block ========== */
/**
 * Memory block for file data (chained)
 */
typedef struct file_block {
    uint8_t data[LFS_CFG_BLOCK_SIZE];
    struct file_block *next_p;
} file_block_t;

/* ========== Node Structure ========== */
typedef struct node_t node_t;

/**
 * Filesystem node metadata (no padding guaranteed for current layout)
 * Total size: 32 bytes for metadata
 */
struct node_t {
    uint64_t    name;        /* 8 bytes: node name (max 8 ASCII chars) */
    uint16_t    perm;        /* 2 bytes: permissions + type bit */
    uint8_t     uid;         /* 1 byte: owner user ID */
    uint8_t     gid;         /* 1 byte: owner group ID */
    uint32_t    size;        /* 4 bytes: file size in bytes */
    timestamp_t atime;       /* 8 bytes: access time */
    timestamp_t mtime;       /* 8 bytes: modification time */
    timestamp_t ctime;       /* 8 bytes: change time */

    /* Directory structure (separate linked lists recommended) */
    node_t *parent_p;        /* Parent directory (NULL for root) */
    node_t *next_sibling_p;  /* Next sibling in parent's list */

    /* Type-specific data */
    union {
        /* For directories */
        struct {
            node_t *first_subdir_p;  /* First subdirectory */
            node_t *first_file_p;    /* First file */
        } dir;

        /* For files */
        struct {
            file_block_t *first_block_p;  /* First data block */
        } file;
    } data;
};

/* ========== Time Hook Function Pointer ========== */
/**
 * Time hook function pointer typedef
 */
typedef timestamp_t (*get_time_tfp)(void);

/**
 * Set time hook function
 * @param time_func_p Pointer to time function
 */
void set_time_hook(get_time_tfp time_func_p);

/* ========== Return Status Enums ========== */
/**
 * Operation return status
 */
typedef enum {
    LFS_OK = 0,
    LFS_ERR_NULL_PTR = -1,
    LFS_ERR_NOT_FOUND = -2,
    LFS_ERR_NO_MEMORY = -3,
    LFS_ERR_PERMISSION = -4,
    LFS_ERR_INVALID_TYPE = -5,
    LFS_ERR_ALREADY_EXISTS = -6
} lfs_status_e;

/* ========== Utility Functions ========== */

/**
 * Convert string to 64-bit name (max 8 ASCII characters)
 */
uint64_t name_to_u64(const char *str_p);

/**
 * Convert 64-bit name to string
 */
void u64_to_name(uint64_t name, char *buf_p, uint32_t bufsize);

/**
 * Get current system timestamp (uses hook if set)
 */
timestamp_t get_current_time(void);

/**
 * Allocate a new node from the node pool
 */
node_t *alloc_node(void);

/**
 * Free a node back to the pool
 */
void free_node(node_t *node_p);

/**
 * Allocate a file data block from memory pool
 */
file_block_t *alloc_block(void);

/**
 * Free a file data block
 */
void free_block(file_block_t *block_p);

/**
 * Find child node by name in directory
 */
node_t *find_child(node_t *dir_p, uint64_t name);

/**
 * Add child node to directory (automatically sorts into subdirs/files list)
 * Per spec: parent directory always gets mtime + ctime updated (never atime)
 * @param dir_p Parent directory
 * @param child_p Child node to add
 * @return LFS_OK on success, error code otherwise
 */
lfs_status_e add_child(node_t *dir_p, node_t *child_p);

/**
 * Remove child node from directory
 * @return LFS_OK on success, error code otherwise
 */
lfs_status_e remove_child(node_t *dir_p, node_t *child_p);

/**
 * Check if current user has permission to access node
 * @param node_p The node to check
 * @param required_perm Required permission bits (PERM_USER_R, etc.)
 * @return true if allowed, false otherwise
 */
bool check_permission(node_t *node_p, uint16_t required_perm);

/* ========== File System State Accessors ========== */

/**
 * Get root directory node
 */
node_t *get_fs_root(void);

/**
 * Set root directory node
 */
void set_fs_root(node_t *root_p);

/**
 * Get current working directory
 */
node_t *get_fs_cwd(void);

/**
 * Set current working directory
 */
void set_fs_cwd(node_t *cwd_p);

/**
 * Get current user ID
 */
uint8_t get_fs_current_uid(void);

/**
 * Set current user ID
 */
void set_fs_current_uid(uint8_t uid);

/**
 * Get current group ID
 */
uint8_t get_fs_current_gid(void);

/**
 * Set current group ID
 */
void set_fs_current_gid(uint8_t gid);

/**
 * Initialize memory pools (for init_fs)
 */
void init_memory_pools(void);

#endif /* FS_NODE_H */
