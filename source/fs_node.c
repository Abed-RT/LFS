#include "fs_node.h"
#include <string.h>

fs_node_t fs_nodes[MAX_NODES];
size_t    fs_node_count = 0;
fs_node_t *fs_root = NULL;

uint64_t name_to_u64(const char *s) {
    uint64_t r = 0;
    for (int i = 0; i < MAX_NAME_LEN && s[i]; i++) {
        r |= ((uint64_t)(unsigned char)s[i]) << (i * 8);
    }
    return r;
}

fs_node_t *fs_new_node(node_type_t type, const char *name, uid_t uid, gid_t gid, mode_t mode) {
    if (fs_node_count >= MAX_NODES) {
        return NULL;
    }
    fs_node_t *n = &fs_nodes[fs_node_count++];
    n->type   = type;
    n->name   = name_to_u64(name);
    n->uid    = uid;
    n->gid    = gid;
    n->mode   = mode;
    n->atime  = n->mtime = n->ctime = time(NULL);
    n->parent = NULL;
    n->sibling= NULL;
    if (type == NODE_DIR) {
        n->u.d.children = NULL;
    } else {
        n->u.f.size = 0;
        /* data zeroed */
        memset(n->u.f.data, 0, sizeof(n->u.f.data));
    }
    return n;
}

fs_node_t *fs_find_child(fs_node_t *dir, uint64_t name) {
    if (!dir || dir->type != NODE_DIR) return NULL;
    fs_node_t *c = dir->u.d.children;
    while (c) {
        if (c->name == name) return c;
        c = c->sibling;
    }
    return NULL;
}

int fs_add_child(fs_node_t *dir, fs_node_t *child) {
    if (!dir || dir->type != NODE_DIR) return -1;
    child->parent = dir;
    child->sibling = dir->u.d.children;
    dir->u.d.children = child;
    return 0;
}
