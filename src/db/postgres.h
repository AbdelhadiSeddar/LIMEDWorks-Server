#ifndef DB_POSTGRES_H
#define DB_POSTGRES_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "../lib/cJSON.h"

#include <postgresql/libpq-fe.h>
#include <postgresql/postgres_ext.h>
#include "structs.h"
#include "../vars.h"

#define __DB_PG_OID_INT     23
#define __DB_PG_OID_BIGINT  20
#define __DB_PG_OID_TEXT    0
#define __DB_PG_OID_BOOLEAN 16

#define __DB_PG_FORMAT_BINARY 1
#define __DB_PG_FORMAT_STRING 0

#define __DB_PG_CONN_INIS \
  PGconn *con = db_pg_get_conn(); \
  PGresult *res; \
  if(con == NULL) \
  { \
    __DB_PG_CONN_END \
    return -1; \
  } 

#define __DB_PG_TABLES_INIS(nArguments) \
  Oid types[nArguments]; \
  char *args[nArguments]; \
  int lens[nArguments]; \
  int form[nArguments]; 

#define __DB_PG_CAST_ARGS_TABLE (const char * const *)

#define __DB_PG_FREE_RESULT \
  PQclear(res);

#define __DB_PG_CONN_END \
  db_pg_rel_conn(con);

extern int __DB_PG_INIT;

extern int    db_pg_initialize();
extern PGconn *db_pg_get_conn();
extern void    db_pg_rel_conn(PGconn *conn);

#pragma region [Inserting New Values]

extern int db_pg_new_membre(
  const char* Nom, 
  const char* Prenom, 
  const char* Grade, 
  const char* Email, 
  const char* Mdps
);
extern int db_pg_new_externe(
  const char* Nom, 
  const char* Prenom
);
extern int db_pg_new_equipe(
  int numEqp,
  const char* IntituleEquipe,  
  const char* Acronym, 
  const char* Domaine
);
extern int db_pg_new_publie_membres(
  int nPersonnes,
  int *IDPersonnes,
  int64_t IDProduction
);
extern int64_t db_pg_new_production(
  const char* Identifiant,
  const char* TypeProd
);
extern int db_pg_new_chapitre(
  int64_t IDProduction, 
  const char* IntituleChapitre,
  const char* EditionChapitre,
  const char* LieuPublication,
  const char* Volume, 
  int64_t DatePublication,
  const char* IntervalPages
);
extern int db_pg_new_communication(
  int64_t IDProduction,
  const char* TitreCommunication,
  const char* TitreManifestation,
  int64_t DateDebut,
  int64_t DateFin,
  const char* LieuCommunication,
  const char* TypeCommunication
);
extern int db_pg_new_ouvrage(
  int64_t IDProduction,
  const char* IntituleOuvrage,
  const char* EditionOuvrage,
  const char* LieuPublication,
  const char* Volume,
  int64_t DatePublication,
  int NbrPages
);
extern int db_pg_new_publication(
  int64_t IDProduction,
  const char* TitrePublication,
  const char* TitreJournal,
  const char* VolumePublication,
  const char* NumeroPage,
  const char* IntervalPagesPub,
  int64_t Date,
  const char* Type  
);
#pragma endregion

#pragma region [Deleting Values]

extern int db_pg_del_production(
  int64_t IDProduction
);

#pragma endregion

#pragma region [Checking Values]
extern int db_pg_chck_admin(
  const char* email,
  const char* mdps
);
extern int db_pg_chck_externe(
  int IDPersonne,
  const char* Nom, 
  const char* Prenom
);
extern int db_pg_chck_equipe(
  int NumEqp,
  const char* IntituleEquipe,
  int chefEqp,
  const char* Acronym,
  const char* Domaine
);
extern int db_pg_chck_membre(
  int IDPersonne,
  const char* Nom, 
  const char* Prenom, 
  const char* Grade, 
  const char* Email, 
  const char* Mdps
);
extern int db_pg_chck_production(
  int64_t IDProduction,
  const char* Identifiant
);
extern int db_pg_chck_chapitre(
  int64_t IDProduction, 
  const char* IntituleChapitre,
  const char* EditionChapitre,
  const char* LieuPublication,
  const char* Volume, 
  int64_t DatePublication,
  const char* IntervalPages
);
extern int db_pg_chck_communication(
  int64_t IDProduction,
  const char* TitreCommunication,
  const char* TitreManifestation,
  int64_t DateDebut,
  int64_t DateFin,
  const char* LieuCommunication,
  const char* TypeCommunication
);
extern int db_pg_chck_ouvrage(
  int64_t IDProduction,
  const char* IntituleOuvrage,
  const char* EditionOuvrage,
  const char* LieuPublication,
  const char* Volume,
  int64_t DatePublication,
  int NbrPages
);
extern int db_pg_chck_publication(
  int64_t IDProduction,
  const char* TitrePublication,
  const char* TitreJournal,
  const char* VolumePublication,
  const char* NumeroPage,
  const char* IntervalPagesPub,
  int64_t Date,
  const char* Type 
);
extern int db_pg_chck_publie(
  int IDPersonne,
  int64_t IDProduction,
  int64_t Date
);
#pragma endregion
#pragma region [Getting Values]
extern int db_pg_get_equipes(
  int*        nReturns,
  EQUIPE***   Returns,
  int*        NumEqp,
  int         nEquipes,
  const char* IntituleEquipe,
  int         chefEqp,
  const char* Acronym,
  const char* Domaine
);
int db_pg_get_personne(
  int *       nReturns,
  PERSONNE*** Returns,
  int*        IDPersonnes,
  int         nPersonnes,
  int         Valide,
  int         Supprime,
  int         NumEqp,
  const char* Nom,
  const char* Prenom,
  const char* Grade,
  const char* Email,
  const char* Mdps,
  const char* typepers
);
extern int db_pg_get_membre(
  int*        nReturns,
  PERSONNE*** Return,
  int *       IDPersonnes,
  int         nPersonnes,
  int         Valide,
  int         Supprime,
  int         NumEqp,
  const char* Nom, 
  const char* Prenom, 
  const char* Grade, 
  const char* Email, 
  const char* Mdps
);
extern int db_pg_get_externe(
  int*        nReturns,
  PERSONNE*** Returns,
  int *       IDPersonnes,
  int         nPersonnes,
  const char* Nom, 
  const char* Prenom
);
extern int db_pg_get_publie(
  int *       nReturns,
  PUBLIE ***  Returns,
  int *       IDPersonnes,
  int         nPersonnes,
  int64_t *   IDProductions,
  int         nProductions,
  int64_t     DateDebut,
  int64_t     DateFin
);
extern int db_pg_get_publishers(
  int *     nReturns,
  int **    Returns,
  int64_t * IDProductions,
  int       nProductions,
  int64_t   DateDebut,
  int64_t   DateFin
);
extern int db_pg_get_production(
  int*          nReturns,
  PRODUCTION*** Returns,
  int           Supprimer,
  int64_t*      IDProductions,
  int           nProductions,
  const char**  Identifiants,
  int           nIdentifiants,
  const char*   TypeProduction
);
extern int db_pg_get_chapitre(
  int*        nReturns,
	CHAPITRE*** Returns,
	int64_t*    IDProductions,
  int         nProductions,
  const char* IntituleChapitre,
  const char* EditionChapitre,
  const char* LieuPublication,
  const char* Volume, 
  int64_t     DatePublicationDeb,
  int64_t     DatePublicationFin,
  const char* IntervalPages
);
extern int db_pg_get_communication(
  int*              nReturns,
  COMMUNICATION***  Returns,
  int64_t *         IDProductions,
  int               nProductions,
  const char*       TitreCommunication,
  const char*       TitreManifestation,
  int64_t           DateDebutA,
  int64_t           DateDebutB,
  int64_t           DateFinA,
  int64_t           DateFinB,
  const char*       LieuCommunication,
  const char*       TypeCommunication
);
extern int db_pg_get_ouvrage(
  int*        nReturns,
  OUVRAGE***  Returns,
  int64_t*    IDProductions,
  int         nProductions,
  const char* IntituleOuvrage,
  const char* EditionOuvrage,
  const char* LieuPublication,
  const char* Volume,
  int64_t     DatePublicationA,
  int64_t     DatePublicationB,
  int         NbrPages
);
extern int db_pg_get_publication(
  int*            nReturns,
  PUBLICATION***  Returns,
  int64_t*        IDProductions,
  int             nProductions,
  const char*     TitrePublication,
  const char*     TitreJournal,
  const char*     VolumePublication,
  const char*     NumeroPage,
  const char*     IntervalPagesPub,
  int64_t         DateA,
  int64_t         DateB,
  const char*     Type 
);
extern int db_pg_get_years(
  int*        nReturns,  
  int64_t**   Returns
);
#pragma endregion
#pragma region [Updating Values]
extern int db_pg_updt_equipe(
  int         NumEqp,
  int         NewNumEqp,
  const char* IntituleEquipe,
  int         chefEqp,
  const char* Acronym,
  const char* Domaine
);
extern int db_pg_updt_admin(
    int IDAdmin,
    const char *Mdps
);
extern int db_pg_updt_membre(
    int IDPersonne,
    int Valide,
    int Supprime,
    int NumEqp,
    const char *Nom,
    const char *Prenom,
    const char *Grade,
    const char *Email,
    const char *Mdps);
extern int db_pg_updt_externe(
  int IDPersonne,
  const char *Nom,
  const char *Prenom
);
extern int db_pg_updt_production(
  int64_t       IDProduction,
  int           Supprimer,
  const char*   Identifiant,
  const char**  TypeProdOut
);
extern int db_pg_updt_chapitre(
  int64_t     IDProduction,
  const char* IntituleChapitre,
  const char* EditionChapitre,
  const char* LieuPublication,
  const char* Volume, 
  int64_t     DatePublication,
  const char* IntervalPages
);
extern int db_pg_updt_communication(
  int64_t     IDProduction,
  const char* TitreCommunication,
  const char* TitreManifestation,
  int64_t     DateDebut,
  int64_t     DateFin,
  const char* LieuCommunication,
  const char* TypeCommunication
);
extern int db_pg_updt_ouvrage(
  int64_t     IDProduction,
  const char* IntituleOuvrage,
  const char* EditionOuvrage,
  const char* LieuPublication,
  const char* Volume,
  int64_t     DatePublication,
  int         NbrPages
);
extern int db_pg_updt_publication(
  int64_t     IDProduction,
  const char* TitrePublication,
  const char* TitreJournal,
  const char* VolumePublication,
  const char* NumeroPage,
  const char* IntervalPagesPub,
  int64_t     Date,
  const char* Type 
);
#pragma endregion
#pragma region [Inserting New Values Queries]

#define __DB_PG_QUERY_NEW_MEMBRE \
"INSERT INTO public.\"Personne\"\
	(\
	\"numEqp\", \
  \"valide\", \
	\"nomPers\", \
	\"prenomPers\", \
	grade, \
	\"emailM\", \
	\"mdpsM\", \
  \"typePers\"\
	) \
VALUES (\
	-1,\
  FALSE, \
	$1,\
	$2,\
	$3,\
	$4,\
	$5, \
  'membre' )\
RETURNING \"idPers\";"
#define __DB_PG_QUERY_NEW_EXTERNE \
"INSERT INTO public.\"Personne\"\
	(\
	\"nomPers\", \
	\"prenomPers\", \
  \"typePers\"\
	) \
VALUES (\
	$1,\
	$2,\
	'externe')\
RETURNING \"idPers\";"
#define __DB_PG_QUERY_NEW_EQUIPE \
"INSERT INTO public.\"Equipe\"\
	(\
	\"numEqp\", \
	\"intituleEqp\", \
	\"chefEqp\", \
	acronyme, \
	domaine \
	)\
VALUES (\
	$1, \
	$2, \
	1, \
	$3, \
	$4)\
RETURNING \"numEqp\";"
#define __DB_PG_QUERY_NEW_PRODUCTION \
"INSERT INTO public.\"Production\" \
	(\
	identifiant,\
	supprime,\
  typeprod \
	)\
VALUES (\
	$1,\
	FALSE, \
  $2)\
RETURNING \"idProd\";"
#define __DB_PG_QUERY_NEW_CHAPITRE \
"INSERT INTO public.\"Chapitre\" \
	(\
		\"idProd\",\
		\"intituleChap\",\
		\"editionChap\",\
		\"lieuPublicationChap\",\
		\"volumeChap\",\
		\"datePublicationChap\",\
		\"intervalPagesChap\"\
	)\
VALUES (\
	$1,\
	$2,\
	$3,\
	$4,\
	$5,\
	$6,\
	$7);"
#define __DB_PG_QUERY_NEW_COMMUNICATION \
"INSERT INTO public.\"Communication\"\
	(\
		\"idProd\",\
		\"titreCom\",\
		\"titreManifestation\",\
		\"dateComDeb\",\
		\"dateComFin\",\
		lieu,\
		\"typeCom\"\
	)\
VALUES (\
	$1,\
	$2,\
	$3,\
	$4,\
	$5,\
	$6,\
	$7);"
#define __DB_PG_QUERY_NEW_OUVRAGE \
"INSERT INTO public.\"Ouvrage\"\
	(\
		\"idProd\",\
		\"intituleOuv\",\
		\"editionOuv\",\
		\"lieuPublicationOuv\",\
		\"volumeOuv\",\
		\"datePublicationOuv\",\
		\"nbrPages\"\
	)\
VALUES (\
	$1,\
	$2,\
	$3,\
	$4,\
	$5,\
	$6,\
	$7);"
#define __DB_PG_QUERY_NEW_PUBLICATION \
"INSERT INTO public.\"Publication\"\
	(\
		\"idProd\", \
		\"titrePub\",\
		\"titreJournal\", \
		\"volumePub\", \
		\"numPage\", \
		\"intervalPagesPub\", \
		\"datePub\", \
		type)\
VALUES (\
	$1, \
	$2, \
	$3, \
	$4, \
	$5, \
	$6, \
	$7, \
	$8);"
#pragma endregion

#pragma region [Dropping Values Query] 
/// WARNING: ONLY USE THIS WHEN ADDING NEW VALUES HAS FAILED 
/// AND YOU HAVE TO DELETE THE ALREADY ADDED VALUES, NEVER 
/// USE ON API CALLS.
/// USE INSTEAD THE QUERIES STATED IN THE REGION: [Deleting Values Query]
///

#pragma endregion

#pragma region [Deleting Values Query]
/// NOTE: As the request of the LIMED Laboratory
/// "Deleting" a post would only mean:
/// - Productions: Selected Production (if exists)
///   will have their value of "supprime" to TRUE
/// - Client: TBA 
/// //TODO: UPDATE THIS.

#define __DB_PG_QUERY_DELETE_PRODUCTION \
"UPDATE public.\"Production\"\
	SET supprime=TRUE\
	WHERE \"idProd\"= $1;"
#pragma endregion

#pragma reagion [Checking Values Query]
#define __DB_PG_QUERY_CHECK_TABLE \
"SELECT \
CASE WHEN EXISTS\
(\
SELECT 1 FROM information_schema.tables \
WHERE table_name = $1 \
)\
THEN 1 \
ELSE 0 \
END;"
#define __DB_PG_QUERY_CHECK_TYPE_VAR \
"SELECT \
CASE WHEN EXISTS\
(\
SELECT 1 FROM public.\"%s\" \
WHERE %s\
)\
THEN 1 \
ELSE 0 \
END;"
#pragma endregion

#pragma region [Getting Values Query]

#define __DB_PG_QUERY_GET_TYPE_VAR \
"SELECT * FROM public.\"%s\" \
 where %s \
 ORDER BY \"%s\" ASC;"

#define __DB_PG_QUERY_GET_UNIQUE_PUBLISHERS \
"SELECT DISTINCT \"idPers\" FROM public.\"Publie\" \
 WHERE %s ;"

#define __DB_PG_QUERY_GET_YEARS \
"SELECT DISTINCT date_part('year', to_timestamp(date)) AS year \r\n \
 from ( \r\n \
 	SELECT \"datePublicationChap\" AS date \r\n \
 	FROM \r\n \
 		public.\"Chapitre\" \r\n \
 	UNION \r\n \
 	SELECT \"dateComDeb\" as date \r\n \
 	FROM \r\n \
 		public.\"Communication\" \r\n \
 	UNION \r\n \
 	SELECT \"datePublicationOuv\" as date \r\n \
 	FROM \r\n \
 		public.\"Ouvrage\" \r\n \
 	UNION \r\n \
 	SELECT \"datePub\" as date \r\n \
 	FROM \r\n \
 		public.\"Publication\" \r\n \
 ) \r\n \
 ORDER BY year DESC;"

#pragma endregion

#pragma region [Updating Values Query]
#define __DB_PG_QUERY_UPDT_TYPE_VAR \
"UPDATE \"%s\" \
SET %s \
WHERE "
#pragma endregion

#define __DB_PG_QUERY_DEFINE_TABLE \
"BEGIN;\
\
\
CREATE TABLE IF NOT EXISTS public.\"Admin\"\
(\
    \"idA\" serial NOT NULL,\
    \"emailA\" character varying(70) COLLATE pg_catalog.\"default\" NOT NULL,\
    \"mdpsA\" character varying(35) COLLATE pg_catalog.\"default\" NOT NULL,\
    CONSTRAINT \"Admin_pkey\" PRIMARY KEY (\"idA\")\
);\
\
CREATE TABLE IF NOT EXISTS public.\"Chapitre\"\
(\
    \"idProd\" bigint NOT NULL,\
    \"intituleChap\" character varying(130) COLLATE pg_catalog.\"default\" NOT NULL,\
    \"editionChap\" character varying(80) COLLATE pg_catalog.\"default\" NOT NULL,\
    \"lieuPublicationChap\" character varying(50) COLLATE pg_catalog.\"default\" NOT NULL,\
    \"volumeChap\" character varying(25) COLLATE pg_catalog.\"default\" NOT NULL,\
    \"datePublicationChap\" bigint NOT NULL,\
    \"intervalPagesChap\" character varying(30) COLLATE pg_catalog.\"default\" NOT NULL,\
    CONSTRAINT un_chap PRIMARY KEY (\"idProd\")\
);\
\
CREATE TABLE IF NOT EXISTS public.\"Communication\"\
(\
    \"idProd\" bigint NOT NULL,\
    \"titreCom\" character varying(130) COLLATE pg_catalog.\"default\" NOT NULL,\
    \"titreManifestation\" character varying(100) COLLATE pg_catalog.\"default\" NOT NULL,\
    \"dateComDeb\" bigint NOT NULL,\
    \"dateComFin\" bigint NOT NULL,\
    lieu character varying(40) COLLATE pg_catalog.\"default\" NOT NULL,\
    \"typeCom\" character varying(15) COLLATE pg_catalog.\"default\" NOT NULL,\
    CONSTRAINT un_com PRIMARY KEY (\"idProd\")\
);\
\
CREATE TABLE IF NOT EXISTS public.\"Equipe\"\
(\
    \"numEqp\" integer NOT NULL,\
    \"intituleEqp\" character varying(150) COLLATE pg_catalog.\"default\" NOT NULL,\
    \"chefEqp\" integer NOT NULL,\
    acronyme character varying(12) COLLATE pg_catalog.\"default\" NOT NULL,\
    domaine character varying(50) COLLATE pg_catalog.\"default\" NOT NULL,\
    CONSTRAINT un_eqp PRIMARY KEY (\"numEqp\")\
);\
\
CREATE TABLE IF NOT EXISTS public.\"Personne\"\
(\
    \"idPers\" serial NOT NULL,\
    \"nomPers\" character varying(30) COLLATE pg_catalog.\"default\" NOT NULL,\
    \"prenomPers\" character varying(30) COLLATE pg_catalog.\"default\" NOT NULL,\
    \"typePers\" character varying(7) NOT NULL,\
    \"numEqp\" integer DEFAULT -1,\
    grade character varying(30) COLLATE pg_catalog.\"default\",\
    valide boolean DEFAULT false,\
    supprime boolean DEFAULT false, \
    \"emailM\" character varying(70) COLLATE pg_catalog.\"default\",\
    \"mdpsM\" character varying(35) COLLATE pg_catalog.\"default\",\
    CONSTRAINT \"Membre_pkey\" PRIMARY KEY (\"idPers\", \"numEqp\"),\
    CONSTRAINT un_mem UNIQUE (\"idPers\")\
);\
\
CREATE TABLE IF NOT EXISTS public.\"Ouvrage\"\
(\
    \"idProd\" bigint NOT NULL,\
    \"intituleOuv\" character varying(130) COLLATE pg_catalog.\"default\" NOT NULL,\
    \"editionOuv\" character varying(80) COLLATE pg_catalog.\"default\" NOT NULL,\
    \"lieuPublicationOuv\" character varying(50) COLLATE pg_catalog.\"default\" NOT NULL,\
    \"volumeOuv\" character varying(25) COLLATE pg_catalog.\"default\" NOT NULL,\
    \"datePublicationOuv\" bigint NOT NULL,\
    \"nbrPages\" integer NOT NULL,\
    CONSTRAINT un_ouv PRIMARY KEY (\"idProd\")\
);\
\
CREATE TABLE IF NOT EXISTS public.\"Production\"\
(\
    \"idProd\" bigserial NOT NULL,\
    identifiant character varying(150) COLLATE pg_catalog.\"default\" NOT NULL,\
    supprime boolean NOT NULL,\
    typeprod character varying(50) COLLATE pg_catalog.\"default\" NOT NULL,\
    CONSTRAINT un_prod PRIMARY KEY (\"idProd\")\
);\
\
CREATE TABLE IF NOT EXISTS public.\"Publication\"\
(\
    \"idProd\" bigint NOT NULL,\
    \"titrePub\" character varying(150) COLLATE pg_catalog.\"default\" NOT NULL,\
    \"titreJournal\" character varying(100) COLLATE pg_catalog.\"default\" NOT NULL,\
    \"volumePub\" character varying(30) COLLATE pg_catalog.\"default\",\
    \"numPage\" character varying(15) COLLATE pg_catalog.\"default\",\
    \"intervalPagesPub\" character varying(30) COLLATE pg_catalog.\"default\" NOT NULL,\
    \"datePub\" bigint NOT NULL,\
    type character varying(15) COLLATE pg_catalog.\"default\" NOT NULL,\
    CONSTRAINT um_pub PRIMARY KEY (\"idProd\")\
);\
\
CREATE TABLE IF NOT EXISTS public.\"Publie\"\
(\
    \"idPers\" integer NOT NULL,\
    \"idProd\" bigint NOT NULL,\
    date bigint NOT NULL,\
    CONSTRAINT un_mem_prod PRIMARY KEY (\"idPers\", \"idProd\")\
);\
\
INSERT INTO public.\"Admin\" ( \
	\"emailA\",  \
	\"mdpsA\" \
	) \
VALUES ( \
	'admin.limed@univ-bejaia.dz',  \
	'f6fdffe48c908deb0f4c3bd36c032e72' \
); \
INSERT INTO public.\"Equipe\"\
	(\
	\"numEqp\", \
	\"intituleEqp\", \
	\"chefEqp\", \
	acronyme, \
	domaine \
	)\
VALUES (\
	-1, \
	'Aucune Equipe', \
	1, \
	'None', \
	'None');\
\
\
INSERT INTO public.\"Personne\"\
	(\
	\"numEqp\", \
	\"nomPers\", \
	\"prenomPers\", \
	grade, \
	\"emailM\", \
	\"mdpsM\", \
	\"typePers\" \
	) \
VALUES (\
	-1,\
	'Aucun Chef',\
	'',\
	'',\
	'',\
	'',\
	'membre');\
ALTER TABLE IF EXISTS public.\"Chapitre\"\
    ADD CONSTRAINT fk_prod FOREIGN KEY (\"idProd\")\
    REFERENCES public.\"Production\" (\"idProd\") MATCH SIMPLE\
    ON UPDATE NO ACTION\
    ON DELETE NO ACTION\
    NOT VALID;\
CREATE INDEX IF NOT EXISTS un_chap\
    ON public.\"Chapitre\"(\"idProd\");\
\
\
ALTER TABLE IF EXISTS public.\"Communication\"\
    ADD CONSTRAINT fk_prod FOREIGN KEY (\"idProd\")\
    REFERENCES public.\"Production\" (\"idProd\") MATCH SIMPLE\
    ON UPDATE NO ACTION\
    ON DELETE NO ACTION\
    NOT VALID;\
CREATE INDEX IF NOT EXISTS un_com\
    ON public.\"Communication\"(\"idProd\");\
\
\
ALTER TABLE IF EXISTS public.\"Equipe\"\
    ADD CONSTRAINT fk_chef FOREIGN KEY (\"chefEqp\")\
    REFERENCES public.\"Personne\" (\"idPers\") MATCH SIMPLE\
    ON UPDATE NO ACTION\
    ON DELETE NO ACTION\
    NOT VALID;\
\
\
ALTER TABLE IF EXISTS public.\"Personne\"\
    ADD CONSTRAINT fk_eqp FOREIGN KEY (\"numEqp\")\
    REFERENCES public.\"Equipe\" (\"numEqp\") MATCH SIMPLE\
    ON UPDATE NO ACTION\
    ON DELETE NO ACTION\
    NOT VALID;\
\
\
ALTER TABLE IF EXISTS public.\"Ouvrage\"\
    ADD CONSTRAINT fk_prod FOREIGN KEY (\"idProd\")\
    REFERENCES public.\"Production\" (\"idProd\") MATCH SIMPLE\
    ON UPDATE NO ACTION\
    ON DELETE NO ACTION\
    NOT VALID;\
CREATE INDEX IF NOT EXISTS un_ouv\
    ON public.\"Ouvrage\"(\"idProd\");\
\
\
ALTER TABLE IF EXISTS public.\"Publication\"\
    ADD CONSTRAINT fk_prod FOREIGN KEY (\"idProd\")\
    REFERENCES public.\"Production\" (\"idProd\") MATCH SIMPLE\
    ON UPDATE NO ACTION\
    ON DELETE NO ACTION\
    NOT VALID;\
CREATE INDEX IF NOT EXISTS um_pub\
    ON public.\"Publication\"(\"idProd\");\
\
\
ALTER TABLE IF EXISTS public.\"Publie\"\
    ADD CONSTRAINT fk_membre FOREIGN KEY (\"idPers\")\
    REFERENCES public.\"Personne\" (\"idPers\") MATCH SIMPLE\
    ON UPDATE NO ACTION\
    ON DELETE NO ACTION\
    NOT VALID;\
\
\
ALTER TABLE IF EXISTS public.\"Publie\"\
    ADD CONSTRAINT fk_prod FOREIGN KEY (\"idProd\")\
    REFERENCES public.\"Production\" (\"idProd\") MATCH SIMPLE\
    ON UPDATE NO ACTION\
    ON DELETE NO ACTION\
    NOT VALID;\
\
END;"

#endif

