#ifndef AUTH_H
#define AUTH_H

#include "Handler.h"

extern int __AUTH_INIT;

extern void auth_initialize(void);

extern int auth_login(char **TokenOut, const char* Email, const char* Pass, int admin);
extern int auth_logout(const char *Token);

extern int auth_check_token(const char *Token);
extern int auth_check_passwd(const char *Token, const char*Pass);
extern int auth_check_admin(const char *Token);

#endif // !AUTH_H

