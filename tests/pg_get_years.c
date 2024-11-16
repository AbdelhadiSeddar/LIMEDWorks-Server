#include "../src/server.h"
#include <stdlib.h>


int main() {
    int n = -1 ;
    int64_t* nl;
    vars_load();
    db_pg_initialize();
    int re = db_pg_get_years(&n, &nl);

    printf("Result: %d | Result Rows : %d\n", re, n);

    for(int i = 0; i < n ; i++)
    {
        printf("Element %d: %ld\n", i, nl[i]);
    }
}