/**
 * @file system_ops.c
 * @brief Implementation of system information and utility functions
 */

#include "system_ops.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include "../source/config.h"
#include "../source/fs_node.h"

/* No need for extern declarations - they're in utils.h now */

void show_system_info(void) {
    printf("\n========================================\n");
    printf("        FILESYSTEM INFORMATION\n");
    printf("========================================\n");
    printf("Max files: %d\n", MAX_FILES);
    printf("Max directories: %d\n", MAX_DIRS);
    printf("Max nodes: %d\n", MAX_NODES);
    printf("Max file size: %d bytes (%.2f KB)\n", MAX_FILE_SIZE, MAX_FILE_SIZE / 1024.0);
    printf("Max name length: %d characters\n", MAX_NAME_LEN);
    printf("Current node usage: %zu / %d\n", fs_node_count, MAX_NODES);
    printf("Node usage: %.1f%%\n", (fs_node_count * 100.0) / MAX_NODES);
}

void clear_screen(void) {
    #ifdef _WIN32
        int ret = system("cls");
    #else
        int ret = system("clear");
    #endif
    (void)ret; /* Suppress unused warning */
    printf("Screen cleared.\n");
}

void show_history(void) {
    printf("\n--- Command History ---\n");
    if (history_count == 0) {
        printf("(empty)\n");
        return;
    }
    
    for (int i = 0; i < history_count; i++) {
        printf("%3d: %s\n", i + 1, command_history[i]);
    }
}

void show_help(void) {
    printf("\n========================================\n");
    printf("           COMMAND HELP\n");
    printf("========================================\n");
    printf("\nFile Operations:\n");
    printf("  1.  ls         - List directory contents\n");
    printf("  3.  touch      - Create new file\n");
    printf("  4.  write      - Write data to file\n");
    printf("  5.  read       - Read file contents\n");
    printf("  6.  rm         - Delete file/directory\n");
    printf("  15. cp         - Copy file\n");
    printf("  16. mv         - Move/rename file\n");
    printf("  22. cat        - View file\n");
    printf("  23. edit       - Edit file\n");
    printf("  41. append     - Append to file\n");
    printf("  42. head       - Show first N lines\n");
    printf("  43. tail       - Show last N lines\n");
    printf("  44. wc         - Word count\n");
    printf("  45. diff       - Compare files\n");
    printf("  46. concat     - Concatenate files\n");
    printf("\nDirectory Operations:\n");
    printf("  2.  mkdir      - Create directory\n");
    printf("  7.  cd         - Change directory\n");
    printf("  8.  cd ..      - Go to parent\n");
    printf("  10. pwd        - Show current path\n");
    printf("  24. count      - Count files/directories\n");
    printf("\nPermissions:\n");
    printf("  11. ls -l      - List with permissions\n");
    printf("  12. chmod      - Change permissions\n");
    printf("  14. chown      - Change owner\n");
    printf("\nInformation:\n");
    printf("  13. whoami     - Show user info\n");
    printf("  18. du         - Disk usage\n");
    printf("  19. stat       - File information\n");
    printf("  36. sysinfo    - System information\n");
    printf("\nSearch:\n");
    printf("  21. grep       - Search in files\n");
    printf("\nUser Management:\n");
    printf("  30. adduser    - Add new user (root only)\n");
    printf("  31. deluser    - Delete user (root only)\n");
    printf("  32. users      - List users\n");
    printf("\nSystem:\n");
    printf("  9.  demo       - Run demonstration\n");
    printf("  37. clear      - Clear screen\n");
    printf("  38. history    - Show command history\n");
    printf("  39. help       - Show this help\n");
    printf("  40. about      - About this program\n");
    printf("  0.  exit       - Exit program\n");
    printf("\n========================================\n");
}

void show_about(void) {
    printf("\n========================================\n");
    printf("     Simple Filesystem v1.0\n");
    printf("========================================\n");
    printf("An in-memory filesystem implementation\n");
    printf("with UNIX-style permissions.\n");
    printf("\nFeatures:\n");
    printf("  • User authentication\n");
    printf("  • File and directory operations\n");
    printf("  • Permission management (chmod/chown)\n");
    printf("  • Multi-user support\n");
    printf("  • Text file editing\n");
    printf("  • File searching (grep)\n");
    printf("  • Command history\n");
    printf("  • Comprehensive file utilities\n");
    printf("\nAuthor: Abed Alnkib\n");
    printf("Date: 2025\n");
    printf("Version: 1.0.0\n");
    printf("\n========================================\n");
}