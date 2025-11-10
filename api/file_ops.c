/**
 * @file file_ops.c
 * @brief Implementation of file operations
 */

#include "file_ops.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h> 
#include <string.h>
#include <ctype.h>
#include "../source/fs_ops.h"
#include "../source/fs_node.h"
#include "../source/config.h"

void copy_file(void) {
    char src[32], dest[32];
    
    if (read_line("Source file: ", src, sizeof(src)) != 0) return;
    if (strlen(src) == 0) {
        printf("✗ Empty source name\n");
        return;
    }
    
    if (read_line("Destination file: ", dest, sizeof(dest)) != 0) return;
    if (strlen(dest) == 0) {
        printf("✗ Empty destination name\n");
        return;
    }
    
    char buf[MAX_FILE_SIZE];
    if (fs_read(src, buf, sizeof(buf)) != 0) {
        printf("✗ Failed to read source file\n");
        return;
    }
    
    fs_node_t *current = fs_get_current_dir();
    uint64_t src_nm = name_to_u64(src);
    fs_node_t *src_node = fs_find_child(current, src_nm);
    
    if (!src_node || src_node->type != NODE_FILE) {
        printf("✗ Source is not a file\n");
        return;
    }
    
    if (fs_touch(dest, src_node->mode) != 0) {
        printf("✗ Failed to create destination file\n");
        return;
    }
    
    if (fs_write(dest, buf) != 0) {
        printf("✗ Failed to write to destination\n");
        fs_unlink(dest);
        return;
    }
    
    printf("✓ File copied successfully\n");
}

void move_file(void) {
    char src[32], dest[32];
    
    if (read_line("Source name: ", src, sizeof(src)) != 0) return;
    if (strlen(src) == 0) {
        printf("✗ Empty source name\n");
        return;
    }
    
    if (read_line("Destination name: ", dest, sizeof(dest)) != 0) return;
    if (strlen(dest) == 0) {
        printf("✗ Empty destination name\n");
        return;
    }
    
    fs_node_t *current = fs_get_current_dir();
    uint64_t src_nm = name_to_u64(src);
    fs_node_t *src_node = fs_find_child(current, src_nm);
    
    if (!src_node) {
        printf("✗ Source not found\n");
        return;
    }
    
    uint64_t dest_nm = name_to_u64(dest);
    if (fs_find_child(current, dest_nm)) {
        printf("✗ Destination already exists\n");
        return;
    }
    
    src_node->name = dest_nm;
    printf("✓ Renamed/moved successfully\n");
}

void view_file(void) {
    char name[32];
    
    if (read_line("File name: ", name, sizeof(name)) != 0) return;
    if (strlen(name) == 0) {
        printf("✗ Empty name\n");
        return;
    }
    
    char buf[MAX_FILE_SIZE];
    if (fs_read(name, buf, sizeof(buf)) == 0) {
        printf("\n--- File: %s ---\n", name);
        printf("%s\n", buf);
        printf("--- End ---\n");
    } else {
        printf("✗ Failed to read file\n");
    }
}

void edit_file(void) {
    char name[32];
    
    if (read_line("File name: ", name, sizeof(name)) != 0) return;
    if (strlen(name) == 0) {
        printf("✗ Empty name\n");
        return;
    }
    
    fs_node_t *current = fs_get_current_dir();
    uint64_t nm = name_to_u64(name);
    fs_node_t *node = fs_find_child(current, nm);
    
    if (node && node->type == NODE_FILE) {
        char buf[MAX_FILE_SIZE];
        if (fs_read(name, buf, sizeof(buf)) == 0) {
            printf("\nCurrent content:\n%s\n\n", buf);
        }
    }
    
    printf("Enter new content (empty line to finish):\n");
    char content[MAX_FILE_SIZE] = "";
    char line[256];
    
    while (1) {
        if (fgets(line, sizeof(line), stdin) == NULL) break;
        if (line[0] == '\n') break;
        
        if (strlen(content) + strlen(line) < MAX_FILE_SIZE) {
            strcat(content, line);
        } else {
            printf("✗ Content too large\n");
            return;
        }
    }
    
    size_t len = strlen(content);
    if (len > 0 && content[len-1] == '\n') {
        content[len-1] = '\0';
    }
    
    if (fs_write(name, content) == 0) {
        printf("✓ File saved successfully\n");
    } else {
        printf("✗ Failed to save file\n");
    }
}

void append_to_file(void) {
    char name[32], data[256];
    
    if (read_line("File name: ", name, sizeof(name)) != 0) return;
    if (strlen(name) == 0) {
        printf("✗ Empty name\n");
        return;
    }
    
    char existing[MAX_FILE_SIZE] = "";
    fs_read(name, existing, sizeof(existing));
    
    if (read_line("Data to append: ", data, sizeof(data)) != 0) return;
    
    if (strlen(existing) + strlen(data) >= MAX_FILE_SIZE) {
        printf("✗ File would be too large\n");
        return;
    }
    
    strcat(existing, data);
    
    if (fs_write(name, existing) == 0) {
        printf("✓ Data appended successfully\n");
    } else {
        printf("✗ Failed to append data\n");
    }
}

void show_head(void) {
    char name[32], lines_str[10];
    
    if (read_line("File name: ", name, sizeof(name)) != 0) return;
    if (read_line("Number of lines (default 10): ", lines_str, sizeof(lines_str)) != 0) return;
    
    int lines = lines_str[0] ? atoi(lines_str) : 10;
    
    char buf[MAX_FILE_SIZE];
    if (fs_read(name, buf, sizeof(buf)) != 0) {
        printf("✗ Failed to read file\n");
        return;
    }
    
    printf("\n--- First %d lines ---\n", lines);
    char *line = strtok(buf, "\n");
    int count = 0;
    
    while (line && count < lines) {
        printf("%s\n", line);
        line = strtok(NULL, "\n");
        count++;
    }
}

void show_tail(void) {
    char name[32], lines_str[10];
    
    if (read_line("File name: ", name, sizeof(name)) != 0) return;
    if (read_line("Number of lines (default 10): ", lines_str, sizeof(lines_str)) != 0) return;
    
    int lines = lines_str[0] ? atoi(lines_str) : 10;
    
    char buf[MAX_FILE_SIZE];
    if (fs_read(name, buf, sizeof(buf)) != 0) {
        printf("✗ Failed to read file\n");
        return;
    }
    
    char temp[MAX_FILE_SIZE];
    strncpy(temp, buf, sizeof(temp) - 1);
    temp[sizeof(temp) - 1] = '\0';
    
    int total = 0;
    char *line = strtok(temp, "\n");
    while (line) {
        total++;
        line = strtok(NULL, "\n");
    }
    
    int start = total > lines ? total - lines : 0;
    printf("\n--- Last %d lines ---\n", lines);
    
    line = strtok(buf, "\n");
    int count = 0;
    
    while (line) {
        if (count >= start) {
            printf("%s\n", line);
        }
        line = strtok(NULL, "\n");
        count++;
    }
}

void word_count(void) {
    char name[32];
    
    if (read_line("File name: ", name, sizeof(name)) != 0) return;
    
    char buf[MAX_FILE_SIZE];
    if (fs_read(name, buf, sizeof(buf)) != 0) {
        printf("✗ Failed to read file\n");
        return;
    }
    
    int lines = 0, words = 0, chars = 0;
    int in_word = 0;
    
    for (char *p = buf; *p; p++) {
        chars++;
        if (*p == '\n') lines++;
        
        if (isspace((unsigned char)*p)) {
            in_word = 0;
        } else if (!in_word) {
            in_word = 1;
            words++;
        }
    }
    
    printf("\n--- Word Count ---\n");
    printf("Lines: %d\n", lines);
    printf("Words: %d\n", words);
    printf("Characters: %d\n", chars);
}

void compare_files(void) {
    char file1[32], file2[32];
    
    if (read_line("First file: ", file1, sizeof(file1)) != 0) return;
    if (read_line("Second file: ", file2, sizeof(file2)) != 0) return;
    
    char buf1[MAX_FILE_SIZE], buf2[MAX_FILE_SIZE];
    
    if (fs_read(file1, buf1, sizeof(buf1)) != 0) {
        printf("✗ Failed to read first file\n");
        return;
    }
    
    if (fs_read(file2, buf2, sizeof(buf2)) != 0) {
        printf("✗ Failed to read second file\n");
        return;
    }
    
    if (strcmp(buf1, buf2) == 0) {
        printf("✓ Files are identical\n");
    } else {
        printf("✗ Files are different\n");
        printf("\nFirst file:\n%s\n", buf1);
        printf("\nSecond file:\n%s\n", buf2);
    }
}

void concatenate_files(void) {
    char file1[32], file2[32], dest[32];
    
    if (read_line("First file: ", file1, sizeof(file1)) != 0) return;
    if (read_line("Second file: ", file2, sizeof(file2)) != 0) return;
    if (read_line("Destination file: ", dest, sizeof(dest)) != 0) return;
    
    char buf1[MAX_FILE_SIZE], buf2[MAX_FILE_SIZE];
    
    if (fs_read(file1, buf1, sizeof(buf1)) != 0) {
        printf("✗ Failed to read first file\n");
        return;
    }
    
    if (fs_read(file2, buf2, sizeof(buf2)) != 0) {
        printf("✗ Failed to read second file\n");
        return;
    }
    
    if (strlen(buf1) + strlen(buf2) >= MAX_FILE_SIZE) {
        printf("✗ Combined content too large\n");
        return;
    }
    
    strcat(buf1, buf2);
    
    if (fs_touch(dest, 0644) != 0) {
        printf("✗ Failed to create destination\n");
        return;
    }
    
    if (fs_write(dest, buf1) == 0) {
        printf("✓ Files concatenated successfully\n");
    } else {
        printf("✗ Failed to write to destination\n");
    }
}

void grep_files(void) {
    char pattern[64];
    
    if (read_line("Search pattern: ", pattern, sizeof(pattern)) != 0) return;
    if (strlen(pattern) == 0) {
        printf("✗ Empty pattern\n");
        return;
    }
    
    printf("\n--- Search Results ---\n");
    int found = 0;
    
    fs_node_t *current = fs_get_current_dir();
    fs_node_t *child = current->u.d.children;
    
    while (child) {
        if (child->type == NODE_FILE) {
            if (strstr(child->u.f.data, pattern) != NULL) {
                char name[MAX_NAME_LEN + 1];
                u64_to_name(child->name, name, sizeof(name));
                printf("  %s: match found\n", name);
                found++;
            }
        }
        child = child->sibling;
    }
    
    if (found == 0) {
        printf("No matches found\n");
    } else {
        printf("Found %d match(es)\n", found);
    }
}