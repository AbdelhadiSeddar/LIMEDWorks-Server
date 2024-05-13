#ifndef GEN_HTML
#define GEN_HTML

#include "../server.h" 
#include "gen_canva_utils.h"

#define STR_END(STR) (strchr(STR, '\0'))
extern char * gen_html(int Year);
extern char * gen_html_out(int Year, const char *FILENAME, time_t *Time);

extern void gen_html_head(char * HTML);
extern void gen_html_page(char * HTML, int Year);
extern void gen_html_tables(char * HTML, int Year);

extern void gen_html_element_publication(
  char *HTML,
  int n, 
  PUBLIE ** lpublie, 
  int nlpublie,
  CACHE * UserCache,
  PUBLICATION * element
);
extern void gen_html_element_chapitre(
  char *HTML,
  int n,
  PUBLIE ** lpublie,
  int nlpublie,
  CACHE * UserCache,
  CHAPITRE * element
);
extern void gen_html_element_communication(
  char *HTML, 
  int n, 
  PUBLIE ** lpublie, 
  int nlpublie, 
  CACHE * UserCache,
  COMMUNICATION * element
);
extern void gen_html_element_ouvrage(
  char *HTML, 
  int n,
  PUBLIE ** lpublie,
  int nlpublie,
  CACHE * UserCache,
  OUVRAGE * element
);

extern void gen_css(char * HTML);

#endif // !GEN_HTML
