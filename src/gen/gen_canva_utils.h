#ifndef GEN_UTILS
#define GEN_UTILS

#include <stdlib.h>
// Structures
#include "../db/structs.h"

typedef struct CACHE CACHE;
struct CACHE {
  void *Key;
  size_t KeySize;
  
  void *Content;

  CACHE *right;
  CACHE *left;
};

// Fetches and gets 
extern CACHE *gen_utils_cache_new(void *Key, size_t KeySize, void *Content);
extern CACHE *gen_utils_pers_cache_inis(CACHE ** Root, int *Users, int nUsers);

extern void *gen_utils_cache_get(CACHE* Cache, void *Key);

extern void gen_utils_cache_free(CACHE *Cache);
#endif // !GEN_UTILS
