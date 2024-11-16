#ifndef GEN_PDF
#define GEN_PDF

#include "../server.h" 
#include <time.h>

extern char ** gen_pdf_out(int Year, const char *FILENAME, time_t *Time);

#endif
