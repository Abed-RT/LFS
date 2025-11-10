#include "fs_ops.h"
#include "auth_layer.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static fs_node_t *current_dir;

/* Initialize the filesystem */
int fs_init(void) {
    /* Create root directory */
    fs_root = fs_new_node(NODE_DIR, "/", 0, 0, 0755);
    if (!fs_root) return -1;
    current_dir = fs_root;
    return 0;
}

/* Create a new directory under the current directory */
int fs_mkdir(const char *name, mode_t mode) {
    if (!check_permission(current_dir->uid, current_dir->gid, current_dir->mode, 0x2 /* write */))
        return -1;
    if (strlen(name) > MAX_NAME_LEN) return -1;

    if (fs_find_child(current_dir, name_to_u64(name)))
        return -1; /* Already exists */

    fs_node_t *d = fs_new_node(NODE_DIR, name, auth_get_uid(), auth_get_gid(), mode);
    if (!d) return -1;
    fs_add_child(current_dir, d);
    return 0;
}

/* Move to parent directory */
int fs_cd_up(void) {
    if (current_dir->parent) {
        current_dir = current_dir->parent;
        return 0;
    }
    return -1;
}

/* Move to a child directory by name */
int fs_cd_down(const char *name) {
    uint64_t nm = name_to_u64(name);
    fs_node_t *child = fs_find_child(current_dir, nm);
    if (!child || child->type != NODE_DIR) return -1;
    current_dir = child;
    return 0;
}

/* Create a new empty file in the current directory */
int fs_touch(const char *name, mode_t mode) {
    if (!check_permission(current_dir->uid, current_dir->gid, current_dir->mode, 0x2 /* write */))
        return -1;
    if (strlen(name) > MAX_NAME_LEN) return -1;
    if (fs_find_child(current_dir, name_to_u64(name)))
        return -1; /* Already exists */

    fs_node_t *f = fs_new_node(NODE_FILE, name, auth_get_uid(), auth_get_gid(), mode);
    if (!f) return -1;
    fs_add_child(current_dir, f);
    return 0;
}

/* Write data to a file */
int fs_write(const char *name, const char *data) {
    uint64_t nm = name_to_u64(name);
    fs_node_t *child = fs_find_child(current_dir, nm);
    if (!child || child->type != NODE_FILE) return -1;
    if (!check_permission(child->uid, child->gid, child->mode, 0x2 /* write */))
        return -1;

    size_t len = strlen(data);
    if (len >= MAX_FILE_SIZE) return -1;
    memcpy(child->u.f.data, data, len);
    child->u.f.data[len] = '\0';
    child->u.f.size = len;
    child->mtime = time(NULL);
    return 0;
}

/* Read data from a file */
int fs_read(const char *name, char *buf, size_t bufsize) {
    uint64_t nm = name_to_u64(name);
    fs_node_t *child = fs_find_child(current_dir, nm);
    if (!child || child->type != NODE_FILE) return -1;
    if (!check_permission(child->uid, child->gid, child->mode, 0x4 /* read */))
        return -1;

    size_t len = child->u.f.size;
    if (len >= bufsize) return -1;
    memcpy(buf, child->u.f.data, len);
    buf[len] = '\0';
    child->atime = time(NULL);
    return 0;
}

/* List the contents of the current directory */
int fs_ls(void) {
    if (!check_permission(current_dir->uid, current_dir->gid, current_dir->mode, 0x4 /* read */))
        return -1;

    printf("Listing directory: ");
    /* Convert names back to string and iterate through the list */
    fs_node_t *c = current_dir->u.d.children;
    
    if (!c) {
        printf("(empty)\n");
        return 0;
    }
    
    printf("\n");
    while (c) {
        char namebuf[MAX_NAME_LEN+1] = {0};
        uint64_t nm = c->name;
        for (int i = 0; i < MAX_NAME_LEN; i++) {
            char ch = (char)((nm >> (i*8)) & 0xFF);
            if (!ch) break;
            namebuf[i] = ch;
        }
        printf("  %s\t%s\n", namebuf, (c->type==NODE_DIR)?"(dir)":"(file)");
        c = c->sibling;
    }
    return 0;
}

/* Helper function to check if directory is empty */
static int is_dir_empty(fs_node_t *dir) {
    if (dir->type != NODE_DIR) return 0;
    return (dir->u.d.children == NULL);
}

/* Delete a file or directory (simple unlink, no memory free because static allocation) */
int fs_unlink(const char *name) {
    if (!check_permission(current_dir->uid, current_dir->gid, current_dir->mode, 0x2 /* write */))
        return -1;

    uint64_t nm = name_to_u64(name);
    fs_node_t *prev = NULL;
    fs_node_t *c = current_dir->u.d.children;
    
    while (c) {
        if (c->name == nm) {
            break;
        }
        prev = c;
        c = c->sibling;
    }
    
    if (!c) return -1; /* Not found */

    /* If it's a directory, check if it's empty */
    if (c->type == NODE_DIR && !is_dir_empty(c)) {
        printf("  Error: Directory not empty\n");
        return -1;
    }

    /* Remove from linked list */
    if (prev) {
        prev->sibling = c->sibling;
    } else {
        current_dir->u.d.children = c->sibling;
    }
    
    /* Update directory modification time */
    current_dir->mtime = time(NULL);
    
    return 0;
}

/* Get current working directory */
fs_node_t* fs_get_current_dir(void) {
    return current_dir;
}