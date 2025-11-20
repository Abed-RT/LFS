/**
 * @file main.c
 * @brief Interactive menu for LFS (Linux-like File System)
 * @author Abed Alnkib
 * @date 2024
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "source/lfs_api.h"
#include "source/fs_node.h"

#define MAX_INPUT 256

void print_separator(void) {
    printf("========================================\n");
}

void show_menu(void) {
    printf("\n");
    print_separator();
    printf("LFS - File System Menu\n");
    print_separator();
    printf("File Operations:\n");
    printf("  1.  List directory (ls)\n");
    printf("  2.  Create directory (mkdir)\n");
    printf("  3.  Create file (touch)\n");
    printf("  4.  Write to file\n");
    printf("  5.  Read file (cat)\n");
    printf("  6.  Remove file/directory (rm)\n");
    printf("  7.  Copy file/directory (cp)\n");
    printf("  8.  Move/rename (mv)\n");
    printf("\nNavigation:\n");
    printf("  9.  Change directory (cd)\n");
    printf("  10. Print working directory (pwd)\n");
    printf("  11. Change directory to parent (cd ..)\n");
    printf("\nPermissions:\n");
    printf("  12. Change permissions (chmod)\n");
    printf("  13. Change ownership (chown)\n");
    printf("  14. Show file info (stat)\n");
    printf("\nUser Management:\n");
    printf("  15. Switch user (chusr)\n");
    printf("  16. Add user (addusr)\n");
    printf("  17. Delete user (delusr)\n");
    printf("  18. Show current user (whoami)\n");
    printf("\nOther:\n");
    printf("  19. Truncate file\n");
    printf("  20. Run all tests\n");
    printf("  0.  Exit\n");
    print_separator();
    printf("Choice: ");
}

void cmd_ls(void) {
    char cwd[256];
    getcwd(cwd, sizeof(cwd));
    printf("\nDirectory: %s\n", cwd);
    printf("Contents:\n");

    node_t *dir = fs_cwd;
    if (!IS_DIR(dir->perm)) {
        printf("Error: Not a directory\n");
        return;
    }

    /* List subdirectories */
    node_t *child = dir->data.dir.first_subdir;
    while (child != NULL) {
        char name[MAX_NAME_LEN + 1];
        u64_to_name(child->name, name, sizeof(name));
        printf("  d %s/\n", name);
        child = child->next_sibling;
    }

    /* List files */
    child = dir->data.dir.first_file;
    while (child != NULL) {
        char name[MAX_NAME_LEN + 1];
        u64_to_name(child->name, name, sizeof(name));
        printf("  - %s (%u bytes)\n", name, child->size);
        child = child->next_sibling;
    }
}

void cmd_mkdir(void) {
    char name[MAX_INPUT];
    printf("Directory name: ");
    if (fgets(name, sizeof(name), stdin) == NULL) return;
    name[strcspn(name, "\n")] = 0;

    if (mkdir(name, PERM_755) == 0) {
        printf("✓ Directory created: %s\n", name);
    } else {
        printf("✗ Failed to create directory\n");
    }
}

void cmd_touch(void) {
    char name[MAX_INPUT];
    printf("File name: ");
    if (fgets(name, sizeof(name), stdin) == NULL) return;
    name[strcspn(name, "\n")] = 0;

    int fd = open(name, O_CREAT | O_WRONLY, PERM_644);
    if (fd >= 0) {
        close(fd);
        printf("✓ File created: %s\n", name);
    } else {
        printf("✗ Failed to create file\n");
    }
}

void cmd_write(void) {
    char name[MAX_INPUT];
    char data[1024];

    printf("File name: ");
    if (fgets(name, sizeof(name), stdin) == NULL) return;
    name[strcspn(name, "\n")] = 0;

    printf("Content (end with empty line):\n");
    data[0] = '\0';
    char line[256];
    while (fgets(line, sizeof(line), stdin)) {
        if (line[0] == '\n') break;
        strncat(data, line, sizeof(data) - strlen(data) - 1);
    }

    int fd = open(name, O_CREAT | O_WRONLY | O_TRUNC, PERM_644);
    if (fd >= 0) {
        ssize_t written = write(fd, data, strlen(data));
        close(fd);
        printf("✓ Wrote %zd bytes to %s\n", written, name);
    } else {
        printf("✗ Failed to write file\n");
    }
}

void cmd_read(void) {
    char name[MAX_INPUT];
    printf("File name: ");
    if (fgets(name, sizeof(name), stdin) == NULL) return;
    name[strcspn(name, "\n")] = 0;

    int fd = open(name, O_RDONLY, 0);
    if (fd >= 0) {
        char buf[4096];
        ssize_t nread = read(fd, buf, sizeof(buf) - 1);
        close(fd);

        if (nread > 0) {
            buf[nread] = '\0';
            printf("\n--- %s ---\n", name);
            printf("%s", buf);
            printf("--- EOF ---\n");
        } else {
            printf("File is empty\n");
        }
    } else {
        printf("✗ Failed to read file\n");
    }
}

void cmd_rm(void) {
    char name[MAX_INPUT];
    printf("File/directory name: ");
    if (fgets(name, sizeof(name), stdin) == NULL) return;
    name[strcspn(name, "\n")] = 0;

    if (rm(name) == 0) {
        printf("✓ Removed: %s\n", name);
    } else {
        printf("✗ Failed to remove\n");
    }
}

void cmd_copy(void) {
    char src[MAX_INPUT], dest[MAX_INPUT];

    printf("Source: ");
    if (fgets(src, sizeof(src), stdin) == NULL) return;
    src[strcspn(src, "\n")] = 0;

    printf("Destination: ");
    if (fgets(dest, sizeof(dest), stdin) == NULL) return;
    dest[strcspn(dest, "\n")] = 0;

    if (copy(src, dest) == 0) {
        printf("✓ Copied %s to %s\n", src, dest);
    } else {
        printf("✗ Failed to copy\n");
    }
}

void cmd_move(void) {
    char src[MAX_INPUT], dest[MAX_INPUT];

    printf("Source: ");
    if (fgets(src, sizeof(src), stdin) == NULL) return;
    src[strcspn(src, "\n")] = 0;

    printf("Destination: ");
    if (fgets(dest, sizeof(dest), stdin) == NULL) return;
    dest[strcspn(dest, "\n")] = 0;

    if (move(src, dest) == 0) {
        printf("✓ Moved %s to %s\n", src, dest);
    } else {
        printf("✗ Failed to move\n");
    }
}

void cmd_cd(void) {
    char path[MAX_INPUT];
    printf("Directory: ");
    if (fgets(path, sizeof(path), stdin) == NULL) return;
    path[strcspn(path, "\n")] = 0;

    if (chdir(path) == 0) {
        char cwd[256];
        getcwd(cwd, sizeof(cwd));
        printf("✓ Changed to: %s\n", cwd);
    } else {
        printf("✗ Failed to change directory\n");
    }
}

void cmd_pwd(void) {
    char cwd[256];
    if (getcwd(cwd, sizeof(cwd)) != NULL) {
        printf("Current directory: %s\n", cwd);
    }
}

void cmd_cd_up(void) {
    if (fs_cwd->parent != NULL) {
        fs_cwd = fs_cwd->parent;
        char cwd[256];
        getcwd(cwd, sizeof(cwd));
        printf("✓ Changed to: %s\n", cwd);
    } else {
        printf("Already at root\n");
    }
}

void cmd_chmod(void) {
    char path[MAX_INPUT];
    char perm_str[MAX_INPUT];

    printf("File/directory: ");
    if (fgets(path, sizeof(path), stdin) == NULL) return;
    path[strcspn(path, "\n")] = 0;

    printf("Permissions (octal, e.g., 644): ");
    if (fgets(perm_str, sizeof(perm_str), stdin) == NULL) return;

    uint16_t perm = (uint16_t)strtol(perm_str, NULL, 8);

    if (chmod(path, perm) == 0) {
        printf("✓ Changed permissions of %s to %03o\n", path, perm);
    } else {
        printf("✗ Failed to change permissions\n");
    }
}

void cmd_chown(void) {
    char path[MAX_INPUT];
    char uid_str[MAX_INPUT], gid_str[MAX_INPUT];

    printf("File/directory: ");
    if (fgets(path, sizeof(path), stdin) == NULL) return;
    path[strcspn(path, "\n")] = 0;

    printf("UID: ");
    if (fgets(uid_str, sizeof(uid_str), stdin) == NULL) return;

    printf("GID: ");
    if (fgets(gid_str, sizeof(gid_str), stdin) == NULL) return;

    uint8_t uid = (uint8_t)atoi(uid_str);
    uint8_t gid = (uint8_t)atoi(gid_str);

    if (chown(path, uid, gid) == 0) {
        printf("✓ Changed ownership of %s to UID=%u, GID=%u\n", path, uid, gid);
    } else {
        printf("✗ Failed to change ownership\n");
    }
}

void cmd_stat(void) {
    char path[MAX_INPUT];
    printf("File/directory: ");
    if (fgets(path, sizeof(path), stdin) == NULL) return;
    path[strcspn(path, "\n")] = 0;

    stat_t st;
    if (stat(path, &st) == 0) {
        char name[MAX_NAME_LEN + 1];
        u64_to_name(st.name, name, sizeof(name));

        printf("\nFile: %s\n", name);
        printf("  Type: %s\n", IS_DIR(st.perm) ? "Directory" : "File");
        printf("  Size: %u bytes\n", st.size);
        printf("  UID: %u, GID: %u\n", st.uid, st.gid);
        printf("  Permissions: %c%c%c%c%c%c%c%c%c%c (0%03o)\n",
               IS_DIR(st.perm) ? 'd' : '-',
               (st.perm & PERM_USER_R) ? 'r' : '-',
               (st.perm & PERM_USER_W) ? 'w' : '-',
               (st.perm & PERM_USER_X) ? 'x' : '-',
               (st.perm & PERM_GROUP_R) ? 'r' : '-',
               (st.perm & PERM_GROUP_W) ? 'w' : '-',
               (st.perm & PERM_GROUP_X) ? 'x' : '-',
               (st.perm & PERM_OTHER_R) ? 'r' : '-',
               (st.perm & PERM_OTHER_W) ? 'w' : '-',
               (st.perm & PERM_OTHER_X) ? 'x' : '-',
               st.perm & 0x1FF);
        printf("  Access time: %u.%09u\n", st.atime.seconds, st.atime.nanoseconds);
        printf("  Modify time: %u.%09u\n", st.mtime.seconds, st.mtime.nanoseconds);
        printf("  Change time: %u.%09u\n", st.ctime.seconds, st.ctime.nanoseconds);
    } else {
        printf("✗ Failed to stat\n");
    }
}

void cmd_chusr(void) {
    char uid_str[MAX_INPUT], gid_str[MAX_INPUT];

    printf("UID: ");
    if (fgets(uid_str, sizeof(uid_str), stdin) == NULL) return;

    printf("GID: ");
    if (fgets(gid_str, sizeof(gid_str), stdin) == NULL) return;

    uint8_t uid = (uint8_t)atoi(uid_str);
    uint8_t gid = (uint8_t)atoi(gid_str);

    if (chusr(uid, gid) == 0) {
        printf("✓ Switched to UID=%u, GID=%u\n", uid, gid);
    } else {
        printf("✗ Failed to switch user\n");
    }
}

void cmd_addusr(void) {
    char uid_str[MAX_INPUT], gid_str[MAX_INPUT];

    printf("UID: ");
    if (fgets(uid_str, sizeof(uid_str), stdin) == NULL) return;

    printf("GID: ");
    if (fgets(gid_str, sizeof(gid_str), stdin) == NULL) return;

    uint8_t uid = (uint8_t)atoi(uid_str);
    uint8_t gid = (uint8_t)atoi(gid_str);

    if (addusr(uid, gid) == 0) {
        printf("✓ Added user UID=%u, GID=%u\n", uid, gid);
    } else {
        printf("✗ Failed to add user\n");
    }
}

void cmd_delusr(void) {
    char uid_str[MAX_INPUT];

    printf("UID: ");
    if (fgets(uid_str, sizeof(uid_str), stdin) == NULL) return;

    uint8_t uid = (uint8_t)atoi(uid_str);

    if (delusr(uid) == 0) {
        printf("✓ Deleted user UID=%u\n", uid);
    } else {
        printf("✗ Failed to delete user\n");
    }
}

void cmd_whoami(void) {
    printf("Current user: UID=%u, GID=%u\n", fs_current_uid, fs_current_gid);
}

void cmd_truncate(void) {
    char path[MAX_INPUT];
    char size_str[MAX_INPUT];

    printf("File: ");
    if (fgets(path, sizeof(path), stdin) == NULL) return;
    path[strcspn(path, "\n")] = 0;

    printf("New size: ");
    if (fgets(size_str, sizeof(size_str), stdin) == NULL) return;

    uint32_t size = (uint32_t)atoi(size_str);

    if (truncate(path, size) == 0) {
        printf("✓ Truncated %s to %u bytes\n", path, size);
    } else {
        printf("✗ Failed to truncate\n");
    }
}

void run_tests(void);  /* Forward declaration */

int main(void) {
    printf("\n");
    print_separator();
    printf("LFS (Linux-like File System)\n");
    printf("POSIX-like API Implementation\n");
    print_separator();

    /* Initialize filesystem */
    if (init_fs() != 0) {
        printf("✗ Failed to initialize filesystem\n");
        return 1;
    }
    printf("✓ Filesystem initialized\n");
    printf("✓ Current user: UID=%u, GID=%u\n", fs_current_uid, fs_current_gid);

    /* Main loop */
    char choice[MAX_INPUT];
    while (1) {
        show_menu();

        if (fgets(choice, sizeof(choice), stdin) == NULL) {
            break;
        }

        int opt = atoi(choice);

        switch (opt) {
            case 0:
                printf("\nExiting...\n");
                return 0;
            case 1: cmd_ls(); break;
            case 2: cmd_mkdir(); break;
            case 3: cmd_touch(); break;
            case 4: cmd_write(); break;
            case 5: cmd_read(); break;
            case 6: cmd_rm(); break;
            case 7: cmd_copy(); break;
            case 8: cmd_move(); break;
            case 9: cmd_cd(); break;
            case 10: cmd_pwd(); break;
            case 11: cmd_cd_up(); break;
            case 12: cmd_chmod(); break;
            case 13: cmd_chown(); break;
            case 14: cmd_stat(); break;
            case 15: cmd_chusr(); break;
            case 16: cmd_addusr(); break;
            case 17: cmd_delusr(); break;
            case 18: cmd_whoami(); break;
            case 19: cmd_truncate(); break;
            case 20: run_tests(); break;
            default:
                printf("Invalid choice\n");
        }
    }

    return 0;
}

/* ========== Test Suite ========== */

void run_tests(void) {
    printf("\n");
    print_separator();
    printf("Running Test Suite\n");
    print_separator();

    /* Test 1: Create directories */
    printf("\n[Test 1] Creating directories...\n");
    mkdir("/test", PERM_755);
    mkdir("/test/dir1", PERM_755);
    mkdir("/test/dir2", PERM_755);
    printf("✓ Directories created\n");

    /* Test 2: Create and write file */
    printf("\n[Test 2] Creating and writing file...\n");
    int fd = open("/test/file1.txt", O_CREAT | O_WRONLY, PERM_644);
    if (fd >= 0) {
        const char *data = "Hello, LFS!\nThis is a test file.\n";
        write(fd, data, strlen(data));
        close(fd);
        printf("✓ File written\n");
    }

    /* Test 3: Read file */
    printf("\n[Test 3] Reading file...\n");
    fd = open("/test/file1.txt", O_RDONLY, 0);
    if (fd >= 0) {
        char buf[256];
        ssize_t nread = read(fd, buf, sizeof(buf) - 1);
        buf[nread] = '\0';
        printf("Content: %s", buf);
        close(fd);
        printf("✓ File read\n");
    }

    /* Test 4: Copy file */
    printf("\n[Test 4] Copying file...\n");
    if (copy("/test/file1.txt", "/test/file2.txt") == 0) {
        printf("✓ File copied\n");
    }

    /* Test 5: Permissions */
    printf("\n[Test 5] Testing permissions...\n");
    chmod("/test/file1.txt", PERM_600);
    stat_t st;
    stat("/test/file1.txt", &st);
    printf("✓ Permissions: 0%03o\n", st.perm & 0x1FF);

    /* Test 6: Large file (multiple blocks) */
    printf("\n[Test 6] Testing large file...\n");
    fd = open("/test/large.dat", O_CREAT | O_WRONLY, PERM_644);
    if (fd >= 0) {
        char data[1000];
        for (int i = 0; i < 1000; i++) {
            data[i] = 'A' + (i % 26);
        }
        write(fd, data, 1000);
        close(fd);

        fd = open("/test/large.dat", O_RDONLY, 0);
        char buf[1000];
        read(fd, buf, 1000);
        close(fd);

        bool ok = true;
        for (int i = 0; i < 1000; i++) {
            if (buf[i] != 'A' + (i % 26)) {
                ok = false;
                break;
            }
        }
        printf("✓ Large file test: %s\n", ok ? "PASS" : "FAIL");
    }

    printf("\n");
    print_separator();
    printf("Test Suite Complete\n");
    print_separator();
}
