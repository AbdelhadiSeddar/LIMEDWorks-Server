#ifndef DB_POSTGRES_H
#define DB_POSTGRES_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "../lib/cJSON.h"

#include "libpq-fe.h"
#include "structs.h"
#include "../vars.h"

#define __DB_INIS_CONNECTION \
  PGconn *con = db_pg_get_Connection(); \
  PGresult *res;

#define __DB_FREE_RESULT \
  PQclear(res);

#define __DB_END \
  db_pg_rel_conn(con);

extern int __DB_PG_INIT;

extern int    db_pg_initialize();
extern PGconn *db_pg_get_conn();
extern void    db_pg_rel_conn(PGconn *conn);

extern ADMIN  *db_pg_admin_get(cJSON *Request);

extern MEMBRE *db_pg_membre_get(cJSON *Request);

extern EQUIPE *db_pg_equipe_get(cJSON *Request);

extern CHAPITRE *db_pg_chap_get(cJSON *Request);

extern COMMUNICATION *db_pg_comm_get(cJSON *Request);

extern PUBLICATION *db_pg_pub_get(cJSON *Request);

extern OUVRAGE *db_pg_ouv_get(cJSON *Request);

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

#define __DB_PG_QUERY_DEFINE_TABLE \
"BEGIN;\
\
\
CREATE TABLE IF NOT EXISTS public.\"Admin\"\
(\
    \"idA\" serial NOT NULL,\
    \"emailA\" character varying(30) NOT NULL,\
    \"mdpsA\" character varying(25) NOT NULL,\
    PRIMARY KEY (\"idA\")\
);\
\
CREATE TABLE IF NOT EXISTS public.\"Membre\"\
(\
    \"idM\" serial NOT NULL,\
    \"numEqp\" integer NOT NULL,\
    \"nomM\" character varying(30) NOT NULL,\
    \"prenomM\" character varying(30) NOT NULL,\
    grade character varying(30) NOT NULL,\
    \"emailM\" character varying(30) NOT NULL,\
    \"mdpsM\" character varying(25) NOT NULL,\
    PRIMARY KEY (\"idM\", \"numEqp\"),\
    CONSTRAINT un_mem UNIQUE (\"idM\")\
);\
\
CREATE TABLE IF NOT EXISTS public.\"Equipe\"\
(\
    \"numEqp\" integer NOT NULL,\
    \"intituleEqp\" character varying(50) NOT NULL,\
    \"chefEqp\" integer NOT NULL,\
    acronyme character varying(12) NOT NULL,\
    domaine character varying(30) NOT NULL,\
    PRIMARY KEY (\"numEqp\"),\
    CONSTRAINT un_eqp UNIQUE (\"numEqp\")\
);\
\
CREATE TABLE IF NOT EXISTS public.\"Publie\"\
(\
    \"idM\" integer NOT NULL,\
    \"idProd\" bigint NOT NULL,\
    date bigint NOT NULL,\
    PRIMARY KEY (\"idM\", \"idProd\"),\
    CONSTRAINT un_mem_prod UNIQUE (\"idM\", \"idProd\")\
);\
\
CREATE TABLE IF NOT EXISTS public.\"Production\"\
(\
    \"idProd\" bigserial NOT NULL,\
    valide boolean NOT NULL,\
    identifiant character varying(50) NOT NULL,\
    supprime boolean NOT NULL,\
    PRIMARY KEY (\"idProd\"),\
    CONSTRAINT un_prod UNIQUE (\"idProd\")\
);\
\
CREATE TABLE IF NOT EXISTS public.\"Publication\"\
(\
    \"idProd\" bigint NOT NULL,\
    \"titrePub\" character varying(150) NOT NULL,\
    \"titreJournal\" character varying(100) NOT NULL,\
    \"volumePub\" character varying(30),\
    \"numPage\" character varying(15),\
    \"intervalPagesPub\" character varying(30) NOT NULL,\
    \"datePub\" bigint NOT NULL,\
    type character varying(15) NOT NULL,\
    PRIMARY KEY (\"idProd\"),\
    CONSTRAINT um_pub UNIQUE (\"idProd\")\
);\
\
CREATE TABLE IF NOT EXISTS public.\"Communication\"\
(\
    \"idProd\" bigint NOT NULL,\
    \"titreCom\" character varying(130) NOT NULL,\
    \"titreManifestation\" character varying(100) NOT NULL,\
    \"dateComDeb\" bigint NOT NULL,\
    \"dateComFin\" bigint NOT NULL,\
    lieu character varying(40) NOT NULL,\
    \"typeCom\" character varying(15) NOT NULL,\
    PRIMARY KEY (\"idProd\"),\
    CONSTRAINT un_com UNIQUE (\"idProd\")\
);\
\
CREATE TABLE IF NOT EXISTS public.\"Ouvrage\"\
(\
    \"idProd\" bigint NOT NULL,\
    \"intituleOuv\" character varying(130) NOT NULL,\
    \"editionOuv\" character varying(80) NOT NULL,\
    \"lieuPublicationOuv\" character varying(50) NOT NULL,\
    \"volumeOuv\" character varying(25) NOT NULL,\
    \"datePublicationOuv\" bigint NOT NULL,\
    \"nbrPages\" integer NOT NULL,\
    PRIMARY KEY (\"idProd\"),\
    CONSTRAINT un_ouv UNIQUE (\"idProd\")\
);\
\
CREATE TABLE IF NOT EXISTS public.\"Chapitre\"\
(\
    \"idProd\" bigint NOT NULL,\
    \"intituleChap\" character varying(130) NOT NULL,\
    \"editionChap\" character varying(80) NOT NULL,\
    \"lieuPublicationChap\" character varying(50) NOT NULL,\
    \"volumeChap\" character varying(25) NOT NULL,\
    \"datePublicationChap\" bigint NOT NULL,\
    \"intervalPagesChap\" character varying(30) NOT NULL,\
    PRIMARY KEY (\"idProd\"),\
    CONSTRAINT un_chap UNIQUE (\"idProd\")\
);\
\
ALTER TABLE IF EXISTS public.\"Membre\"\
    ADD CONSTRAINT fk_eqp FOREIGN KEY (\"numEqp\")\
    REFERENCES public.\"Equipe\" (\"numEqp\") MATCH SIMPLE\
    ON UPDATE NO ACTION\
    ON DELETE NO ACTION\
    NOT VALID;\
\
\
ALTER TABLE IF EXISTS public.\"Equipe\"\
    ADD CONSTRAINT fk_chef FOREIGN KEY (\"chefEqp\")\
    REFERENCES public.\"Membre\" (\"idM\") MATCH SIMPLE\
    ON UPDATE NO ACTION\
    ON DELETE NO ACTION\
    NOT VALID;\
\
\
ALTER TABLE IF EXISTS public.\"Publie\"\
    ADD CONSTRAINT fk_membre FOREIGN KEY (\"idM\")\
    REFERENCES public.\"Membre\" (\"idM\") MATCH SIMPLE\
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
\
ALTER TABLE IF EXISTS public.\"Publication\"\
    ADD CONSTRAINT fk_prod FOREIGN KEY (\"idProd\")\
    REFERENCES public.\"Production\" (\"idProd\") MATCH SIMPLE\
    ON UPDATE NO ACTION\
    ON DELETE NO ACTION\
    NOT VALID;\
\
\
ALTER TABLE IF EXISTS public.\"Communication\"\
    ADD CONSTRAINT fk_prod FOREIGN KEY (\"idProd\")\
    REFERENCES public.\"Production\" (\"idProd\") MATCH SIMPLE\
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
\
\
ALTER TABLE IF EXISTS public.\"Chapitre\"\
    ADD CONSTRAINT fk_prod FOREIGN KEY (\"idProd\")\
    REFERENCES public.\"Production\" (\"idProd\") MATCH SIMPLE\
    ON UPDATE NO ACTION\
    ON DELETE NO ACTION\
    NOT VALID;\
\
END;"

#endif

