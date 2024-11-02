#ifndef VARS_H
#define VARS_H
#include <stdint.h>
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include "time.h"
#define CONFIG "/etc/LWAS.conf"
#define TMP_PATH "/var/tmp/LWAS/"

#pragma region Variables
extern int _PORT;
extern int _MAX_QUEUE;
extern int __MAX_THREADS;

// TODO: Change to the real FRONT-END URL once tests are over.
extern char *__FRONT_URL;
#define __DEBUG_URL "api.loc"

extern int   __MAX_HEADER_SIZE;
extern int   __MAX_FILE_SIZE;
extern char *__HANDLED_METHODS;

extern int    __MAX_LOGINS;
extern int    __LOGIN_TIMEOUT;

extern char *__DB_URL;
extern int   __DB_PORT;
extern char *__DB_DATABASE;
extern char *__DB_USERNAME;
extern char *__DB_PASSWORD;

extern char *__PDF_TITLE;

extern int __DEBUG_MODE;
#pragma endregion

#pragma region Variables-Related Functions
extern void arg_load();
extern void vars_load();
extern int64_t parse_time(const char* Date);
extern char *convert_time(time_t i);
extern char *convert_time_extra(int64_t i);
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
/// Error: Action Provided has Missing Obligatory Arguments. 
#define ERR_MISSING_ARGUMENTS "ERR_MISSING_ARGUMENTS"
/// Error: Action Provided some Invalid Arguments
/// (Variables deemed invalid will be given as an array named 'args' and each element will have two variables "arg" "format")
#define ERR_INVALID_ARGUMENTS "ERR_INVALID_ARGUMENTS"
/// Error: Variable has a value that already exist
#define ERR_EXISTS_ARGUMENTS "ERR_EXISTS_ARGUMENTS"
/// Error: Variables has a value that doesnt exist
#define ERR_NOEXISTS_ARGUMENTS "ERR_NOEXISTS_ARGUMENTS"

/// Error: The Ddatabase has not been Initialized
#define ERR_DB_UNINITIALIZED "ERR_DB_UNINITIALIZED"
/// Error: Failed to get connection to Database
#define ERR_DB_CON_GET_FAIL "ERR_DB_CON_GET_FAIL"
/// Error: Unhandled Database Error.
#define ERR_DB_UNHANDLED "ERR_DB_UNHANDLED"
/// Error: The Query has failed for some reason, Check Logs.
#define ERR_DB_QUERY_FAIL "ERR_DB_QUERY_FAIL"
/// Error: The Query doesnt have the mininum required arguments
#define ERR_DB_QUERY_EMPTY "ERR_DB_QUERY_EMPTY"
/// Error: The Item to be performed on is not found. Failed.
#define ERR_DB_NOT_FOUND "ERR_DB_NOT_FOUND"

 /// Error: Action Require an auth token
#define ERR_AUTHTOKEN_NEEDED "ERR_AUTHTOKEN_NEEDED"
/// Error: Account linked to token does not have access to an action.
#define ERR_AUTHTOKEN_NO_PERMISSION "ERR_AUTHTOKEN_NO_PERMISSION"
/// Error: Unable to get a new token.
#define ERR_AUTHTOKEN_GET_FAIL "ERR_AUTHTOKEN_GET_FAIL"
/// Error: Token is invalid.
#define ERR_AUTHTOKEN_INVALID "ERR_AUTHTOKEN_INVALID"
/// Error: Token has died or exceded it's lifetime.
#define ERR_AUTHTOKEN_DIED "ERR_AUTHTOKEN_DIED" 
/// Error: Authentification System is Uninitialized
#define ERR_AUTHTOKEN_UNINITIALIZED "ERR_AUTHTOKEN_UNINITIALIZED"

/// Error: Filename is missing
#define ERR_FILENAME_MISSNG "ERR_FILENAME_MISSING"
/// Error: File wasn't found
#define ERR_FILENOTFOUND "ERR_FILE_NOTFOUND"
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

extern char* ltoa(int64_t i);

#endif


