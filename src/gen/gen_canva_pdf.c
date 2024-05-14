#include "gen_canva_pdf.h"

char ** gen_pdf_out(const char *FILENAME, time_t *Time)
{
  char **re = calloc(2, sizeof(char*));
  if (FILENAME == NULL)
  {
    re[0] = "Filename Empty";
    re[1] = "";
    return re;
  }

  char *t = convert_time_extra(time(Time));

  char *full_name = calloc(1024, sizeof(char));

  snprintf(
      full_name,
      1024,
      "%s%s_%s",
      TMP_PATH,
      FILENAME,
      t
    );
  char *full_name_pdf = calloc(1024, sizeof(char *));
  char full_name_html[1024];

  snprintf(full_name_pdf, 1024, "%s.pdf", full_name);
  snprintf(full_name_html, 1024, "%s.html", full_name);

  char tool_cmd[] = "XDG_RUNTIME_DIR='/tmp/' wkhtmltopdf --enable-local-file-access --log-level none ";

  char command[4096];

  snprintf(command, 4096, "%s file://%s %s", tool_cmd, full_name_html, full_name_pdf);

  system(command);

  FILE *f = fopen(full_name_pdf, "r");
  free(t);
  free(full_name);
  if(f == NULL)
  {
    re[0] = "Generation Failed";
    re[1] = "";
    return re;
  }
  {
    re[0] = "Generation Succeded";
    re[1] = full_name_pdf;
    return re;
  }
}
