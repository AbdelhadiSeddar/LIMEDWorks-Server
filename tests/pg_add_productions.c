#include "../src/server.h"

#include <stdio.h>
#include <inttypes.h>
int Membres [] = { 10 , 8 ,1};
int nMembres = 3;

int main()
{
  db_pg_initialize();

  int64_t res64 = db_pg_new_production(
    "100.10152",
    "ouvrage"
  );

  printf("Added Production(Ouvrage): %"PRIu64, res64);

  int res = db_pg_new_ouvrage(res64,
                    "Ouvrage Test", 
                    "Ouvrage Special",
                    "Bejaia",
                    "12",
                    (int64_t)time(NULL),
                    645);

  printf(". Ajout Resultat %s\n", res ? "Success" : "Echec");

  res = db_pg_new_publie_membres(nMembres, (int*)Membres, res64);
  printf("\t-Resultat de 'Publie': %s\n", res ? "Success" : "Echec");

  res64 = db_pg_new_production(
    "1515asasd.c",
    "chapitre"
  );

  printf("Added Production(Chapitre): %"PRIu64, res64);
  

  res = db_pg_new_chapitre(res64, 
                           "Chapitres t-Resultat", 
                           "Edition 1", 
                           "Bejaia", 
                           "No 19", 
                           time(NULL), 
                           "156-158");
  
  printf(". Ajout Resultat %s\n", res ? "Success" : "Echec");

  res = db_pg_new_publie_membres(nMembres, (int*)Membres, res64);
  printf("\t-Resultat de 'Publie': %s\n", res ? "Success" : "Echec");

  res64 = db_pg_new_production("", "publication");
  
  printf("Added Production(Publication): %"PRIu64, res64);

  res = db_pg_new_publication(res64,
                              "Publication Test",
                              "Journal X",
                              "No. 9",
                              "19",
                              "192-200",
                              (int64_t)time(NULL),
                              "International");
  
  printf(". Ajout Resultat %s\n", res ? "Success" : "Echec");

  res = db_pg_new_publie_membres(nMembres, (int*)Membres, res64);
  printf("\t-Resultat de 'Publie': %s\n", res ? "Success" : "Echec");

  res64 = db_pg_new_production("", "communication");
  
  printf("Added Production(Communication): %"PRIu64, res64);

  res = db_pg_new_communication(res64,
                                "Communication", 
                                "Manifestation",
                                (int64_t)time(NULL),
                                (int64_t)(time(NULL)+84600),
                                "Bejaia",
                                "National");
  printf(". Ajout Resultart %s\n", res ? "Success" : "Echec");

  res = db_pg_new_publie_membres(nMembres, (int*)Membres, res64);
  printf("\t-Resultat de 'Publie': %s\n", res ? "Success" : "Echec");
}
