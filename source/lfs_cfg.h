/**
 * @file lfs_cfg.h
 * @brief LFS (Linux-like File System) configuration file
 */

#ifndef LFS_CFG_H
#define LFS_CFG_H

#include <stdint.h>

/* ========== System Configuration ========== */

/**
 * File system size configuration
 */
typedef enum {
    LFS_CFG_MAX_NODES = 512,      /* Maximum total nodes (files + directories) */
    LFS_CFG_MAX_BLOCKS = 1024,    /* Maximum file data blocks */
    LFS_CFG_BLOCK_SIZE = 256,     /* File data block size in bytes */
    LFS_CFG_MAX_OPEN_FILES = 32,  /* Maximum simultaneously open files */
    LFS_CFG_MAX_USERS = 256,      /* Maximum number of users */
    LFS_CFG_MAX_PATH_LEN = 256    /* Maximum path length for temporary buffers */
} lfs_cfg_size_e;

/* ========== Thread Safety Configuration ========== */

/**
 * Compile-time thread safety configuration
 * Set to 1 to enable lock/unlock functionality for thread-safe operations
 * Set to 0 to disable (single-threaded mode)
 */
#ifndef LFS_CFG_THREAD_SAFE
#define LFS_CFG_THREAD_SAFE 0
#endif

/**
 * Runtime lock/unlock control (when LFS_CFG_THREAD_SAFE is enabled)
 * Can be enabled/disabled via ioctl at runtime
 */
#if LFS_CFG_THREAD_SAFE
extern uint16_t lfs_runtime_lock_enabled;
#endif

/* ========== Lock/Unlock Function Pointers ========== */

#if LFS_CFG_THREAD_SAFE
/**
 * Lock function pointer typedef
 */
typedef void (*lfs_lock_tfp)(void);

/**
 * Unlock function pointer typedef
 */
typedef void (*lfs_unlock_tfp)(void);

/**
 * Set lock function
 */
void lfs_set_lock_function(lfs_lock_tfp lock_func_p);

/**
 * Set unlock function
 */
void lfs_set_unlock_function(lfs_unlock_tfp unlock_func_p);

/**
 * Lock operation (if enabled)
 */
void lfs_lock(void);

/**
 * Unlock operation (if enabled)
 */
void lfs_unlock(void);
#endif

#endif /* LFS_CFG_H */
