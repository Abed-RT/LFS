#include "auth_layer.h"
#include <string.h>

static user_t users[MAX_USERS] = {
    { 0, 0, "root", "root" },

};

static uid_t current_uid = (uid_t)-1;
static gid_t current_gid = (gid_t)-1;

void auth_init(void) {
    current_uid = (uid_t)-1;
    current_gid = (gid_t)-1;
}

bool auth_login(const char *user, const char *pass) {
    for (int i = 0; i < MAX_USERS; i++) {
        if (users[i].name[0] == '\0') continue;  // Skip uninitialized entries
        if (strcmp(users[i].name, user) == 0 &&
            strcmp(users[i].password, pass) == 0) {
            current_uid = users[i].uid;
            current_gid = users[i].gid;
            return true;
        }
    }
    return false;
}

void auth_set_current(uid_t uid) {
    for (int i = 0; i < MAX_USERS; i++) {
        if (users[i].uid == uid) {
            current_uid = users[i].uid;
            current_gid = users[i].gid;
            return;
        }
    }
}

uid_t auth_get_uid(void) {
    return current_uid;
}
gid_t auth_get_gid(void) {
    return current_gid;
}

bool check_permission(uid_t uid, gid_t gid, mode_t mode, mode_t allow_bits) {
    // Root bypasses all permission checks
    if (auth_get_uid() == 0) {
        return true;
    }
    
    mode_t mask;
    if (uid == auth_get_uid()) {
        mask = (mode >> 6) & 0x7;
    } else if (gid == auth_get_gid()) {
        mask = (mode >> 3) & 0x7;
    } else {
        mask = mode & 0x7;
    }
    return (mask & allow_bits) == allow_bits;
}
