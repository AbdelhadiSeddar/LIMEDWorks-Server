#ifndef AUTH_H
#define AUTH_H

#include "Handler.h"
extern int __AUTH_INIT;

extern void auth_initialize(void);

extern int auth_login(char **TokenOut, int id, const char* Email, const char* Pass, int admin);
extern int auth_logout(const char *Token);

extern int auth_check_token(const char *Token);
extern int auth_check_passwd(const char *Token, const char*Pass);
extern int auth_check_id(const char*Token, int id);
extern int auth_check_admin(const char *Token);

extern int auth_get_id(const char*Token);
extern int auth_change_passwd(const char* Token, const char* NewPassword);

#endif // !AUTH_H

