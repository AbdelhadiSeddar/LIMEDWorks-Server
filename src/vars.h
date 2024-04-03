#ifndef VARS_H
#define VARS_H

#pragma region Variables

#define __MAX_THREADS 4

// TODO: Change to the real FRONT-END URL once tests are over.
#define __FRONT_URL "abdelhadiseddar.my.to" 
#define __DEBUG_URL "api.loc"

#define __BUFFER_SIZE 4096
extern char * __HANDLED_METHODS;

extern char * __DB_URL;
extern int    __DB_PORT;
extern char * __DB_DATABASE;
extern char * __DB_USERNAME;
extern char * __DB_PASSWORD;

#pragma endregion



#pragma region Error Codes

/// Error: Method Provided is not handled.
#define ERR_INVALID_METHOD "ERR_INVALID_METHOD"
/// Error: No Action Provided URL format HOST/%Action%/...
#define ERR_NO_ACTION "ERR_NO_ACTION"
/// Error: Action Provided was Invalid.
#define ERR_INVALID_ACTION "ERR_INVALID_ACTION"
/// Error: Action Provided has Missing Arguments.
#define ERR_MISSING_ARGUMENTS "ERR_MISSING_ARGUMENTS"
/// Error:
#pragma endregion



// Yes.

#if __BIG_ENDIAN__
# define htonll(x) (x)
# define ntohll(x) (x)
#else
# define htonll(x) (((uint64_t)htonl((x) & 0xFFFFFFFF) << 32) | htonl((x) >> 32))
# define ntohll(x) (((uint64_t)ntohl((x) & 0xFFFFFFFF) << 32) | ntohl((x) >> 32))
#endif

#endif

