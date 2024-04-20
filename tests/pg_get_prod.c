
#include "../src/server.h"
#include <stdlib.h>
#include <time.h>

int main()
{

  db_pg_initialize();
  
    int64_t id = db_pg_new_production("IDE", "chapitre");

  printf("Added Production: %"PRIx64"\n", id);
  if(id < 1)
  {
    exit(EXIT_FAILURE);
  }
  int re = db_pg_new_chapitre(
    id,
    "Intitule",
    "Edition 1",
    "Lieu",
    "12",
    time(NULL),
    ".:wq"
  );

  printf("Added Chapitre: %d\n", re);
  if(re != 1)
  {
    exit(EXIT_FAILURE);
  }

  printf("Trying To Get a value:\n\n");

  int n;
  CHAPITRE **CHAPS;
  re = db_pg_get_chapitre(
    &n,
    &CHAPS,
    NULL,
    -1,
    NULL,
    NULL,
    NULL,
    NULL,
    -1,
    -1,
    NULL
  );

  if(re != 1)
    exit(EXIT_FAILURE);

/*
  for(int i = 0; i < n ; i++)
  {
    printf("Chapitre ID: %"PRIx64" \n", CHAPS[i]->ID);
    printf("\t- Valide %s\n", CHAPS[i]->VALIDE ? "TRUE": "FALSE");
    printf("\t- Supprime %s\n", CHAPS[i]->SUPPRIMER ? "TRUE" : "FALSE");
    printf("\t- IDENTIFIANT %s\n", CHAPS[i]->IDENTIFIANT);
    printf("\t- Type Productions %s\n", CHAPS[i]->TYPEPROD);
    printf("\t- Intitule %s\n", CHAPS[i]->INTITULE);
    printf("\t- Edition %s\n", CHAPS[i]->EDITION);
    printf("\t- Lieu %s\n", CHAPS[i]->LIEU);
    printf("\t- Volume %s\n", CHAPS[i]->VOLUME);
    printf("\t- Date %s", ctime(&(CHAPS[i]->DATE)));
    printf("\t- Interval %s\n", CHAPS[i]->INTERVAL);
  }
*/
  printf("Found %d Chapitres\n", n);

  id = db_pg_new_production("IDE COM", "communication");
  printf("Added Product %"PRIx64"\n", id);
  re = db_pg_new_communication(
    id,
    "Titre test",
    "Manifest",
    time(NULL),
    time(NULL) +1000,
    "Test Place",
    "International"
  );
  printf("Added communication %d\n", re);

  if(re != 1)
    exit(EXIT_FAILURE);

  n = 0;
  COMMUNICATION** COMS;
  re = db_pg_get_communication(
    &n, 
    &COMS, 
    NULL, 
    -1, 
    NULL, 
    NULL, 
    -1, 
    -1, 
    NULL, 
    NULL
  );
  if(re != 1)
    exit(EXIT_FAILURE);
  printf("Found %d Communications\n", n);
  /* 
  for(int i = 0 ; i < n ; i++)
  {
    printf("Communication ID: %"PRIx64"\n", COMS[i]->ID);
    printf("\t- Valide %s\n", COMS[i]->VALIDE ? "TRUE": "FALSE");
    printf("\t- Supprime %s\n", COMS[i]->SUPPRIMER ? "TRUE" : "FALSE");
    printf("\t- IDENTIFIANT %s\n", COMS[i]->IDENTIFIANT);
    printf("\t- Type Productions %s\n", COMS[i]->TYPEPROD);
    printf("\t- Titre Communication %s\n", COMS[i]->TITRECOM);
    printf("\t- Titre Manifestation %s\n", COMS[i]->TITREMAN);
    printf("\t- Date Debut Communication %s", ctime(&(COMS[i]->DATEDEB)));
    printf("\t- Date Fin Communication %s", ctime(&(COMS[i]->DATEFIN)));
    printf("\t- Lieu Communication %s\n", COMS[i]->LIEU);
    printf("\t- Type Communication %s\n", COMS[i]->TYPE);
  }
  */

  id = db_pg_new_production("IDE oUV", "publication");
  printf("Added Product %"PRIx64"\n", id);
  re = db_pg_new_ouvrage(
    id, 
    "Intitule Ouvrage", 
    "Edition Ouvrage", 
    "Lieu", 
    "12", 
    time(NULL), 
    256
  );
  if(re != 1)
    exit(EXIT_FAILURE);

  n = 0;
  OUVRAGE** OUVS;
  re = db_pg_get_ouvrage(
    &n, 
    &OUVS, 
    NULL, 
    -1, 
    NULL, 
    NULL, 
    NULL, 
    NULL, 
    -1, 
    -1
  );
  if(re != 1)
    exit(EXIT_FAILURE);

  for(int i = 0 ; i < n ; i++)
  {
    printf("Ouvrage ID: %"PRIx64"\n", OUVS[i]->ID);
    printf("\t- Valide %s\n", OUVS[i]->VALIDE ? "TRUE": "FALSE");
    printf("\t- Supprime %s\n", OUVS[i]->SUPPRIMER ? "TRUE" : "FALSE");
    printf("\t- IDENTIFIANT %s\n", OUVS[i]->IDENTIFIANT);
    printf("\t- Type Productions %s\n", OUVS[i]->TYPEPROD);
    printf("\t- Intitule Ouvrage %s\n", OUVS[i]->INTITULE);
    printf("\t- Edition Ouvrage %s\n", OUVS[i]->EDITION);
    printf("\t- Volume %s \n", OUVS[i]->VOLUME);
    printf("\t- Date Fin Communication %s", ctime(&(OUVS[i]->DATE)));
    printf("\t- Lieu Ouvrage %s\n", OUVS[i]->LIEU);
    printf("\t- Nombre Pages %d\n", OUVS[i]->NPAGES);
  }

  id = db_pg_new_production("IDE PUB", "publication");
  printf("Added Product %"PRIx64"\n", id);
  re = db_pg_new_publication(
    id, 
    "Titre Pub", 
    "Titre Journal", 
    "1", 
    "2500", 
    "255-266", 
    time(NULL),
    "National"
  );
  printf("Added Publication : %d\n", re);
  if(re != 1)
    exit(EXIT_FAILURE);
  n = 0;
  PUBLICATION ** PUBS;

  re = db_pg_get_publication(
    &n, 
    &PUBS, 
    NULL, 
    -1, 
    NULL, 
    NULL, 
    NULL, 
    NULL, 
    NULL, 
    -1, 
    NULL
  );
  if(re != 1)
    exit(EXIT_FAILURE);
  printf("Found %d publications\n", n);
  /*
  for(int i = 0 ; i < n ; i++)
  {
    printf("Publication ID: %"PRIx64"\n", PUBS[i]->ID);
    printf("\t- Valide %s\n", PUBS[i]->VALIDE ? "TRUE": "FALSE");
    printf("\t- Supprime %s\n", PUBS[i]->SUPPRIMER ? "TRUE" : "FALSE");
    printf("\t- IDENTIFIANT %s\n", PUBS[i]->IDENTIFIANT);
    printf("\t- Type Productions %s\n", PUBS[i]->TYPEPROD);
    printf("\t- Titre Publication %s\n", PUBS[i]->TITREPUB);
    printf("\t- Titre Journal %s\n", PUBS[i]->TITREJRNL);
    printf("\t- Volume %s\n", PUBS[i]->VOLUME);
    printf("\t- Interval Pages %s\n", PUBS[i]->INTERVALPAGES);
    printf("\t- Date Publication %s", ctime(&(COMS[i]->DATEDEB)));
    printf("\t- Type Communication %s\n", COMS[i]->TYPE);
  }
  */

  return EXIT_SUCCESS;
}
