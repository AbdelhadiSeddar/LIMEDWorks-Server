#ifndef STRUCTS_H
#define STRUCTS_H
#include <time.h>
typedef struct ADMIN_t {
  int ID;
  char *email;
  char *PASS;
} ADMIN;

typedef struct MEMBRE_t {
  int ID;
  int IDEq;
  char *NOM;
  char *PRENOM;
  char *GRADE;
  char *EMAIL;
  char *MDPS;
} MEMBRE;

typedef struct EQUIPE_t {
  int ID;
  int IDCHEF;
  char *INTITULE;
  char *ACRONYM;
  char *DOMAINE;
} EQUIPE;

typedef struct CHAPITRE_t {
  int ID;
  int VALIDE;
  char *IDENTIFIANT;
  char *INTITULE;
  char *EDITION;
  char *LIEU;
  time_t DATE;
  char *INTERVAL;
} CHAPITRE;

typedef struct COMMUNICATION_t {
  int ID;
  int VALIDE;
  char *IDENTIFIANT;
  char *TITRECOM;
  char *TITREMAN;
  time_t DATE;
  char *LIEU;
  char *TYPE;
} COMMUNICATION;

typedef struct PUBLICATION_t {
  int ID;
  int VALIDE;
  char *IDENTIFIANT;
  char *TITREPUB;
  char *TITREJRNL;
  int NPAGE;
  char *INTERVAL_P;
  time_t DATE;
  char *TYPE;
} PUBLICATION;

typedef struct OUVRAGE_t {
  int ID;
  int VALIDE;
  char *IDENTIFIANT;
  char *INTITULE;
  char *EDITION;
  char *LIEU;
  char *VOLUME;
  time_t date;
  int NPAGES;
} OUVRAGE;

#endif
