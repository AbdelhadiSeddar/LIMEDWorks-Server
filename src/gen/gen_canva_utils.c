#include "gen_canva_utils.h"
#include "../db/postgres.h"
#include <string.h>

CACHE *gen_utils_cache_new(
  void *Key,
  size_t KeySize, 
  void *Content
)
{
  CACHE *re = calloc(1, sizeof(CACHE));

  re->Key = Key;
  re->KeySize = KeySize;
  re->Content = Content;

  re->left = (re->right = NULL);

  return re;
}
int root_id = -1;
CACHE *gen_utils_pers_cache_inis(
  CACHE **Root,
  int *Users,
  int nUsers
)
{
  if(!__DB_PG_INIT)
    db_pg_initialize();

  if(Root == NULL)
  {
    Root = calloc(1, sizeof(CACHE *));
    (*Root) = calloc(1, sizeof(CACHE));
    gen_utils_cache_new(&root_id, sizeof(int), NULL);
  }

  int n = 0;
  PERSONNE ** l = NULL;

  int re = db_pg_get_personne(
    &n, 
    &l, 
    Users, 
    nUsers, 
    -1, 
    -1, 
    -2, 
    NULL, 
    NULL, 
    NULL, 
    NULL, 
    NULL, 
    NULL
  );
  for(int i = 0; i < n ; i++) {
    CACHE *H = (*Root);
    while(H != NULL)
    {
      if(H->Key != NULL)
        re = memcmp(H->Key, &(l[i]->ID), H->KeySize);
      else
        re = 1;

      if(re == 0) {
        break;
      } else if ( re > 0 ){
        if(H ->right == NULL) {
          H->right = gen_utils_cache_new(&(l[i]->ID), sizeof(int), l[i]);
          H = H->right;
        }
        H = H->right;
      } else {
        if(H ->left == NULL) {
          H->left = gen_utils_cache_new(&(l[i]->ID), H->KeySize, l[i]);
          H = H->left;
        }
        H = H->left;
      }
    }
  }
  return (*Root);
}
void *gen_utils_cache_get(CACHE* Cache, void *Key)
{
  if(Cache == NULL)
    return NULL;

  CACHE *H = Cache;
  int re = 0;
  while(H != NULL)
  {
    if(H->Key != NULL)
      re = memcmp(H->Key, Key, H->KeySize);
    else
      re = 1;
    if(re == 0) {
      break;
    } else if ( re > 0 ){
      H = H->right;
    } else {
      H = H->left;
    }
  }
  return H->Content;
}
void gen_utils_cache_free(CACHE * Cache)
{
  if(Cache == NULL)
    return;

  gen_utils_cache_free(Cache->right);
  gen_utils_cache_free(Cache->left);

  free(Cache->Key);
  free(Cache->Content);
  free(Cache);
}
