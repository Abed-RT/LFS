/**
 * @file fs_node.h
 * @brief File system node structures and utilities per specification
 */

#ifndef FS_NODE_H
#define FS_NODE_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/* ========== Configuration ========== */
#define MAX_NAME_LEN     8      /* Maximum node name length (8 ASCII chars) */
#define MAX_NODES        512    /* Maximum total nodes in the system */
#define BLOCK_SIZE       256    /* File data block size */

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
 * Node type bits (stored in perm field bit 9)
 * 0 = file, 1 = directory
 */
#define NODE_TYPE_FILE      0
#define NODE_TYPE_DIR       1

/* ========== Permission Bits ========== */
/**
 * Permission bit layout (16-bit):
 * Bits 15-10: Reserved
 * Bit  9:     Node type (0=file, 1=directory)
 * Bits 8-6:   User permissions (rwx)
 * Bits 5-3:   Group permissions (rwx)
 * Bits 2-0:   Others permissions (rwx)
 */

/* Permission masks */
#define PERM_TYPE_MASK      0x0200  /* Bit 9: node type */
#define PERM_USER_R         0x0100  /* Bit 8: user read */
#define PERM_USER_W         0x0080  /* Bit 7: user write */
#define PERM_USER_X         0x0040  /* Bit 6: user execute */
#define PERM_GROUP_R        0x0020  /* Bit 5: group read */
#define PERM_GROUP_W        0x0010  /* Bit 4: group write */
#define PERM_GROUP_X        0x0008  /* Bit 3: group execute */
#define PERM_OTHER_R        0x0004  /* Bit 2: others read */
#define PERM_OTHER_W        0x0002  /* Bit 1: others write */
#define PERM_OTHER_X        0x0001  /* Bit 0: others execute */

/* Permission groups */
#define PERM_USER_MASK      0x01C0
#define PERM_GROUP_MASK     0x0038
#define PERM_OTHER_MASK     0x0007

/* Common permission patterns (without type bit) */
#define PERM_644            0x01A4  /* rw-r--r-- */
#define PERM_755            0x01ED  /* rwxr-xr-x */
#define PERM_600            0x0180  /* rw------- */
#define PERM_700            0x01C0  /* rwx------ */

/* Macros to work with permissions */
#define IS_DIR(perm)        ((perm) & PERM_TYPE_MASK)
#define IS_FILE(perm)       (!((perm) & PERM_TYPE_MASK))
#define SET_DIR_TYPE(perm)  ((perm) | PERM_TYPE_MASK)
#define SET_FILE_TYPE(perm) ((perm) & ~PERM_TYPE_MASK)

/* ========== File Data Block ========== */
/**
 * Memory block for file data (chained)
 */
typedef struct file_block {
    uint8_t data[BLOCK_SIZE];
    struct file_block *next;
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
    node_t *parent;          /* Parent directory (NULL for root) */
    node_t *next_sibling;    /* Next sibling in parent's list */

    /* Type-specific data */
    union {
        /* For directories */
        struct {
            node_t *first_subdir;  /* First subdirectory */
            node_t *first_file;    /* First file */
        } dir;

        /* For files */
        struct {
            file_block_t *first_block;  /* First data block */
        } file;
    } data;
};

/* ========== Global Filesystem State ========== */
extern node_t *fs_root;           /* Root directory */
extern node_t *fs_cwd;            /* Current working directory */
extern uint8_t fs_current_uid;    /* Current user ID */
extern uint8_t fs_current_gid;    /* Current group ID */

/* ========== Utility Functions ========== */

/**
 * Convert string to 64-bit name (max 8 ASCII characters)
 */
uint64_t name_to_u64(const char *str);

/**
 * Convert 64-bit name to string
 */
void u64_to_name(uint64_t name, char *buf, size_t bufsize);

/**
 * Get current system timestamp (hook for external implementation)
 */
timestamp_t get_current_time(void);

/**
 * Allocate a new node from the node pool
 */
node_t *alloc_node(void);

/**
 * Free a node back to the pool
 */
void free_node(node_t *node);

/**
 * Allocate a file data block from memory pool
 */
file_block_t *alloc_block(void);

/**
 * Free a file data block
 */
void free_block(file_block_t *block);

/**
 * Find child node by name in directory
 */
node_t *find_child(node_t *dir, uint64_t name);

/**
 * Add child node to directory (automatically sorts into subdirs/files list)
 * @param dir Parent directory
 * @param child Child node to add
 * @param is_creation True if this is a new creation (mkdir, touch), false if adding existing node (copy, rename)
 */
int add_child(node_t *dir, node_t *child, bool is_creation);

/**
 * Remove child node from directory
 */
int remove_child(node_t *dir, node_t *child);

/**
 * Check if current user has permission to access node
 * @param node The node to check
 * @param required_perm Required permission bits (PERM_USER_R, etc.)
 * @return true if allowed, false otherwise
 */
bool check_permission(node_t *node, uint16_t required_perm);

#endif /* FS_NODE_H */