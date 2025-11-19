/**
 * @file main.c
 * @brief Test/Demo program for LFS (Linux-like File System)
 * @author Abed Alnkib
 * @date 2024
 */

#include <stdio.h>
#include <string.h>
#include "source/lfs_api.h"
#include "source/fs_node.h"

void print_separator(void) {
    printf("========================================\n");
}

void print_test(const char *test_name) {
    printf("\n");
    print_separator();
    printf("TEST: %s\n", test_name);
    print_separator();
}

void test_init(void) {
    print_test("Filesystem Initialization");

    if (init_fs() == 0) {
        printf("✓ Filesystem initialized successfully\n");
        printf("  Root directory created\n");
        printf("  Current user: UID=%d, GID=%d\n", fs_current_uid, fs_current_gid);
    } else {
        printf("✗ Failed to initialize filesystem\n");
    }
}

void test_directory_operations(void) {
    print_test("Directory Operations");

    /* Create directories */
    printf("\n1. Creating directories...\n");
    if (mkdir("/home", PERM_755) == 0) {
        printf("   ✓ Created /home\n");
    }
    if (mkdir("/usr", PERM_755) == 0) {
        printf("   ✓ Created /usr\n");
    }
    if (mkdir("/tmp", PERM_755) == 0) {
        printf("   ✓ Created /tmp\n");
    }

    /* Change directory */
    printf("\n2. Changing directory...\n");
    if (chdir("/home") == 0) {
        char cwd[256];
        getcwd(cwd, sizeof(cwd));
        printf("   ✓ Changed to: %s\n", cwd);
    }

    /* Create subdirectory */
    if (mkdir("user", PERM_755) == 0) {
        printf("   ✓ Created /home/user\n");
    }

    chdir("/home/user");
    char cwd[256];
    getcwd(cwd, sizeof(cwd));
    printf("   ✓ Current directory: %s\n", cwd);
}

void test_file_operations(void) {
    print_test("File Operations");

    /* Create and write file */
    printf("\n1. Creating and writing file...\n");
    int fd = open("/home/user/test.txt", O_CREAT | O_WRONLY, PERM_644);
    if (fd >= 0) {
        const char *data = "Hello, World!\nThis is a test file.\n";
        ssize_t written = write(fd, data, strlen(data));
        printf("   ✓ Wrote %zd bytes to /home/user/test.txt\n", written);
        close(fd);
    }

    /* Read file */
    printf("\n2. Reading file...\n");
    fd = open("/home/user/test.txt", O_RDONLY, 0);
    if (fd >= 0) {
        char buf[256];
        ssize_t nread = read(fd, buf, sizeof(buf) - 1);
        if (nread > 0) {
            buf[nread] = '\0';
            printf("   ✓ Read %zd bytes:\n", nread);
            printf("   ---\n");
            printf("   %s", buf);
            printf("   ---\n");
        }
        close(fd);
    }

    /* Test seek and rewind */
    printf("\n3. Testing seek operations...\n");
    fd = open("/home/user/test.txt", O_RDONLY, 0);
    if (fd >= 0) {
        seek(fd, 7, SEEK_SET);
        char buf[10];
        read(fd, buf, 5);
        buf[5] = '\0';
        printf("   ✓ Seek to offset 7, read: '%s'\n", buf);

        lfs_rewind(fd);
        read(fd, buf, 5);
        buf[5] = '\0';
        printf("   ✓ After lfs_rewind, read: '%s'\n", buf);
        close(fd);
    }
}

void test_stat(void) {
    print_test("Stat Operations");

    stat_t st;
    if (stat("/home/user/test.txt", &st) == 0) {
        char name_str[MAX_NAME_LEN + 1];
        u64_to_name(st.name, name_str, sizeof(name_str));

        printf("File: %s\n", name_str);
        printf("  Size: %u bytes\n", st.size);
        printf("  UID: %u, GID: %u\n", st.uid, st.gid);
        printf("  Permissions: 0%03o\n", st.perm & 0x1FF);
        printf("  Access time: %u.%09u\n", st.atime.seconds, st.atime.nanoseconds);
        printf("  Modify time: %u.%09u\n", st.mtime.seconds, st.mtime.nanoseconds);
        printf("  Change time: %u.%09u\n", st.ctime.seconds, st.ctime.nanoseconds);
    }
}

void test_permissions(void) {
    print_test("Permission Operations");

    /* Test chmod */
    printf("\n1. Testing chmod...\n");
    if (chmod("/home/user/test.txt", PERM_600) == 0) {
        printf("   ✓ Changed permissions to 0600\n");

        stat_t st;
        stat("/home/user/test.txt", &st);
        printf("   New permissions: 0%03o\n", st.perm & 0x1FF);
    }

    /* Test chown (root only) */
    printf("\n2. Testing chown (as root)...\n");
    if (chown("/home/user/test.txt", 0, 0) == 0) {
        printf("   ✓ Changed ownership to UID=0, GID=0\n");
    }
}

void test_copy_move(void) {
    print_test("Copy and Move Operations");

    /* Test copy */
    printf("\n1. Testing copy...\n");
    if (copy("/home/user/test.txt", "/tmp/test_copy.txt") == 0) {
        printf("   ✓ Copied /home/user/test.txt to /tmp/test_copy.txt\n");

        /* Verify copy */
        stat_t st;
        if (stat("/tmp/test_copy.txt", &st) == 0) {
            printf("   ✓ Copy verified (size: %u bytes)\n", st.size);
        }
    }

    /* Test rename */
    printf("\n2. Testing rename...\n");
    if (rename("/tmp/test_copy.txt", "/tmp/renamed.txt") == 0) {
        printf("   ✓ Renamed /tmp/test_copy.txt to /tmp/renamed.txt\n");
    }

    /* Test move */
    printf("\n3. Testing move...\n");
    if (move("/tmp/renamed.txt", "/home/user/moved.txt") == 0) {
        printf("   ✓ Moved /tmp/renamed.txt to /home/user/moved.txt\n");
    }
}

void test_truncate(void) {
    print_test("Truncate Operation");

    /* Get original size */
    stat_t st;
    stat("/home/user/test.txt", &st);
    printf("Original file size: %u bytes\n", st.size);

    /* Truncate to smaller size */
    if (truncate("/home/user/test.txt", 13) == 0) {
        printf("✓ Truncated to 13 bytes\n");

        stat("/home/user/test.txt", &st);
        printf("New file size: %u bytes\n", st.size);

        /* Read truncated content */
        int fd = open("/home/user/test.txt", O_RDONLY, 0);
        if (fd >= 0) {
            char buf[256];
            ssize_t nread = read(fd, buf, sizeof(buf) - 1);
            buf[nread] = '\0';
            printf("Content: '%s'\n", buf);
            close(fd);
        }
    }
}

void test_remove(void) {
    print_test("Remove Operations");

    printf("\n1. Removing file...\n");
    if (rm("/home/user/moved.txt") == 0) {
        printf("   ✓ Removed /home/user/moved.txt\n");
    }

    printf("\n2. Removing directory (recursive)...\n");
    if (rm("/usr") == 0) {
        printf("   ✓ Removed /usr\n");
    }
}

void test_user_management(void) {
    print_test("User Management");

    /* Add new user */
    printf("\n1. Adding new user...\n");
    if (addusr(100, 100) == 0) {
        printf("   ✓ Added user UID=100, GID=100\n");
    }

    /* Switch user */
    printf("\n2. Switching user...\n");
    if (chusr(100, 100) == 0) {
        printf("   ✓ Switched to UID=100, GID=100\n");
        printf("   Current user: UID=%d, GID=%d\n", fs_current_uid, fs_current_gid);
    }

    /* Test permission check (should fail for write) */
    printf("\n3. Testing permission enforcement...\n");
    int fd = open("/home/user/test.txt", O_WRONLY, 0);
    if (fd < 0) {
        printf("   ✓ Write denied (permissions: 0600, owner: UID=0)\n");
    } else {
        printf("   ✗ Write should have been denied\n");
        close(fd);
    }

    /* Switch back to root */
    chusr(0, 0);
    printf("   ✓ Switched back to root (UID=0, GID=0)\n");
}

void test_large_file(void) {
    print_test("Large File Test (Multiple Blocks)");

    /* Create large file that spans multiple blocks */
    printf("\nCreating file with 1000 bytes...\n");
    int fd = open("/tmp/large.txt", O_CREAT | O_WRONLY, PERM_644);
    if (fd >= 0) {
        char data[1000];
        for (int i = 0; i < 1000; i++) {
            data[i] = 'A' + (i % 26);
        }

        ssize_t written = write(fd, data, 1000);
        printf("✓ Wrote %zd bytes\n", written);
        close(fd);

        /* Read back */
        fd = open("/tmp/large.txt", O_RDONLY, 0);
        if (fd >= 0) {
            char buf[1000];
            ssize_t nread = read(fd, buf, 1000);
            printf("✓ Read back %zd bytes\n", nread);

            /* Verify data */
            bool correct = true;
            for (int i = 0; i < 1000; i++) {
                if (buf[i] != 'A' + (i % 26)) {
                    correct = false;
                    break;
                }
            }
            printf("%s Data verification %s\n",
                   correct ? "✓" : "✗",
                   correct ? "passed" : "failed");
            close(fd);
        }
    }
}

int main(void) {
    printf("\n");
    print_separator();
    printf("LFS (Linux-like File System) Demo\n");
    printf("POSIX-like API Implementation\n");
    print_separator();

    /* Run all tests */
    test_init();
    test_directory_operations();
    test_file_operations();
    test_stat();
    test_permissions();
    test_copy_move();
    test_truncate();
    test_remove();
    test_user_management();
    test_large_file();

    printf("\n");
    print_separator();
    printf("All tests completed!\n");
    print_separator();
    printf("\n");

    return 0;
}
