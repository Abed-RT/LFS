/**
 * @file utils.c
 * @brief Implementation of utility functions
 */

#include "utils.h"
#include <stdio.h>
#include <string.h>
#include "../source/auth_layer.h"
#include "../source/fs_ops.h"
#include "../source/config.h"

/* Command history - REMOVED 'static' keyword */
char command_history[MAX_HISTORY][100];
int history_count = 0;

void clear_input(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

int read_line(const char *prompt, char *buf, size_t size) {
    printf("%s", prompt);
    if (fgets(buf, size, stdin) == NULL) {
        return -1;
    }
    size_t len = strlen(buf);
    if (len > 0 && buf[len-1] == '\n') {
        buf[len-1] = '\0';
    }
    return 0;
}

void add_to_history(const char *cmd) {
    if (history_count < MAX_HISTORY) {
        strncpy(command_history[history_count], cmd, 99);
        command_history[history_count][99] = '\0';
        history_count++;
    } else {
        for (int i = 0; i < MAX_HISTORY - 1; i++) {
            strncpy(command_history[i], command_history[i+1], 100);
        }
        strncpy(command_history[MAX_HISTORY-1], cmd, 99);
        command_history[MAX_HISTORY-1][99] = '\0';
    }
}

void u64_to_name(uint64_t name, char *buf, size_t bufsize) {
    size_t i;
    for (i = 0; i < bufsize - 1 && i < MAX_NAME_LEN; i++) {
        char ch = (char)((name >> (i * 8)) & 0xFF);
        if (!ch) break;
        buf[i] = ch;
    }
    buf[i] = '\0';
}

void get_pwd(char *path, size_t size) {
    fs_node_t *current = fs_get_current_dir();
    
    if (!current || current == fs_root) {
        strncpy(path, "/", size);
        return;
    }
    
    char temp[256] = "";
    fs_node_t *node = current;
    
    while (node && node != fs_root) {
        char name[MAX_NAME_LEN + 1];
        u64_to_name(node->name, name, sizeof(name));
        
        char new_temp[256];
        snprintf(new_temp, sizeof(new_temp), "/%s%s", name, temp);
        strncpy(temp, new_temp, sizeof(temp) - 1);
        temp[sizeof(temp) - 1] = '\0';
        
        node = node->parent;
    }
    
    if (temp[0] == '\0') {
        strncpy(path, "/", size);
    } else {
        strncpy(path, temp, size);
    }
    path[size - 1] = '\0';
}

void show_path(void) {
    char path[256];
    get_pwd(path, sizeof(path));
    printf("\n[Current Directory: %s] [User: uid=%u, gid=%u]\n", 
           path, auth_get_uid(), auth_get_gid());
}

void show_permissions(fs_node_t *node) {
    if (!node) return;
    
    char perms[11];
    perms[0] = (node->type == NODE_DIR) ? 'd' : '-';
    
    perms[1] = (node->mode & 0400) ? 'r' : '-';
    perms[2] = (node->mode & 0200) ? 'w' : '-';
    perms[3] = (node->mode & 0100) ? 'x' : '-';
    
    perms[4] = (node->mode & 0040) ? 'r' : '-';
    perms[5] = (node->mode & 0020) ? 'w' : '-';
    perms[6] = (node->mode & 0010) ? 'x' : '-';
    
    perms[7] = (node->mode & 0004) ? 'r' : '-';
    perms[8] = (node->mode & 0002) ? 'w' : '-';
    perms[9] = (node->mode & 0001) ? 'x' : '-';
    perms[10] = '\0';
    
    char name[MAX_NAME_LEN + 1];
    u64_to_name(node->name, name, sizeof(name));
    
    printf("%s  uid=%u  gid=%u  %s\n", perms, node->uid, node->gid, name);
}

void show_menu(void) {
    printf("\n========================================\n");
    show_path();
    printf("\n");
    printf("  1.  List directory (ls)\n");
    printf("  2.  Create directory (mkdir)\n");
    printf("  3.  Create file (touch)\n");
    printf("  4.  Write to file\n");
    printf("  5.  Read from file\n");
    printf("  6.  Delete file/directory (rm)\n");
    printf("  7.  Change to subdirectory (cd)\n");
    printf("  8.  Go to parent directory (cd ..)\n");
    printf("  9.  Run demo\n");
    printf("  10. Show current path (pwd)\n");
    printf("  11. List with permissions (ls -l)\n");
    printf("  12. Change permissions (chmod)\n");
    printf("  13. Show current user info\n");
    printf("  14. Change owner (chown)\n");
    printf("  15. Copy file (cp)\n");
    printf("  16. Move/Rename (mv)\n");
    printf("  18. Disk usage (du)\n");
    printf("  19. File info (stat)\n");
    printf("  21. Search in files (grep)\n");
    printf("  22. View file (cat)\n");
    printf("  23. Edit file (nano)\n");
    printf("  24. File count\n");
    printf("  30. Add user\n");
    printf("  31. Delete user\n");
    printf("  32. List users\n");
    printf("  36. System info\n");
    printf("  37. Clear screen\n");
    printf("  38. Command history\n");
    printf("  39. Help\n");
    printf("  40. About\n");
    printf("  41. Append to file\n");
    printf("  42. Head (first N lines)\n");
    printf("  43. Tail (last N lines)\n");
    printf("  44. Word count (wc)\n");
    printf("  45. Compare files (diff)\n");
    printf("  46. Concatenate files\n");
    printf("  0.  Exit\n");
    printf("\nChoice: ");
}