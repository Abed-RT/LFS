/**
 * @file main.c
 * @brief Main entry point for the filesystem application
 * @author Filesystem Project
 * @date 2024
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "source/auth_layer.h"
#include "source/fs_ops.h"
#include "api/utils.h"
#include "api/file_ops.h"
#include "api/dir_ops.h"
#include "api/permission_ops.h"
#include "api/user_ops.h"
#include "api/system_ops.h"

/**
 * @brief Main function - Entry point of the program
 * 
 * Handles user login, filesystem initialization, and main menu loop.
 * 
 * @return 0 on success, 1 on failure
 */
int main(void) {
    char user[32], pass[32];
    char choice[10];
    char name[32];
    char data[256];
    char buf[512];

    printf("========================================\n");
    printf("  Simple Filesystem - Interactive Mode\n");
    printf("========================================\n\n");

    /* Login */
    if (read_line("Username: ", user, sizeof(user)) != 0) {
        fprintf(stderr, "Error reading username\n");
        return 1;
    }

    if (read_line("Password: ", pass, sizeof(pass)) != 0) {
        fprintf(stderr, "Error reading password\n");
        return 1;
    }

    /* Initialize authentication */
    auth_init();
    if (!auth_login(user, pass)) {
        printf("\n✗ Login failed - invalid credentials\n");
        return 1;
    }

    printf("\n✓ Login successful!\n");
    printf("Logged in as: %s (uid=%u, gid=%u)\n", user, auth_get_uid(), auth_get_gid());

    /* Initialize filesystem */
    if (fs_init() != 0) {
        printf("\n✗ Failed to initialize filesystem\n");
        return 1;
    }
    printf("✓ Filesystem initialized\n");

    /* Main menu loop */
    while (1) {
        show_menu();
        
        if (fgets(choice, sizeof(choice), stdin) == NULL) {
            break;
        }

        int opt = atoi(choice);
        
        /* Add to history */
        char cmd_name[50] = "";
        switch(opt) {
            case 1: strcpy(cmd_name, "ls"); break;
            case 2: strcpy(cmd_name, "mkdir"); break;
            case 3: strcpy(cmd_name, "touch"); break;
            case 4: strcpy(cmd_name, "write"); break;
            case 5: strcpy(cmd_name, "read"); break;
            case 6: strcpy(cmd_name, "rm"); break;
            case 7: strcpy(cmd_name, "cd"); break;
            case 8: strcpy(cmd_name, "cd .."); break;
            case 9: strcpy(cmd_name, "demo"); break;
            case 10: strcpy(cmd_name, "pwd"); break;
            case 11: strcpy(cmd_name, "ls -l"); break;
            case 12: strcpy(cmd_name, "chmod"); break;
            case 13: strcpy(cmd_name, "whoami"); break;
            case 14: strcpy(cmd_name, "chown"); break;
            case 15: strcpy(cmd_name, "cp"); break;
            case 16: strcpy(cmd_name, "mv"); break;
            case 18: strcpy(cmd_name, "du"); break;
            case 19: strcpy(cmd_name, "stat"); break;
            case 21: strcpy(cmd_name, "grep"); break;
            case 22: strcpy(cmd_name, "cat"); break;
            case 23: strcpy(cmd_name, "edit"); break;
            case 24: strcpy(cmd_name, "count"); break;
            case 30: strcpy(cmd_name, "adduser"); break;
            case 31: strcpy(cmd_name, "deluser"); break;
            case 32: strcpy(cmd_name, "users"); break;
            case 36: strcpy(cmd_name, "sysinfo"); break;
            case 37: strcpy(cmd_name, "clear"); break;
            case 38: strcpy(cmd_name, "history"); break;
            case 39: strcpy(cmd_name, "help"); break;
            case 40: strcpy(cmd_name, "about"); break;
            case 41: strcpy(cmd_name, "append"); break;
            case 42: strcpy(cmd_name, "head"); break;
            case 43: strcpy(cmd_name, "tail"); break;
            case 44: strcpy(cmd_name, "wc"); break;
            case 45: strcpy(cmd_name, "diff"); break;
            case 46: strcpy(cmd_name, "concat"); break;
        }
        if (cmd_name[0]) add_to_history(cmd_name);

        switch (opt) {
            case 0:
                printf("\nExiting...\n");
                return 0;

            case 1: /* List directory */
                printf("\n--- Directory Listing ---\n");
                if (fs_ls() != 0) {
                    printf("✗ Failed to list directory\n");
                }
                break;

            case 2: /* Create directory */
                if (read_line("Directory name: ", name, sizeof(name)) != 0) break;
                if (strlen(name) == 0) {
                    printf("✗ Empty name\n");
                    break;
                }
                printf("Creating directory '%s'...\n", name);
                if (fs_mkdir(name, 0755) == 0) {
                    printf("✓ Directory created successfully\n");
                } else {
                    printf("✗ Failed to create directory\n");
                }
                break;

            case 3: /* Create file */
                if (read_line("File name: ", name, sizeof(name)) != 0) break;
                if (strlen(name) == 0) {
                    printf("✗ Empty name\n");
                    break;
                }
                printf("Creating file '%s'...\n", name);
                if (fs_touch(name, 0644) == 0) {
                    printf("✓ File created successfully\n");
                } else {
                    printf("✗ Failed to create file\n");
                }
                break;

            case 4: /* Write to file */
                if (read_line("File name: ", name, sizeof(name)) != 0) break;
                if (strlen(name) == 0) {
                    printf("✗ Empty name\n");
                    break;
                }
                if (read_line("Data to write: ", data, sizeof(data)) != 0) break;
                printf("Writing to '%s'...\n", name);
                if (fs_write(name, data) == 0) {
                    printf("✓ Data written successfully\n");
                } else {
                    printf("✗ Failed to write data\n");
                }
                break;

            case 5: /* Read from file */
                if (read_line("File name: ", name, sizeof(name)) != 0) break;
                if (strlen(name) == 0) {
                    printf("✗ Empty name\n");
                    break;
                }
                printf("Reading from '%s'...\n", name);
                if (fs_read(name, buf, sizeof(buf)) == 0) {
                    printf("\n--- File Contents ---\n");
                    printf("%s\n", buf);
                    printf("--- End ---\n");
                } else {
                    printf("✗ Failed to read file\n");
                }
                break;

            case 6: /* Delete */
                if (read_line("Name to delete: ", name, sizeof(name)) != 0) break;
                if (strlen(name) == 0) {
                    printf("✗ Empty name\n");
                    break;
                }
                printf("Deleting '%s'...\n", name);
                if (fs_unlink(name) == 0) {
                    printf("✓ Deleted successfully\n");
                } else {
                    printf("✗ Failed to delete (may be non-empty directory)\n");
                }
                break;

            case 7: /* Change directory */
                if (read_line("Directory name: ", name, sizeof(name)) != 0) break;
                if (strlen(name) == 0) {
                    printf("✗ Empty name\n");
                    break;
                }
                printf("Changing to directory '%s'...\n", name);
                if (fs_cd_down(name) == 0) {
                    printf("✓ Changed directory\n");
                } else {
                    printf("✗ Failed to change directory\n");
                }
                break;

            case 8: /* Parent directory */
                printf("Going to parent directory...\n");
                if (fs_cd_up() == 0) {
                    printf("✓ Changed to parent directory\n");
                } else {
                    printf("✗ Already at root directory\n");
                }
                break;

            case 9: /* Run demo */
                run_demo();
                printf("\nPress Enter to continue...");
                getchar();
                break;

            case 10: /* Show current path (pwd) */
                {
                    char path[256];
                    get_pwd(path, sizeof(path));
                    printf("\nCurrent directory: %s\n", path);
                }
                break;

            case 11: /* List with permissions */
                list_directory_detailed();
                break;

            case 12: /* Change permissions */
                change_permissions();
                break;

            case 13: /* Show user info */
                show_user_info();
                break;

            case 14: /* Change owner */
                change_owner();
                break;

            case 15: /* Copy file */
                copy_file();
                break;

            case 16: /* Move/Rename */
                move_file();
                break;

            case 18: /* Disk usage */
                show_disk_usage();
                break;

            case 19: /* File info */
                show_file_info();
                break;

            case 21: /* Search in files */
                grep_files();
                break;

            case 22: /* View file */
                view_file();
                break;

            case 23: /* Edit file */
                edit_file();
                break;

            case 24: /* File count */
                count_files();
                break;

            case 30: /* Add user */
                add_user_cmd();
                break;

            case 31: /* Delete user */
                delete_user_cmd();
                break;

            case 32: /* List users */
                list_users();
                break;

            case 36: /* System info */
                show_system_info();
                break;

            case 37: /* Clear screen */
                clear_screen();
                break;

            case 38: /* Command history */
                show_history();
                break;

            case 39: /* Help */
                show_help();
                break;

            case 40: /* About */
                show_about();
                break;

            case 41: /* Append to file */
                append_to_file();
                break;

            case 42: /* Head */
                show_head();
                break;

            case 43: /* Tail */
                show_tail();
                break;

            case 44: /* Word count */
                word_count();
                break;

            case 45: /* Compare files */
                compare_files();
                break;

            case 46: /* Concatenate files */
                concatenate_files();
                break;

            default:
                printf("\n✗ Invalid choice. Please try again.\n");
                break;
        }
    }

    return 0;
}