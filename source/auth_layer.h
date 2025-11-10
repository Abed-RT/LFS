#ifndef AUTH_LAYER_H
#define AUTH_LAYER_H

#include "config.h"
#include <stdbool.h>

#define MAX_USERS 4
#define MAX_NAME  16

typedef struct {
    uid_t uid;
    gid_t gid;
    char  name[MAX_NAME];
    char  password[MAX_NAME];
} user_t;

void auth_init(void);
bool auth_login(const char *user, const char *pass);
void auth_set_current(uid_t uid);
uid_t auth_get_uid(void);
gid_t auth_get_gid(void);

bool check_permission(uid_t uid, gid_t gid, mode_t mode, mode_t allow_bits);

#endif /* AUTH_LAYER_H */
