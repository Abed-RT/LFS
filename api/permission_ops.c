/**
 * @file permission_ops.c
 * @brief Implementation of permission and ownership operations
 */

#include "permission_ops.h"
#include "utils.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../source/fs_ops.h"
#include "../source/fs_node.h"
#include "../source/auth_layer.h"

void change_permissions(void) {
    char name[32];
    char mode_str[10];
    
    if (read_line("File/Directory name: ", name, sizeof(name)) != 0) return;
    if (strlen(name) == 0) {
        printf("✗ Empty name\n");
        return;
    }
    
    if (read_line("New permissions (octal, e.g., 755): ", mode_str, sizeof(mode_str)) != 0) return;
    
    mode_t new_mode = (mode_t)strtol(mode_str, NULL, 8);
    
    fs_node_t *current = fs_get_current_dir();
    uint64_t nm = name_to_u64(name);
    fs_node_t *node = fs_find_child(current, nm);
    
    if (!node) {
        printf("✗ File/directory not found\n");
        return;
    }
    
    if (node->uid != auth_get_uid() && auth_get_uid() != 0) {
        printf("✗ Permission denied (not owner)\n");
        return;
    }
    
    node->mode = new_mode;
    printf("✓ Permissions changed to %03o\n", new_mode);
}

void change_owner(void) {
    char name[32];
    char uid_str[10], gid_str[10];
    
    if (read_line("File/Directory name: ", name, sizeof(name)) != 0) return;
    if (strlen(name) == 0) {
        printf("✗ Empty name\n");
        return;
    }
    
    /* Find the node */
    fs_node_t *current = fs_get_current_dir();
    uint64_t nm = name_to_u64(name);
    fs_node_t *node = fs_find_child(current, nm);
    
    if (!node) {
        printf("✗ File/directory not found\n");
        return;
    }
    
    /* Only root can change owner */
    if (auth_get_uid() != 0) {
        printf("✗ Permission denied (only root can change owner)\n");
        return;
    }
    
    if (read_line("New UID: ", uid_str, sizeof(uid_str)) != 0) return;
    if (read_line("New GID: ", gid_str, sizeof(gid_str)) != 0) return;
    
    uid_t new_uid = (uid_t)atoi(uid_str);
    gid_t new_gid = (gid_t)atoi(gid_str);
    
    node->uid = new_uid;
    node->gid = new_gid;
    printf("✓ Owner changed to uid=%u, gid=%u\n", new_uid, new_gid);
}

void show_user_info(void) {
    printf("\n--- Current User Information ---\n");
    printf("UID: %u\n", auth_get_uid());
    printf("GID: %u\n", auth_get_gid());
    
    if (auth_get_uid() == 0) {
        printf("Privileges: ROOT (superuser)\n");
    } else {
        printf("Privileges: Regular user\n");
    }
    
    char path[256];
    get_pwd(path, sizeof(path));
    printf("Current directory: %s\n", path);
}