#include "postgres.h"
#include "libpq-fe.h"
#include <netinet/in.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>

int __DB_PG_INIT= 0;
typedef struct PG_CONS_SAVE_t PG_CONS_SAVE;
struct PG_CONS_SAVE_t {
  PGconn *        con;
  pthread_mutex_t m;
  PG_CONS_SAVE *  next;
};
int             pg_ntables = 9;
char *          pg_tables[] = {"Admin", "Chapitre", "Communication", "Equipe", "Membre", "Ouvrage", "Production" , "Publication", "Publie"};
char *          pg_conninfo;
PG_CONS_SAVE *  pg_cons;
sem_t           pg_cons_sem;
pthread_mutex_t pg_cons_mutex;

int db_pg_initialize()
{
  if(__DB_PG_INIT)
    return __DB_PG_INIT;
  PG_CONS_SAVE *conn;
  pg_conninfo = calloc(100, sizeof(char));
  pthread_mutex_init(&(pg_cons_mutex), NULL);
  snprintf(pg_conninfo, 100,
          "postgresql://%s:%s@%s:%d/%s?connect_timeout=10&application_name=LIMEDWorks-APISerever",
           __DB_USERNAME,
           __DB_PASSWORD,
           __DB_URL,
           __DB_PORT,
           __DB_DATABASE
           );
  sem_init(&pg_cons_sem, 0, __MAX_THREADS);

  for(int i = 0 ; i < __MAX_THREADS ; i++)
  {
    conn = calloc(1, sizeof(PG_CONS_SAVE));
    conn->con = PQconnectdb(pg_conninfo);
    if (PQstatus(conn->con) != CONNECTION_OK)
    {
      pg_cons = conn;
      goto end_db_pg_initalize_err;
    }
    pthread_mutex_init(&(conn->m), NULL);
    conn -> next = pg_cons;
    pg_cons = conn;
  }

  PGconn *con = pg_cons ->con;
  PGresult *res;
  char *tbl[1];
  int lens[1];
  // status = 0; nothing happened yet.
  // status = 1; A Table is missing and is added to tables_missing .
  // but if the currect table that is in check also is missing, 
  // then skip if the loop ended with the value. then the Database Is
  // not Initialzed !
  // 
  // status = 2: Database is Initialized.
  int status;
  int tables_missing[9];
  int ntables_missing = 0;
  
  for(int i  = 0 ; i < pg_ntables ; i++)
  {
    tbl[0] = calloc((lens[0]=strlen(pg_tables[i])), sizeof(char));
    strcpy(tbl[0], pg_tables[i]);
    res = PQexecParams(con,
                       __DB_PG_QUERY_CHECK_TABLE,
                       1,
                       NULL,
                       (const char* const*)tbl ,
                       lens,
                       NULL,
                       0);
    free(tbl[0]);
    if(PQresultStatus(res) != PGRES_TUPLES_OK)
    {
      PQclear(res);
      goto end_db_pg_initalize_err;
    }
    int stt = atoi(PQgetvalue(res, 0, 0));
    status = status == 1 ? 1 : (stt ? 2 : 1);
    if(!stt)
    {
      tables_missing[ntables_missing] = i;
      ntables_missing++;
    }
  }
  printf("Status Base de Donne: %s", status == 2 ? "Normal\n" : ntables_missing < 9 ? "Erreur\n" : "Pas encore definis..");
  if(status < 2)
  {
    if(ntables_missing < pg_ntables)
    {
      fprintf(stderr, "FATALE: La base de Donee manque les tables suivantes:");
      for(int i = 0 ; i < ntables_missing ; i++)
      {
        fprintf(stderr, " %s", pg_tables[tables_missing[i]]);
      }
      fprintf(stderr, ". Backup ASAP!!!\n");
      goto end_db_pg_initalize_err;
    }
    res = PQexec(con, __DB_PG_QUERY_DEFINE_TABLE);
    if (PQresultStatus(res) != PGRES_COMMAND_OK)
    {
      PQclear(res);
      goto end_db_pg_initalize_err;
    }
    PQclear(res);
    printf(" base de Donnees definis\n");
  }
  __DB_PG_INIT = 1;
  return 0;
end_db_pg_initalize_err:;
  fprintf(stderr, "Error: %s\n", PQerrorMessage(conn->con));
  free(pg_conninfo);
  while(pg_cons != NULL)
  {
    PQfinish(pg_cons->con);
    pthread_mutex_destroy(&(pg_cons->m));
    conn = pg_cons;
    pg_cons = pg_cons->next;
    free(conn);
  }
return -1;
}

PGconn *db_pg_get_conn()
{
  sem_wait(&(pg_cons_sem));

  pthread_mutex_lock(&(pg_cons_mutex));
  PG_CONS_SAVE * sv = pg_cons;
  while(sv != NULL)
  {
    if(pthread_mutex_trylock(&(sv->m)) != 0)
    {
      sv = sv->next;
      continue;
    }
    pthread_mutex_unlock(&(pg_cons_mutex));
    return sv->con;
  }
  perror("Error Could not find a valid Connection. Exiting Program.\n");
  exit(EXIT_FAILURE);
}

void db_pg_rel_conn(PGconn *conn)
{
  pthread_mutex_lock(&(pg_cons_mutex));
  PG_CONS_SAVE * sv = pg_cons;
  while(sv != NULL)
  {
    if((sv->con)== conn)
    {
      pthread_mutex_unlock(&(sv->m));
      sem_post(&(pg_cons_sem));
      break;
    }
  }
  pthread_mutex_unlock(&(pg_cons_mutex));
}

#pragma region [Inserting New Values]
int db_pg_new_membre(
  const char* Nom, 
  const char* Prenom, 
  const char* Grade, 
  const char* Email, 
  const char* Mdps
)
{  
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(5)
  
  //types[0] = __DB_PG_OID_INT;
  //int arg = htonl(NumEqp);
  //args[0] = (char *)&arg;
  //lens[0] = sizeof(int);
  //form[0] = __DB_PG_FORMAT_BINARY;

  types[0] = __DB_PG_OID_TEXT;
  args[0] = (char *)Nom;
  lens[0] = 0;
  form[0] = __DB_PG_FORMAT_STRING;

  types[1] = __DB_PG_OID_TEXT;
  args[1] = (char *)Prenom;
  lens[1] = 0;
  form[1] = __DB_PG_FORMAT_STRING;

  types[2] = __DB_PG_OID_TEXT;
  args[2] = (char *)Grade;
  lens[2] = 0;
  form[2] = __DB_PG_FORMAT_STRING;

  types[3] = __DB_PG_OID_TEXT;
  args[3] = (char *)Email;
  lens[3] = 0;
  form[3] = __DB_PG_FORMAT_STRING;

  types[4] = __DB_PG_OID_TEXT;
  args[4] = (char *)Mdps;
  lens[4] = 0;
  form[4] = __DB_PG_FORMAT_STRING;

  res = PQexecParams(
    con,
    __DB_PG_QUERY_NEW_MEMBRE,
    6,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    printf("Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END
    return 0;
  }
  
  int re = atoi(PQgetvalue(res, 0, 0));
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return re;

}

int db_pg_new_equipe(
  int NumEqp, 
  const char* IntituleEquipe, 
  const char* Acronym, 
  const char* Domaine
)
{  
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(4)
  
  types[0] = __DB_PG_OID_INT;
  int arg1 = htonl(NumEqp);
  args[0] = (char *)&arg1;
  lens[0] = sizeof(int);
  form[0] = __DB_PG_FORMAT_BINARY;

  types[1] = __DB_PG_OID_TEXT;
  args[1] = (char *)IntituleEquipe;
  lens[1] = 0;
  form[1] = __DB_PG_FORMAT_STRING;

  types[2] = __DB_PG_OID_TEXT;
  args[2] = (char *)Acronym;
  lens[2] = 0;
  form[2] = __DB_PG_FORMAT_STRING;

  types[3] = __DB_PG_OID_TEXT;
  args[3] = (char *)Domaine;
  lens[3] = 0;
  form[3] = __DB_PG_FORMAT_STRING;

  res = PQexecParams(
    con,
    __DB_PG_QUERY_NEW_EQUIPE,
    4,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    printf("Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return 0;
  }
  
  int re = atoi(PQgetvalue(res, 0, 0));
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return re;
}

int db_pg_new_publie_membres(
  int nMembres,
  int *IDMembres,
  int64_t IDProduction
)
{  
  __DB_PG_CONN_INIS
  time_t tm = time(NULL);
  int count = 0;
  char *Query = calloc(nMembres * 80 + 60, sizeof(char));

  snprintf(Query, 60, "INSERT INTO public.\"Publie\"	(\"idM\", \"idProd\", date) VALUES \r\n");

  for (int i = 0; i < nMembres ; i++) {
    count += 2;
    char *SubQuery = calloc(45, sizeof(char));
    snprintf(SubQuery, 80, 
             "(%d, $%d, $%d)%s", 
             IDMembres[i], 
             count -1,
             count,
             i == (nMembres - 1) ? ";" : ",");
    strcat(Query, SubQuery);
    free(SubQuery);
  }
  __DB_PG_TABLES_INIS(count)
  int64_t idprod = htonll(IDProduction);
  int64_t date = htonll(tm);

  for(int i = 0 ; i < count ; i += 2 )
  {
    types[i] = __DB_PG_OID_BIGINT;
    args[i] = (char *)&idprod;
    lens[i] = sizeof(int64_t);
    form[i] = __DB_PG_FORMAT_BINARY;


    types[i+1] = __DB_PG_OID_BIGINT;
    args[i+1] = (char *)&date;
    lens[i+1] = sizeof(int64_t);
    form[i+1] = __DB_PG_FORMAT_BINARY;
  }

  res = PQexecParams(
    con,
    Query,
    count,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );

  if(PQresultStatus(res) != PGRES_COMMAND_OK)
  {
    printf("Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return 0;
  }
  free(Query);
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return 1;
}

int64_t db_pg_new_production(
  const char* Identifiant
)
{  
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(1)

  types[0] = __DB_PG_OID_TEXT;
  args[0] = (char *)Identifiant;
  lens[0] = 0;
  form[0] = __DB_PG_FORMAT_STRING;

  res = PQexecParams(
    con,
    __DB_PG_QUERY_NEW_PRODUCTION,
    1,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    printf("Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return 0;
  }
  int64_t re = strtoll(PQgetvalue(res, 0, 0), NULL, 10);
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return re;
}


int db_pg_new_chapitre(
  int64_t IDProduction, 
  const char* IntituleChapitre,
  const char* EditionChapitre,
  const char* LieuPublication,
  const char* Volume, 
  int64_t DatePublication,
  const char* IntervalPages
)
{  
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(7)
  
  types[0] = __DB_PG_OID_BIGINT;
  int64_t arg1 = htonll(IDProduction);
  args[0] = (char *)&arg1;
  lens[0] = sizeof(int64_t);
  form[0] = __DB_PG_FORMAT_BINARY;

  types[1] = __DB_PG_OID_TEXT;
  args[1] = (char *)IntituleChapitre;
  lens[1] = 0;
  form[1] = __DB_PG_FORMAT_STRING;
  
  types[2] = __DB_PG_OID_TEXT;
  args[2] = (char *)EditionChapitre;
  lens[2] = 0;
  form[2] = __DB_PG_FORMAT_BINARY;

  types[3] = __DB_PG_OID_TEXT;
  args[3] = (char *)LieuPublication;
  lens[3] = 0;
  form[3] = __DB_PG_FORMAT_STRING;

  types[4] = __DB_PG_OID_TEXT;
  args[4] = (char *)Volume;
  lens[4] = 0;
  form[4] = __DB_PG_FORMAT_STRING;

  types[5] = __DB_PG_OID_BIGINT;
  int64_t arg2 = htonll(DatePublication);
  args[5] = (char *)&arg2;
  lens[5] = sizeof(int64_t);
  form[5] = __DB_PG_FORMAT_BINARY;

  types[6] = __DB_PG_OID_TEXT;
  args[6] = (char *)IntervalPages;
  lens[6] = 0;
  form[6] = __DB_PG_FORMAT_STRING;

  res = PQexecParams(
    con,
    __DB_PG_QUERY_NEW_CHAPITRE,
    7,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  if(PQresultStatus(res) != PGRES_COMMAND_OK)
  {
    printf("Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return 0;
  }
  
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return 1;
}

int db_pg_new_communication(
  int64_t IDProduction,
  const char* TitreCommunication,
  const char* TitreManifestation,
  int64_t DateDebut,
  int64_t DateFin,
  const char* LieuCommunication,
  const char* TypeCommunication
)
{  
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(7)
  
  types[0] = __DB_PG_OID_BIGINT;
  int64_t arg1 = htonll(IDProduction);
  args[0] = (char *)&arg1;
  lens[0] = sizeof(int64_t);
  form[0] = __DB_PG_FORMAT_BINARY;
  
  types[1] = __DB_PG_OID_TEXT;
  args[1] = (char *)TitreCommunication;
  lens[1] = 0;
  form[1] = __DB_PG_FORMAT_STRING;

  types[2] = __DB_PG_OID_TEXT;
  args[2] = (char *)TitreManifestation;
  lens[2] = 0;
  form[2] = __DB_PG_FORMAT_STRING;

  types[3] = __DB_PG_OID_BIGINT;
  int64_t arg2 = htonll(DateDebut);
  args[3] = (char *)&arg2;
  lens[3] = sizeof(int64_t);
  form[3] = __DB_PG_FORMAT_BINARY;

  types[4] = __DB_PG_OID_BIGINT;
  int64_t arg3 = htonll(DateFin);
  args[4] = (char *)&arg3;
  lens[4] = sizeof(int64_t);
  form[4] = __DB_PG_FORMAT_BINARY;
  
  types[5] = __DB_PG_OID_TEXT;
  args[5] = (char *)LieuCommunication;
  lens[5] = 0;
  form[5] = __DB_PG_FORMAT_STRING;

  types[6] = __DB_PG_OID_TEXT;
  args[6] = (char *)TypeCommunication;
  lens[6] = 0;
  form[6] = __DB_PG_FORMAT_STRING;

  res = PQexecParams(
    con,
    __DB_PG_QUERY_NEW_COMMUNICATION,
    7,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  if(PQresultStatus(res) != PGRES_COMMAND_OK)
  {
    printf("Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return 0;
  }
  
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return 1;
}
int db_pg_new_ouvrage(
  int64_t IDProduction,
  const char* IntituleOuvrage,
  const char* EditionOuvrage,
  const char* LieuPublication,
  const char* Volume,
  int64_t DatePublication,
  int NbrPages
)
{  
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(7)
  
  types[0] = __DB_PG_OID_BIGINT;
  int64_t arg1 = htonll(IDProduction);
  args[0] = (char *)&arg1;
  lens[0] = sizeof(int64_t);
  form[0] = __DB_PG_FORMAT_BINARY;

  types[1] = __DB_PG_OID_TEXT;
  args[1] = (char *)IntituleOuvrage;
  lens[1] = 0;
  form[1] = __DB_PG_FORMAT_STRING;

  types[2] = __DB_PG_OID_TEXT;
  args[2] = (char *)EditionOuvrage;
  lens[2] = 0;
  form[2] = __DB_PG_FORMAT_STRING;

  types[3] = __DB_PG_OID_TEXT;
  args[3] = (char *)LieuPublication;
  lens[3] = 0;
  form[3] = __DB_PG_FORMAT_STRING;

  types[4] = __DB_PG_OID_TEXT;
  args[4] = (char *)Volume;
  lens[4] = 0;
  form[4] = __DB_PG_FORMAT_STRING;
  
  types[5] = __DB_PG_OID_BIGINT;
  int64_t arg2 = htonll(DatePublication);
  args[5] = (char *)&arg2;
  lens[5] = sizeof(int64_t);
  form[5] = __DB_PG_FORMAT_BINARY;

  types[6] = __DB_PG_OID_INT;
  int arg3 = htonl(NbrPages);
  args[6] = (char *)&arg3;
  lens[6] = sizeof(int);
  form[6] = __DB_PG_FORMAT_BINARY;

  res = PQexecParams(
    con,
    __DB_PG_QUERY_NEW_OUVRAGE,
    7,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  if(PQresultStatus(res) != PGRES_COMMAND_OK)
  {
    printf("Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return 0;
  }
  
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return 1;
}
int db_pg_new_publication(
  int64_t IDProduction,
  const char* TitrePublication,
  const char* TitreJournal,
  const char* VolumePublication,
  const char* NumeroPage,
  const char* IntervalPagesPub,
  int64_t Date,
  const char* Type  
)
{  
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(8)
  
  types[0] = __DB_PG_OID_BIGINT;
  int64_t arg1 = htonll(IDProduction);
  args[0] = (char *)&arg1;
  lens[0] = sizeof(int64_t);
  form[0] = __DB_PG_FORMAT_BINARY;

  types[1] = __DB_PG_OID_TEXT;
  args[1] = (char *)TitrePublication;
  lens[1] = 0;
  form[1] = __DB_PG_FORMAT_STRING;
  
  types[2] = __DB_PG_OID_TEXT;
  args[2] = (char *)TitreJournal;
  lens[2] = 0;
  form[2] = __DB_PG_FORMAT_STRING;

  types[3] = __DB_PG_OID_TEXT;
  args[3] = (char *)VolumePublication;
  lens[3] = 0;
  form[3] = __DB_PG_FORMAT_STRING;

  types[4] = __DB_PG_OID_TEXT;
  args[4] = (char *)NumeroPage;
  lens[4] = 0;
  form[4] = __DB_PG_FORMAT_STRING;

  types[5] = __DB_PG_OID_TEXT;
  args[5] = (char *)IntervalPagesPub;
  lens[5] = 0;
  form[5] = __DB_PG_FORMAT_STRING;

  types[6] = __DB_PG_OID_BIGINT;
  int64_t arg2 = htonll(Date);
  args[6] = (char *)&arg2;
  lens[6] = sizeof(int64_t);
  form[6] = __DB_PG_FORMAT_BINARY;

  types[7] = __DB_PG_OID_TEXT;
  args[7] = (char *)Type;
  lens[7] = 0;
  form[7] = __DB_PG_FORMAT_STRING;

  res = PQexecParams(
    con,
    __DB_PG_QUERY_NEW_PUBLICATION,
    8,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  if(PQresultStatus(res) != PGRES_COMMAND_OK)
  {
    printf("Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return 0;
  }
  
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return 1;
}


#pragma endregion 
