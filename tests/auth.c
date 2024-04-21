#include "../src/auth.h"
#include <stdio.h>
#include <stdlib.h>

int main()
{

  auth_initialize();

  char * token = NULL;
  int re = auth_login(&token, "a@b.c", "psad", 0);
  printf("Login Auth : %d, %s\n", re, token);


  re = auth_check_token(token);
  printf("Token: %d\n", re);

  re = auth_check_passwd(token, "psad");
  printf("Password: %d\n", re);

  re = auth_logout(token);
  printf("Logout: %d\n", re);

  return EXIT_SUCCESS;
}

