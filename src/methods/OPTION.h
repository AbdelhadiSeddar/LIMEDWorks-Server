#ifndef OPTION_h
#define OPTION_h
#include <strings.h>
#include <string.h>

#include "../Handler.h"
#include "../server.h"
#include "../vars.h"


extern int is_OPTIONS(const char *M);
extern void OPTIONS_handle_preflight(int sock);


#endif
