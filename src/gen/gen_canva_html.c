#include "gen_canva_html.h"
#include "gen_canva_utils.h"
#include "../vars.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

char * gen_html(int Year)
{
  char * re = calloc(__MAX_FILE_SIZE, sizeof(char));
  snprintf(re, __MAX_FILE_SIZE,
      "<!DOCTYPE html>\r\n"
      "<html lang=\"en\">\r\n");


  gen_html_head(STR_END(re));

  gen_html_page(STR_END(re), Year);

  gen_css(STR_END(re));
  strncat(re, "</html>\r\n", __MAX_FILE_SIZE);

  return re;
}
char *gen_html_out(int Year, const char *FILENAME, time_t *Time)
{
  if(FILENAME == NULL)
    return "Filename Empty";

  char *html = gen_html(Year);
  char *t = convert_time_extra(time(Time));

  char *full_name = calloc(1024, sizeof(char));

  snprintf(
      full_name,
      1024,
      "%s%s_%s.html",
      TMP_PATH,
      FILENAME,
      t
    );
  free(t);
  FILE *f = fopen(full_name, "w+");
  if(f == NULL)
    return "Unable";
  if(!fwrite(html, sizeof(char), strlen(html), f)) {
    return "Unable to Write html";
  }
  fclose(f);
  free(html);
  free(full_name);

  return "Succes";
}
void gen_html_head(char *HTML)
{
  if(HTML == NULL)
    return;

  strncat(
    HTML, 
    "<head>\r\n"
    "  <meta charset=\"UTF-8\">\r\n"
    "  <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\r\n"
    "  <title>Production Scientifique du Laboratoire LIMED</title>\r\n"
    "</head>\r\n", 
    __MAX_FILE_SIZE
  );
}
void gen_html_page(char * HTML, int Year)
{
  if(HTML == NULL)
    return;
  
  snprintf(
    HTML, 
    __MAX_FILE_SIZE, 
    "<body>\r\n"
    "  <article>\r\n"
    "    <header>\r\n"
    "      <h5>République Algérienne Démocratique et Populaire</h5>\r\n"
    "      <h5>Ministre de l`Enseignement Supérieur et de la Recherche Scientifique</h5>\r\n"
    "      <h5>Université Abderrahmane Mira Bejaia</h5>\r\n"
    "      <h5>Faculté des Sciences Exactes</h5>\r\n"
    "      <h5 class=\"bold underlined\">Laboratoire d`Informatique Médicale (LIMED)</h5>\r\n"
    "    </header>\r\n"
    "    <main>\r\n"
    "      <h4 class=\"bolder titre text-center\">Production Scientifique %d du Laboratoire LIMED</h4><br/>\r\n",
    Year
  );

  gen_html_tables(STR_END(HTML), Year);

  strncat(
    HTML, 
    "    </main>\r\n"
    "  </article>\r\n"
    "</body>\r\n", 
    __MAX_FILE_SIZE
  );
}
void gen_html_tables(char * HTML, int Year)
{
  if(HTML == NULL)
    return;

  char dateStart[64], dateEnd[64];
  int64_t Start, End;
  
  snprintf(
    dateStart, 
    64, 
    "00-00-%d", 
    Year
  );
  Start = parse_time(dateStart);
  snprintf(
    dateEnd, 
    64, 
    "00-00-%d", 
    Year+1
  );
  End = parse_time(dateEnd);
  End = End - 1; 
  int nlpublie = 0;
  PUBLIE ** lpublie = NULL;

  db_pg_get_publie(
    &nlpublie, 
    &lpublie, 
    NULL, 
    -1, 
    NULL, 
    -1,
    Start,
    End
  );

  int nlpublie_users = 0;
  int *lpublie_users = calloc(nlpublie, sizeof(int *));
  for(int i = 0 ; i < nlpublie ; i++ ) {
    int found = 0;
    for(int u = 0 ; u < nlpublie_users ; u++) {
      if(lpublie[i]->IDPersonne == lpublie_users[u]) {
        found = 1;
        break;
      }
    }
    if(found)
      continue;
    lpublie_users[nlpublie_users] = lpublie[i]->IDPersonne;
    nlpublie_users++;
  }
  CACHE *root = gen_utils_pers_cache_inis(
    NULL, 
    lpublie_users, 
    nlpublie_users
  );
  int nlpublie_prods = 0;
  int64_t *lpublie_prods = calloc(nlpublie, sizeof(int64_t *));
  for(int i = 0 ; i < nlpublie ; i++ ) {
    int found = 0;
    for(int u = 0 ; u < nlpublie_prods ; u++) {
      if(lpublie[i]->IDProduction == lpublie_prods[u]) {
        found = 1;
        break;
      }
    }
    if(found)
      continue;
    lpublie_prods[nlpublie_prods] = lpublie[i]->IDProduction;
    nlpublie_prods++;
  }

  int n = 0;
  PRODUCTION **l;
  db_pg_get_publication(
    &n, 
    (PUBLICATION ***)&l, 
    lpublie_prods, 
    nlpublie_prods, 
    NULL, 
    NULL, 
    NULL, 
    NULL, 
    NULL, 
    -1, 
    "international"
  );
  snprintf(STR_END(HTML), __MAX_FILE_SIZE, 
            "      <!--Publications-->\r\n"
            "        <h4 class=\"bold titreProduction\">1-Publicatons: (%d Publications d'où %d sont Internationales et %d sont Nationales)</h4>\r\n"
            "        <h4 class=\"boldish text-center\">I- Publications Internationales</h4>\r\n"
            "        <table>\r\n"
            "        <tr>\r\n"
            "          <th class=\"titre text-center\">N</th>\r\n"
            "          <th class=\"titre text-center\">Auteurs</th>\r\n"
            "          <th class=\"titre text-center\">Titre</th>\r\n"
            "          <th class=\"titre text-center\">Journal</th>\r\n"
            "        </tr>\r\n", (n + n) , n, n);
  
  for(int i = 0; i < n ; i++) {
      gen_html_element_publication(
        HTML, 
        i, 
        lpublie, 
        nlpublie,
        root, 
        (PUBLICATION *)(l[i])
      );
  }
  free_publications((PUBLICATION **)l, n);

  n = 0;
  l = NULL;
  db_pg_get_publication(
    &n, 
    (PUBLICATION ***)&l, 
    lpublie_prods, 
    nlpublie_prods, 
    NULL, 
    NULL, 
    NULL, 
    NULL, 
    NULL, 
    -1, 
    "national"
  );
  strncat(
    HTML, 
    "        </table>\r\n"
    "        <h4 class=\"boldish text-center\">II- Publications Nationales</h4>\r\n"
    "        <table>\r\n"
    "        <tr>\r\n"
    "          <th class=\"titre text-center\">N</th>\r\n"
    "          <th class=\"titre text-center\">Auteurs</th>\r\n"
    "          <th class=\"titre text-center\">Titre</th>\r\n"
    "          <th class=\"titre text-center\">Journal</th>\r\n"
    "        </tr>\r\n", 
    __MAX_FILE_SIZE);

  for(int i = 0; i < n ; i++) {
    gen_html_element_publication(
      HTML, 
      i, 
      lpublie, 
      nlpublie, 
      root, 
      (PUBLICATION *)(l[i])
    );
  }
  free_publications((PUBLICATION **)l, n);
  strncat(
    HTML, 
    "        </table>\r\n"
    "\r\n", 
    __MAX_FILE_SIZE);
  
  HTML = STR_END(HTML);

  /*Communication*/
  n = 0;
  l = NULL;
  db_pg_get_communication(
      &n,
      (COMMUNICATION ***)&l,
      lpublie_prods,
      nlpublie_prods,
      NULL,
      NULL,
      -1,
      -1,
      NULL,
      "international");
    snprintf(STR_END(HTML), __MAX_FILE_SIZE, 
            "      <!--Communication-->\r\n"
            "        <h4 class=\"bold titreProduction\">2- Communications: (%d Publications d'où %d sont Internationales et %d sont Nationales)</h4>\r\n"
            "        <h4 class=\"boldish text-center\">I- Communications Internationales</h4>\r\n"
            "        <table>\r\n"
            "          <tr>\r\n"
            "            <th class=\"titre text-center\">N</th>\r\n"
            "            <th class=\"titre text-center\">Auteurs</th>\r\n"
            "            <th class=\"titre text-center\">Intitulée de la communication</th>\r\n"
            "            <th class=\"titre text-center\">Manifestation</th>\r\n"
            "          </tr>\r\n", (n + n) , n, n);
  for(int i = 0; i < n ; i++) {
      gen_html_element_communication(
        HTML, 
        i, 
        lpublie, 
        nlpublie,
        root, 
        (COMMUNICATION *)(l[i])
      );
  }
  free_communications((COMMUNICATION **)l, n);

  n = 0;
  l = NULL;
  db_pg_get_communication(
    &n,
    (COMMUNICATION ***)&l,
    lpublie_prods, 
    nlpublie_prods,
    NULL,
    NULL,
    -1,
    -1,
    NULL,
    "national"
  );
  strncat(
    HTML, 
    "        </table>\r\n"
    "        <h4 class=\"boldish text-center\">II- Communications Nationales</h4>\r\n"
    "        <table>\r\n"
    "          <tr>\r\n"
    "            <th class=\"titre text-center\">N</th>\r\n"
    "            <th class=\"titre text-center\">Auteurs</th>\r\n"
    "            <th class=\"titre text-center\">Intitulée de la communication</th>\r\n"
    "            <th class=\"titre text-center\">Manifestation</th>\r\n"
    "        </tr>\r\n", 
    __MAX_FILE_SIZE);

  for(int i = 0; i < n ; i++) {
    gen_html_element_communication(
      HTML, 
      i, 
      lpublie, 
      nlpublie, 
      root, 
      (COMMUNICATION *)(l[i])
    );
  }
  free_communications((COMMUNICATION **)l, n);
  strncat(
    HTML, 
    "        </table>\r\n"
    "\r\n", 
    __MAX_FILE_SIZE);
  
  HTML = STR_END(HTML);

  /*Ouvrage*/
  n = 0;
  l = NULL;
  db_pg_get_ouvrage(
    &n,
    (OUVRAGE ***)&l,
    lpublie_prods, 
    nlpublie_prods,
    NULL, 
    NULL, 
    NULL,
    NULL,
    -1,
    -1
  );
    snprintf(STR_END(HTML), __MAX_FILE_SIZE, 
            "      <!--Ouvrage-->\r\n"
            "        <h4 class=\"bold titreProduction\">3- Ouvrages ou participation à la rédaction d`un ouvrage : (%d Ouvrages)</h4>\r\n"
            "        <table>\r\n"
            "          <tr>\r\n"
            "            <th class=\"titre text-center\">N</th>\r\n"
            "            <th class=\"titre text-center\">Auteurs</th>\r\n"
            "            <th class=\"titre text-center\">Intitulé</th>\r\n"
            "            <th class=\"titre text-center\">Ouvrage</th>\r\n"
            "          </tr>\r\n", n);
  for(int i = 0; i < n ; i++) {
      gen_html_element_ouvrage(
        HTML, 
        i, 
        lpublie, 
        nlpublie,
        root, 
        (OUVRAGE *)(l[i])
      );
  }
  free_ouvrages((OUVRAGE **)l, n);
  strncat(
    HTML, 
    "        </table>\r\n"
    "\r\n", 
    __MAX_FILE_SIZE);
  
  HTML = STR_END(HTML);

  /*Chapitre */
  n = 0;
  l = NULL;
  db_pg_get_chapitre(
    &n,
    (CHAPITRE ***)&l,
    lpublie_prods, 
    nlpublie_prods,
    NULL, 
    NULL, 
    NULL,
    NULL,
    -1,
    -1,
    NULL
  );
    snprintf(STR_END(HTML), __MAX_FILE_SIZE, 
            "      <!--Chapitre-->\r\n"
            "        <h4 class=\"bold titreProduction\">4- Chapitre de livre : ( %d Chapitres )</h4>\r\n"
            "        <table>\r\n"
            "          <tr>\r\n"
            "            <th class=\"titre text-center\">N</th>\r\n"
            "            <th class=\"titre text-center\">Auteurs</th>\r\n"
            "            <th class=\"titre text-center\">Intitulé</th>\r\n"
            "            <th class=\"titre text-center\">Livre</th>\r\n"
            "          </tr>\r\n", n);
  for(int i = 0; i < n ; i++) {
      gen_html_element_chapitre(
        HTML, 
        i, 
        lpublie, 
        nlpublie,
        root, 
        (CHAPITRE *)(l[i])
      );
  }
  strncat(
    HTML, 
    "        </table>\r\n"
    "\r\n", 
    __MAX_FILE_SIZE);
  free_chapitres((CHAPITRE **)l, n);
  HTML = STR_END(HTML);

  free_publies(lpublie, nlpublie);
  free(lpublie_prods); 
}
void gen_html_element_publication(
  char *HTML,
  int n, 
  PUBLIE ** lpublie, 
  int nlpublie,
  CACHE * UserCache,
  PUBLICATION * element
)
{
  if(HTML == NULL )
    return;

  snprintf(
    STR_END(HTML), 
    __MAX_FILE_SIZE, 
    "        <tr>\r\n"
    "          <th>%d</th>\r\n"
    "          <th>",
    n
  );
  /* Prepare name */ 
  for(int i = 0 ; i < nlpublie ; i++ ) {
    int mult = 0;
    if(lpublie[i]->IDProduction == element->ID)
    {
      PERSONNE * pers = gen_utils_cache_get(
        UserCache, 
        &(lpublie[i]->IDPersonne)
      );
      if(pers == NULL)
        continue;

      snprintf(
        STR_END(HTML), 
        512, 
        "%c. %s%s",
        (pers->PRENOM)[0] >= 97 || (pers->PRENOM)[0] <= 122 ? (pers->PRENOM)[0] - 32 : (pers->PRENOM)[0],
        pers->NOM,
        mult ? " " : ", "
      );
      mult = 1;
    }
  }
  snprintf(
    STR_END(HTML), 
    __MAX_FILE_SIZE, 
    "</th>\r\n"
    "          <th class=\"table_element\">%s</th>\r\n"
    "          <th class=\"table_element\">\r\n"
    "            Journal: %s\r\n"
    "            </br>Volume: %s\r\n"
    "            </br>Page: %s\r\n"
    "            </br>Interval Pages: %s\r\n"
    "            </br><a href=\"%s\" target=\"_blank\">%s\r\n"
    "          </th>\r\n"
    "        </tr>\r\n",
    element->TITREPUB,
    element->TITREJRNL,
    element->VOLUME, 
    element->NUMPAGE, 
    element->INTERVALPAGES,
    element->IDENTIFIANT,
    element->IDENTIFIANT
  );
}
void gen_html_element_communication(
  char *HTML, 
  int n, 
  PUBLIE ** lpublie, 
  int nlpublie, 
  CACHE * UserCache,
  COMMUNICATION * element
)
{
  if(HTML == NULL )
    return;

  snprintf(
    STR_END(HTML), 
    __MAX_FILE_SIZE, 
    "        <tr>\r\n"
    "          <th>%d</th>\r\n"
    "          <th>",
    n
  );
  /* Prepare name */ 
  for(int i = 0 ; i < nlpublie ; i++ ) {
    int mult = 0;
    if(lpublie[i]->IDProduction == element->ID)
    {
      PERSONNE * pers = gen_utils_cache_get(
        UserCache, 
        &(lpublie[i]->IDPersonne)
      );
      if(pers == NULL)
        continue;

      snprintf(
        STR_END(HTML), 
        512, 
        "%c. %s%s",
        (pers->PRENOM)[0] >= 97 || (pers->PRENOM)[0] <= 122 ? (pers->PRENOM)[0] - 32 : (pers->PRENOM)[0],
        pers->NOM,
        mult ? " " : ", "
      );
      mult = 1;
    }
  }
  snprintf(
      STR_END(HTML),
      __MAX_FILE_SIZE,
      "</th>\r\n"
      "            <th class=\"table_element\">%s</th>\r\n"
      "            <th class=\"table_element\">\r\n"
      "              Intitulé: %s\r\n"
      "              </br>Date: Du %s au %s.\r\n"
      "              </br>Lieu: %s\r\n%s%s%s%s\r\n"
      "            </th>\r\n"
      "          </tr>\r\n",
      element->TITRECOM,
      element->TITREMAN,
      convert_time(element->DATEDEB),
      convert_time(element->DATEFIN),
      element->LIEU,
      element->IDENTIFIANT == NULL ? "" : "</br><a href=\"",
      element->IDENTIFIANT == NULL ? "" : element->IDENTIFIANT,
      element->IDENTIFIANT == NULL ? "" : "\" target=\"_blank\">",
      element->IDENTIFIANT == NULL ? "" : element->IDENTIFIANT
      );
}
void gen_html_element_chapitre(
  char *HTML, 
  int n, 
  PUBLIE ** lpublie, 
  int nlpublie, 
  CACHE * UserCache,
  CHAPITRE * element
)
{
  if(HTML == NULL )
    return;

  snprintf(
    STR_END(HTML), 
    __MAX_FILE_SIZE, 
    "        <tr>\r\n"
    "          <th>%d</th>\r\n"
    "          <th>",
    n
  );
  /* Prepare name */ 
  for(int i = 0 ; i < nlpublie ; i++ ) {
    int mult = 0;
    if(lpublie[i]->IDProduction == element->ID)
    {
      PERSONNE * pers = gen_utils_cache_get(
        UserCache, 
        &(lpublie[i]->IDPersonne)
      );
      if(pers == NULL)
        continue;

      snprintf(
        STR_END(HTML), 
        512, 
        "%c. %s%s",
        (pers->PRENOM)[0] >= 97 || (pers->PRENOM)[0] <= 122 ? (pers->PRENOM)[0] - 32 : (pers->PRENOM)[0],
        pers->NOM,
        mult ? " " : ", "
      );
      mult = 1;
    }
  }
  snprintf(
      STR_END(HTML),
      __MAX_FILE_SIZE,
      "</th>\r\n"
      "            <th class=\"table_element\">%s</th>\r\n"
      "            <th class=\"table_element\">\r\n"
      "              Edition: %s.\r\n"
      "              </br>Volume: %s.\r\n"
      "              </br>Interval de Pages : %s.\r\n"
      "              </br>Date Publiation: %s.\r\n"
      "              </br>Lieu Publiation: %s\r\n%s%s%s%s\r\n"
      "            </th>\r\n"
      "          </tr>\r\n",
      element->INTITULE,
      element->EDITION,
      element->VOLUME,
      element->INTERVAL,
      convert_time(element->DATE),
      element->LIEU,
      element->IDENTIFIANT == NULL ? "" : "</br><a href=\"",
      element->IDENTIFIANT == NULL ? "" : element->IDENTIFIANT,
      element->IDENTIFIANT == NULL ? "" : "\" target=\"_blank\">",
      element->IDENTIFIANT == NULL ? "" : element->IDENTIFIANT);
}
void gen_html_element_ouvrage(
  char *HTML, 
  int n, 
  PUBLIE ** lpublie, 
  int nlpublie, 
  CACHE * UserCache,
  OUVRAGE * element
)
{
  if(HTML == NULL )
    return;

  snprintf(
    STR_END(HTML), 
    __MAX_FILE_SIZE, 
    "        <tr>\r\n"
    "          <th>%d</th>\r\n"
    "          <th>",
    n
  );
  /* Prepare name */ 
  for(int i = 0 ; i < nlpublie ; i++ ) {
    int mult = 0;
    if(lpublie[i]->IDProduction == element->ID)
    {
      PERSONNE * pers = gen_utils_cache_get(
        UserCache, 
        &(lpublie[i]->IDPersonne)
      );
      if(pers == NULL)
        continue;

      snprintf(
        STR_END(HTML), 
        512, 
        "%c. %s%s",
        (pers->PRENOM)[0] >= 97 || (pers->PRENOM)[0] <= 122 ? (pers->PRENOM)[0] - 32 : (pers->PRENOM)[0],
        pers->NOM,
        mult ? " " : ", "
      );
      mult = 1;
    }
  }
  snprintf(
      STR_END(HTML),
      __MAX_FILE_SIZE,
      "</th>\r\n"
      "            <th class=\"table_element\">%s</th>\r\n"
      "            <th class=\"table_element\">\r\n"
      "              Edition: %s.\r\n"
      "              </br>Volume: %s.\r\n"
      "              </br>Nombre de Pages : %d.\r\n"
      "              </br>Date Publiation: %s.\r\n"
      "              </br>Lieu: %s\r\n%s%s%s%s\r\n"
      "            </th>\r\n"
      "          </tr>\r\n",
      element->INTITULE,
      element->EDITION,
      element->VOLUME,
      element->NPAGES,
      convert_time(element->DATE),
      element->LIEU,
      element->IDENTIFIANT == NULL ? "" : "</br><a href=\"",
      element->IDENTIFIANT == NULL ? "" : element->IDENTIFIANT,
      element->IDENTIFIANT == NULL ? "" : "\" target=\"_blank\">",
      element->IDENTIFIANT == NULL ? "" : element->IDENTIFIANT);
}

void gen_css(char * HTML)
{
  if(HTML == NULL)
    return;

  snprintf(
    STR_END(HTML),
    __MAX_FILE_SIZE,
    "<style>\r\n"
"/* Article CSS */\r\n"
"article {\r\n"
"  margin: 0px;\r\n"
"  font-weight: 500;\r\n"
"}\r\n"
"/* Header CSS */\r\n"
"header {\r\n"
"  text-align: center;\r\n"
"}\r\n"
"header .title{\r\n"
"  font-size: large;\r\n"
"}\r\n"
"header h5 {\r\n"
"  font-size: medium;\r\n"
"  font-style: italic;\r\n"
"  margin-top: 2px;\r\n"
"  margin-bottom: 2px;\r\n"
"}\r\n"
"header h5.bold {\r\n"
"  margin-top: 5px;\r\n"
"  margin-bottom: 5px;\r\n"
"}\r\n"
"/* Main CSS */\r\n"
"main table {\r\n"
"  border-collapse: collapse;\r\n"
"  width: 98%%;\r\n"
"  margin-right: 1%%;\r\n"
"  margin-left: 1%%;\r\n"
"}\r\n"
"main td,\r\n"
"th {\r\n"
"  border: 1px solid #dddddd;\r\n"
"  text-align: left;\r\n"
"  padding: 9px;\r\n"
"  width: 31%%;\r\n"
"  font-size: small;\r\n"
"}\r\n"
"main th:nth-child(1){\r\n"
"  width: 3%%;\r\n"
"}\r\n"
"main th:nth-child(2){\r\n"
"  width: 20%%;\r\n"
"}\r\n"
"main tr:nth-child(even) {\r\n"
"  background-color: #dddddd;\r\n"
"}\r\n"
"main .splitter {\r\n"
"  background-color: burlywood;\r\n"
"  text-align: center;\r\n"
"  text-justify: auto;\r\n"
"}\r\n"
"main h4.title {\r\n"
"  font-size: larger;\r\n"
"}\r\n"
"table .titre {\r\n"
"  font-size: medium;\r\n"
"}\r\n"
".table_element {\r\n"
"  font-size: small;\r\n"
"}\r\n"
"/* General CSS */\r\n"
".boldish {\r\n"
"  font-weight: 700;\r\n"
"}\r\n"
".bold {\r\n"
"  font-weight: 800;\r\n"
"}\r\n"
".bolder {\r\n"
"  font-weight: 900;\r\n"
"}\r\n"
".text-center {\r\n"
"  text-align: center;\r\n"
"}\r\n"
    );
}
