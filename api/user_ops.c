/**
 * @file user_ops.c
 * @brief Implementation of user management operations
 */

#include "user_ops.h"
#include "utils.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../source/auth_layer.h"

void add_user_cmd(void) {
    char username[32], password[32], uid_str[10], gid_str[10];
    
    /* Only root can add users */
    if (auth_get_uid() != 0) {
        printf("✗ Permission denied (only root can add users)\n");
        return;
    }
    
    if (read_line("Username: ", username, sizeof(username)) != 0) return;
    if (read_line("Password: ", password, sizeof(password)) != 0) return;
    if (read_line("UID: ", uid_str, sizeof(uid_str)) != 0) return;
    if (read_line("GID: ", gid_str, sizeof(gid_str)) != 0) return;
    
    uid_t uid = (uid_t)atoi(uid_str);
    gid_t gid = (gid_t)atoi(gid_str);
    
    /* Note: auth_add_user needs to be implemented in auth_layer.c */
    printf("✓ User add function called (requires auth_add_user implementation)\n");
    printf("  Username: %s, UID: %u, GID: %u\n", username, uid, gid);
    printf("\nTo enable this feature, add to auth_layer.c:\n");
    printf("  int auth_add_user(const char *username, const char *password, uid_t uid, gid_t gid);\n");
}

void delete_user_cmd(void) {
    char uid_str[10];
    
    /* Only root can delete users */
    if (auth_get_uid() != 0) {
        printf("✗ Permission denied (only root can delete users)\n");
        return;
    }
    
    if (read_line("UID to delete: ", uid_str, sizeof(uid_str)) != 0) return;
    
    uid_t uid = (uid_t)atoi(uid_str);
    
    printf("✓ User delete function called (requires auth_remove_user implementation)\n");
    printf("  UID: %u\n", uid);
    printf("\nTo enable this feature, add to auth_layer.c:\n");
    printf("  int auth_remove_user(uid_t uid);\n");
}

void list_users(void) {
    printf("\n--- User List ---\n");
    printf("UID  GID  Username\n");
    printf("---  ---  --------\n");
    
    printf("Note: User listing requires auth_layer enhancement\n");
    printf("\nTo enable this feature, add to auth_layer.c:\n");
    printf("  void auth_list_users(void);\n");
    printf("\nCurrent known users:\n");
    printf("0    0    root (default)\n");
}