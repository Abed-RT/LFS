/**
 * @file dir_ops.c
 * @brief Implementation of directory operations
 */

#include "dir_ops.h"
#include "utils.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "../source/fs_ops.h"
#include "../source/fs_node.h"
#include "../source/auth_layer.h"
#include "../source/config.h"

/**
 * @brief Recursive helper to count filesystem nodes
 * 
 * @param node Current node to process
 * @param dirs Pointer to directory counter
 * @param files Pointer to file counter
 * @param size Pointer to total size counter
 */
static void count_recursive(fs_node_t *node, size_t *dirs, size_t *files, size_t *size) {
    if (!node) return;
    
    if (node->type == NODE_DIR) {
        (*dirs)++;
        fs_node_t *child = node->u.d.children;
        while (child) {
            count_recursive(child, dirs, files, size);
            child = child->sibling;
        }
    } else {
        (*files)++;
        (*size) += node->u.f.size;
    }
}

void list_directory_detailed(void) {
    fs_node_t *current = fs_get_current_dir();
    
    if (!current) {
        printf("✗ No current directory\n");
        return;
    }
    
    if (!check_permission(current->uid, current->gid, current->mode, 0x4)) {
        printf("✗ Permission denied\n");
        return;
    }
    
    printf("\n--- Directory Listing (Detailed) ---\n");
    printf("Permissions  Owner      Name\n");
    printf("----------   --------   --------\n");
    
    fs_node_t *child = current->u.d.children;
    if (!child) {
        printf("(empty)\n");
        return;
    }
    
    while (child) {
        show_permissions(child);
        child = child->sibling;
    }
}

void count_files(void) {
    size_t files = 0;
    size_t dirs = 0;
    
    fs_node_t *current = fs_get_current_dir();
    fs_node_t *child = current->u.d.children;
    
    while (child) {
        if (child->type == NODE_FILE) {
            files++;
        } else {
            dirs++;
        }
        child = child->sibling;
    }
    
    printf("\n--- File Count ---\n");
    printf("Files: %zu\n", files);
    printf("Directories: %zu\n", dirs);
    printf("Total: %zu\n", files + dirs);
}

void show_disk_usage(void) {
    size_t total_files = 0;
    size_t total_dirs = 0;
    size_t total_size = 0;
    
    count_recursive(fs_root, &total_dirs, &total_files, &total_size);
    
    printf("\n--- Disk Usage ---\n");
    printf("Total directories: %zu\n", total_dirs);
    printf("Total files: %zu\n", total_files);
    printf("Total size: %zu bytes (%.2f KB)\n", total_size, total_size / 1024.0);
    printf("Node usage: %zu / %d\n", fs_node_count, MAX_NODES);
}

void show_file_info(void) {
    char name[32];
    
    if (read_line("File/Directory name: ", name, sizeof(name)) != 0) return;
    if (strlen(name) == 0) {
        printf("✗ Empty name\n");
        return;
    }
    
    fs_node_t *current = fs_get_current_dir();
    uint64_t nm = name_to_u64(name);
    fs_node_t *node = fs_find_child(current, nm);
    
    if (!node) {
        printf("✗ Not found\n");
        return;
    }
    
    printf("\n--- File Information ---\n");
    printf("Name: %s\n", name);
    printf("Type: %s\n", (node->type == NODE_DIR) ? "Directory" : "File");
    printf("Permissions: %03o\n", node->mode);
    printf("Owner: uid=%u, gid=%u\n", node->uid, node->gid);
    
    if (node->type == NODE_FILE) {
        printf("Size: %zu bytes\n", node->u.f.size);
    }
    
    char time_buf[64];
    strftime(time_buf, sizeof(time_buf), "%Y-%m-%d %H:%M:%S", localtime(&node->atime));
    printf("Access time: %s\n", time_buf);
    strftime(time_buf, sizeof(time_buf), "%Y-%m-%d %H:%M:%S", localtime(&node->mtime));
    printf("Modify time: %s\n", time_buf);
    strftime(time_buf, sizeof(time_buf), "%Y-%m-%d %H:%M:%S", localtime(&node->ctime));
    printf("Change time: %s\n", time_buf);
}

void run_demo(void) {
    printf("\n=== Running Filesystem Demo ===\n\n");

    printf("1. Creating directory 'testdir'...\n");
    if (fs_mkdir("testdir", 0755) == 0) {
        printf("   ✓ Success!\n");
    } else {
        printf("   ✗ Failed!\n");
    }

    printf("\n2. Listing root directory:\n");
    fs_ls();

    printf("\n3. Entering 'testdir'...\n");
    if (fs_cd_down("testdir") == 0) {
        printf("   ✓ Success!\n");
    } else {
        printf("   ✗ Failed!\n");
        return;
    }

    printf("\n4. Creating file 'test.txt'...\n");
    if (fs_touch("test.txt", 0644) == 0) {
        printf("   ✓ Success!\n");
    } else {
        printf("   ✗ Failed!\n");
    }

    printf("\n5. Writing to 'test.txt'...\n");
    if (fs_write("test.txt", "Hello World!") == 0) {
        printf("   ✓ Success!\n");
    } else {
        printf("   ✗ Failed!\n");
    }

    printf("\n6. Reading from 'test.txt'...\n");
    char buf[256];
    if (fs_read("test.txt", buf, sizeof(buf)) == 0) {
        printf("   Content: \"%s\"\n", buf);
    } else {
        printf("   ✗ Failed to read!\n");
    }

    printf("\n7. Listing 'testdir':\n");
    fs_ls();

    printf("\n8. Attempting to delete non-empty 'testdir' (should fail)...\n");
    fs_cd_up();
    if (fs_unlink("testdir") == 0) {
        printf("   ✗ Deleted (BUG - should have failed!)\n");
    } else {
        printf("   ✓ Correctly rejected\n");
    }

    printf("\n9. Cleaning up...\n");
    fs_cd_down("testdir");
    printf("   Deleting 'test.txt'...\n");
    if (fs_unlink("test.txt") == 0) {
        printf("   ✓ Success!\n");
    } else {
        printf("   ✗ Failed!\n");
    }

    fs_cd_up();
    printf("   Deleting 'testdir'...\n");
    if (fs_unlink("testdir") == 0) {
        printf("   ✓ Success!\n");
    } else {
        printf("   ✗ Failed!\n");
    }

    printf("\n10. Final root directory:\n");
    fs_ls();

    printf("\n=== Demo Complete ===\n");
}