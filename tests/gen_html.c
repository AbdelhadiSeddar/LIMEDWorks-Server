#include "../src/gen/gen_canva_html.h"

int main() 
{
  db_pg_initialize();

  char *re = gen_html_out(2024, "gen_html", NULL);

  printf("Result : %s\n", re);
  return EXIT_SUCCESS;
}