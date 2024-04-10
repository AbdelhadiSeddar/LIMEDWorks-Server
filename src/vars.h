#ifndef VARS_H
#define VARS_H

#pragma region Variables
extern int _PORT;
extern int _MAX_QUEUE;
extern int __MAX_THREADS;

// TODO: Change to the real FRONT-END URL once tests are over.
#define __FRONT_URL "abdelhadiseddar.my.to"
#define __DEBUG_URL "api.loc"

extern int   __BUFFER_SIZE;
extern char *__HANDLED_METHODS;

extern char *__DB_URL;
extern int   __DB_PORT;
extern char *__DB_DATABASE;
extern char *__DB_USERNAME;
extern char *__DB_PASSWORD;

#pragma endregion

#pragma region Variables-Related Functions
// TODO: Later.
extern void arg_load();
extern void vars_load();
#pragma endregion

#pragma region Error Codes

/// Error: Method Provided is not handled.
#define ERR_INVALID_METHOD "ERR_INVALID_METHOD"
/// Error: No Action Provided URL format HOST/%Action%/...
#define ERR_NO_ACTION "ERR_NO_ACTION"
/// Error: Action Provided was Invalid.
#define ERR_INVALID_ACTION "ERR_INVALID_ACTION"
/// Error: Actions Has provided no argument when it was needed to.
#define ERR_NO_ARGUMENTS "ERR_NO_ARGUMENTS"
/// Error: Action Provided has Missing Obligatory Arguments. (Variables missing will be given as an array name 'args')
#define ERR_MISSING_ARGUMENTS "ERR_MISSING_ARGUMENTS"
/// Error: Action Provided some Invalid Arguments
/// (Variables deemed invalid will be given as an array named 'args' and each element will have two variables "arg" "format")
#define ERR_INVALID_ARGUMENTS "ERR_INVALID_ARGUMENTS"
#pragma endregion

// Used to convert 64-Bit Integers from Machine Byte Order into Network Byte Order (and vise versa)
// Used in this project in ../src/db/postgres.c

#if __BIG_ENDIAN__
#define htonll(x) (x)
#define ntohll(x) (x)
#else
#define htonll(x) (((uint64_t)htonl((x) & 0xFFFFFFFF) << 32) | htonl((x) >> 32))
#define ntohll(x) (((uint64_t)ntohl((x) & 0xFFFFFFFF) << 32) | ntohl((x) >> 32))
#endif

#endif
