/**
 * @file user_ops.h
 * @brief User management functions
 * @author Filesystem Project
 * @date 2024
 */

#ifndef USER_OPS_H
#define USER_OPS_H

/**
 * @brief Add a new user to the system
 * 
 * Prompts for username, password, UID, and GID.
 * Only root (uid=0) can add users.
 * 
 * @note Requires auth_add_user() implementation in auth_layer.c
 */
void add_user_cmd(void);

/**
 * @brief Delete a user from the system
 * 
 * Prompts for UID of user to delete.
 * Only root (uid=0) can delete users.
 * 
 * @note Requires auth_remove_user() implementation in auth_layer.c
 */
void delete_user_cmd(void);

/**
 * @brief List all users in the system
 * 
 * Displays a table of all users showing:
 * - UID
 * - GID
 * - Username
 * 
 * @note Requires enhancement to auth_layer.c for user enumeration
 */
void list_users(void);

#endif /* USER_OPS_H */