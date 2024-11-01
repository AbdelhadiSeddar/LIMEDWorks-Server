#ifndef STRUCTS_H
#define STRUCTS_H
#include <inttypes.h>
typedef struct ADMIN_t {
  int ID;
  char *email;
  char *PASS;
} ADMIN;
typedef struct PERSONNE_t {
  int ID;
  int IDEq;
  char *TYPEPERS;
  char *NOM;
  char *PRENOM;
  char *GRADE;
  char *EMAIL;
  char *MDPS;
} PERSONNE;

typedef struct EQUIPE_t {
  int ID;
  int IDCHEF;
  char *INTITULE;
  char *ACRONYM;
  char *DOMAINE;
} EQUIPE;

typedef struct PRODUCTION_t{
  int64_t ID;
  char *IDENTIFIANT;
  int SUPPRIMER;
  char *TYPEPROD;
} PRODUCTION;

typedef struct CHAPITRE_t {
  int64_t ID;
  char *IDENTIFIANT;
  int SUPPRIMER;
  char *TYPEPROD;
  char *INTITULE;
  char *EDITION;
  char *LIEU;
  char *VOLUME;
  int64_t DATE;
  char *INTERVAL;
} CHAPITRE;

typedef struct COMMUNICATION_t {
  int64_t ID;
  char *IDENTIFIANT;
  int SUPPRIMER;
  char *TYPEPROD;
  char *TITRECOM;
  char *TITREMAN;
  int64_t DATEDEB;
  int64_t DATEFIN;
  char *LIEU;
  char *TYPE;
} COMMUNICATION;

typedef struct PUBLICATION_t {
  int64_t ID;
  char *IDENTIFIANT;
  int SUPPRIMER;
  char *TYPEPROD;
  char *TITREPUB;
  char *TITREJRNL;
  char *NUMPAGE;
  char *VOLUME;
  char *INTERVALPAGES;
  int64_t DATE;
  char *TYPE;
} PUBLICATION;

typedef struct OUVRAGE_t {
  int64_t ID;
  char *IDENTIFIANT;
  int SUPPRIMER;
  char *TYPEPROD;
  char *INTITULE;
  char *EDITION;
  char *LIEU;
  char *VOLUME;
  int64_t DATE;
  int NPAGES;
} OUVRAGE;

typedef struct PUBLIE_t {
  int IDPersonne;
  int64_t IDProduction;
  int64_t Date;
} PUBLIE;

extern void free_admin(ADMIN *);
extern void free_admins(ADMIN **, int);

extern void free_membre(PERSONNE *);
extern void free_membres(PERSONNE **, int);

extern void free_equipe(EQUIPE *);
extern void free_equipes(EQUIPE **, int);

extern void free_production(PRODUCTION *);
extern void free_productions(PRODUCTION **, int);

extern void free_chapitre(CHAPITRE *);
extern void free_chapitres(CHAPITRE **, int);

extern void free_communication(COMMUNICATION *);
extern void free_communications(COMMUNICATION **, int);

extern void free_publication(PUBLICATION *);
extern void free_publications(PUBLICATION **, int);

extern void free_ouvrage(OUVRAGE *);
extern void free_ouvrages(OUVRAGE **, int);

extern void free_publie(PUBLIE *);
extern void free_publies(PUBLIE **, int);
#endif
