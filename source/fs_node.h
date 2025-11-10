#ifndef FS_NODE_H
#define FS_NODE_H

#include <stdint.h>
#include <time.h>
#include "config.h"

/* Node types: either a file or a directory */
typedef enum {
    NODE_FILE,
    NODE_DIR
} node_type_t;

typedef struct fs_node fs_node_t;

/* Filesystem node structure */
typedef struct fs_node {
    node_type_t type;        /* Node type: file or directory */
    uint64_t name;           /* Name stored as uint64_t */
    uid_t uid;               /* Owner user ID */
    gid_t gid;               /* Owner group ID */
    mode_t mode;             /* Permission bits (rwxrwxrwx) */
    time_t atime;            /* Last access time */
    time_t mtime;            /* Last modification time */
    time_t ctime;            /* Last status change time */
    fs_node_t *parent;       /* NULL if this is the root */
    fs_node_t *sibling;      /* Next node in the same directory (linked list) */
    union {
        struct {              /* For directories */
            fs_node_t *children; /* Head of the child list (files + directories) */
        } d;
        struct {              /* For files */
            size_t size;         /* File size in bytes */
            char data[MAX_FILE_SIZE]; /* File contents */
        } f;
    } u;
} fs_node_t;

/* Static array of nodes (preallocated) */
extern fs_node_t fs_nodes[MAX_NODES];
extern size_t    fs_node_count;

/* Root directory pointer */
extern fs_node_t *fs_root;

/* Converts a string name into a uint64_t representation */
uint64_t name_to_u64(const char *s);

/* Finds a child node by name under a given directory */
fs_node_t *fs_find_child(fs_node_t *dir, uint64_t name);

/* Creates a new filesystem node - ADDED THIS */
fs_node_t *fs_new_node(node_type_t type, const char *name, uid_t uid, gid_t gid, mode_t mode);

/* Adds a child node to a directory - ADDED THIS */
int fs_add_child(fs_node_t *dir, fs_node_t *child);



#endif /* FS_NODE_H */