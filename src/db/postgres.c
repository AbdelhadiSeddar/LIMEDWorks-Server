#include "postgres.h"
#include "libpq-fe.h"
#include <pthread.h>
#include <semaphore.h>
#include <stdlib.h>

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
