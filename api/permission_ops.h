/**
 * @file permission_ops.h
 * @brief Permission and ownership management functions
 * @author Filesystem Project
 * @date 2024
 */

#ifndef PERMISSION_OPS_H
#define PERMISSION_OPS_H

/**
 * @brief Change file/directory permissions (chmod)
 * 
 * Prompts for a file/directory name and new permissions in octal format.
 * Only the owner or root can change permissions.
 * 
 * Example: 755 for rwxr-xr-x
 */
void change_permissions(void);

/**
 * @brief Change file/directory owner (chown)
 * 
 * Prompts for a file/directory name, new UID, and new GID.
 * Only root (uid=0) can change ownership.
 */
void change_owner(void);

/**
 * @brief Show current user information
 * 
 * Displays:
 * - Current UID and GID
 * - User privileges (ROOT or regular user)
 * - Current working directory
 */
void show_user_info(void);

#endif /* PERMISSION_OPS_H */