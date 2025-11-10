/**
 * @file config.h
 * @brief System-wide configuration and type definitions
 * 
 * Defines limits, types, and constants used throughout the filesystem.
 */

#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>

/* ========== Filesystem Limits ========== */

/** Maximum number of files in the system */
#define MAX_FILES    128

/** Maximum number of directories in the system */
#define MAX_DIRS     64

/** Maximum length of file/directory names (in characters) */
#define MAX_NAME_LEN 8

/** Total maximum nodes (files + directories) */
#define MAX_NODES    (MAX_FILES + MAX_DIRS)

/** Maximum size of a single file (64 KiB) */
#define MAX_FILE_SIZE (64 * 1024)

/* ========== Type Definitions ========== */

/** User ID type */
typedef uint32_t uid_t;

/** Group ID type */
typedef uint32_t gid_t;

/** Permission mode type */
typedef uint32_t mode_t;

/* ========== Permission Bit Definitions ========== */

/* Standard UNIX permission bits */

/** User (owner) read permission */
#define S_IRUSR  0400

/** User (owner) write permission */
#define S_IWUSR  0200

/** User (owner) execute permission */
#define S_IXUSR  0100

/** User (owner) all permissions (rwx) */
#define S_IRWXU  0700

/** Group read permission */
#define S_IRGRP  0040

/** Group write permission */
#define S_IWGRP  0020

/** Group execute permission */
#define S_IXGRP  0010

/** Group all permissions (rwx) */
#define S_IRWXG  0070

/** Others read permission */
#define S_IROTH  0004

/** Others write permission */
#define S_IWOTH  0002

/** Others execute permission */
#define S_IXOTH  0001

/** Others all permissions (rwx) */
#define S_IRWXO  0007

/* Common permission combinations */

/** Common directory permissions (rwxr-xr-x) */
#define DIR_DEFAULT  0755

/** Common file permissions (rw-r--r--) */
#define FILE_DEFAULT 0644

/** Private file permissions (rw-------) */
#define FILE_PRIVATE 0600

/** Executable file permissions (rwxr-xr-x) */
#define FILE_EXEC    0755

/* ========== Special UIDs/GIDs ========== */

/** Root user ID */
#define ROOT_UID     0

/** Root group ID */
#define ROOT_GID     0

/* ========== Validation Macros ========== */

/** Check if a UID is valid */
#define IS_VALID_UID(uid)  ((uid) != (uid_t)-1)

/** Check if a GID is valid */
#define IS_VALID_GID(gid)  ((gid) != (gid_t)-1)

/** Check if a mode has read permission for user */
#define HAS_USER_READ(mode)  (((mode) & S_IRUSR) != 0)

/** Check if a mode has write permission for user */
#define HAS_USER_WRITE(mode) (((mode) & S_IWUSR) != 0)

/** Check if a mode has execute permission for user */
#define HAS_USER_EXEC(mode)  (((mode) & S_IXUSR) != 0)

#endif /* CONFIG_H */