#include <stdlib.h>
#include <stdio.h>
#include <time.h>

#include "../src/gen/gen_canva_html.h"
#include "../src/gen/gen_canva_pdf.h"

int main()
{
  vars_load();
  db_pg_initialize();
  time_t t = time(NULL);

  char *re = gen_html_out(2004, __PDF_TITLE, &t);
  printf("HTML Result : %s\n", re);
  char **r = gen_pdf_out(2004, __PDF_TITLE, &t);
  printf("PDF Result : %s | %s\n", r[0], r[1]);

}