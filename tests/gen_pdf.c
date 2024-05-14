#include <stdlib.h>
#include <stdio.h>
#include <time.h>

#include "../src/gen/gen_canva_html.h"
#include "../src/gen/gen_canva_pdf.h"

int main()
{
  db_pg_initialize();
  time_t t = time(NULL);

  char *re = gen_html_out(2024, "Production_Scientifique", &t);
  printf("HTML Result : %s\n", re);
  re = gen_pdf_out("Production_Scientifique", &t);
  printf("PDF Result : %s\n", re);

}