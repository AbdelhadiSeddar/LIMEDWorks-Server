#include "postgres.h"
#include "structs.h"
#include <postgresql/libpq-fe.h>
#include <netinet/in.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
#include <strings.h>

  int __DB_PG_INIT= 0;
  typedef struct PG_CONS_SAVE_t PG_CONS_SAVE;
  struct PG_CONS_SAVE_t {
    PGconn *        con;
    pthread_mutex_t m;
    PG_CONS_SAVE *  next;
  };
  int             pg_ntables = 9;
  char *          pg_tables[] = {"Admin", "Chapitre", "Communication", "Equipe", "Personne", "Ouvrage", "Production" , "Publication", "Publie"};
  char *          pg_conninfo;
  PG_CONS_SAVE *  pg_cons;
  sem_t           pg_cons_sem;
  pthread_mutex_t pg_cons_mutex;

  int db_pg_initialize()
  {
    if(__DB_PG_INIT)
      return __DB_PG_INIT;
    PG_CONS_SAVE *conn;
    pg_conninfo = calloc(1000, sizeof(char));
    pthread_mutex_init(&(pg_cons_mutex), NULL);
    snprintf(pg_conninfo, 1000,
            "postgresql://%s:%s@%s:%d/%s?connect_timeout=10&application_name=LIMEDAPI",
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
      tbl[0] = calloc((lens[0]=strlen(pg_tables[i])) +1, sizeof(char));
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
      __DB_PG_FREE_RESULT
    }
    fprintf(stderr, "Status Base de Donne: %s", status == 2 ? "Normal\n" : ntables_missing < 9 ? "Erreur\n" : "Pas encore definis..");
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
      fprintf(stderr, " base de Donnees definis\n");
      __DB_PG_FREE_RESULT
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
      if((sv->con) == conn)
      {
        pthread_mutex_unlock(&(sv->m));
        sem_post(&(pg_cons_sem));
        break;
      }
      sv= sv->next;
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
      5,
      types,
      __DB_PG_CAST_ARGS_TABLE args,
      lens,
      form,
      __DB_PG_FORMAT_STRING
    );
    if(PQresultStatus(res) != PGRES_TUPLES_OK)
    {
      fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
      __DB_PG_FREE_RESULT
      __DB_PG_CONN_END
      return 0;
    }
    
    int re = atoi(PQgetvalue(res, 0, 0));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END
    return re;

  }
  int db_pg_new_externe(
    const char* Nom, 
    const char* Prenom
  )
  {  
    __DB_PG_CONN_INIS
    __DB_PG_TABLES_INIS(2)
    
    types[0] = __DB_PG_OID_TEXT;
    args[0] = (char *)Nom;
    lens[0] = 0;
    form[0] = __DB_PG_FORMAT_STRING;

    types[1] = __DB_PG_OID_TEXT;
    args[1] = (char *)Prenom;
    lens[1] = 0;
    form[1] = __DB_PG_FORMAT_STRING;

    res = PQexecParams(
      con,
      __DB_PG_QUERY_NEW_EXTERNE,
      2,
      types,
      __DB_PG_CAST_ARGS_TABLE args,
      lens,
      form,
      __DB_PG_FORMAT_STRING
    );
    if(PQresultStatus(res) != PGRES_TUPLES_OK)
    {
      fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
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
      fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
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
    int nPersonnes,
    int *IDPersonnes,
    int64_t IDProduction
  )
  {  
    __DB_PG_CONN_INIS
    time_t tm = time(NULL);
    int count = 0;
    char *Query = calloc(nPersonnes * 80 + 70, sizeof(char));

    snprintf(Query, 70, "INSERT INTO public.\"Publie\"	(\"idPers\", \"idProd\", date) VALUES ");

    for (int i = 0; i < nPersonnes ; i++) {
      count += 2;
      char *SubQuery = calloc(80, sizeof(char));
      snprintf(SubQuery, 80, 
               "(%d, $%d, $%d)%s", 
               IDPersonnes[i], 
               count -1,
               count,
               i == (nPersonnes - 1) ? ";" : ",");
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
      fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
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
    const char* Identifiant,
    const char* TypeProd
  )
  {  
    __DB_PG_CONN_INIS
    __DB_PG_TABLES_INIS(2)

    types[0] = __DB_PG_OID_TEXT;
    args[0] = (char *)Identifiant;
    lens[0] = 0;
    form[0] = __DB_PG_FORMAT_STRING;

    types[1] = __DB_PG_OID_TEXT;
    args[1] = (char *)TypeProd;
    lens[1] = 0;
    form[1] = __DB_PG_FORMAT_STRING;

    res = PQexecParams(
      con,
      __DB_PG_QUERY_NEW_PRODUCTION,
      2,
      types,
      __DB_PG_CAST_ARGS_TABLE args,
      lens,
      form,
      __DB_PG_FORMAT_STRING
    );
    if(PQresultStatus(res) != PGRES_TUPLES_OK)
    {
      fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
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
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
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
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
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
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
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
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return 0;
  }
  
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return 1;
}
#pragma endregion 
#pragma region [Deleting Values]

int db_pg_del_production(
  int64_t IDProduction
)
{  
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(1)
  
  types[0] = __DB_PG_OID_BIGINT;
  int64_t arg1 = htonll(IDProduction);
  args[0] = (char *)&arg1;
  lens[0] = sizeof(int64_t);
  form[0] = __DB_PG_FORMAT_BINARY;
  
  res = PQexecParams(
    con,
    __DB_PG_QUERY_DELETE_PRODUCTION,
    1,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );

  if(PQresultStatus(res) != PGRES_COMMAND_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return 0;
  }
  
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return 1;
}
#pragma endregion
#pragma region [Checking Values]

int db_pg_chck_admin(
  const char* email,
  const char* mdps
)
{  
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(2)
  char cond[32 * 2]; bzero(cond, 32*2);
  char arg[32];
  int mult = 0;
  int len, totlen = 0;

  if(email != NULL)
  {
    totlen += strlen("\"emailA\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"emailA\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)email;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(mdps != NULL)
  {
    totlen += strlen("\"mdpsA\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"mdpsA\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)mdps;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  
  len = strlen(__DB_PG_QUERY_CHECK_TYPE_VAR) + totlen + 20*mult + 20;
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_CHECK_TYPE_VAR, "Admin", cond); 
  
  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);
  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }
  int re = atoi(PQgetvalue(res, 0, 0));
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return re;
}

int db_pg_chck_membre(
  int IDPersonne,
  const char* Nom, 
  const char* Prenom, 
  const char* Grade, 
  const char* Email, 
  const char* Mdps
)
{  
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(6)

  char cond[32 * 8]; bzero(cond, 32*8);
  char arg[32];
  int mult = 0;
  int len, totlen = 0;
  int arg1;
  if(IDPersonne >= 1)
  {
    totlen += strlen("\"idPers\"=$NN");
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "\"idPers\"=%d", IDPersonne);
    strncat(cond, arg, 32);
  }
  
  if(Nom != NULL)
  {
    totlen = strlen("\"nomPers\"=$NN") + (IDPersonne >= 1 ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"nomPers\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Nom;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(Prenom != NULL)
  {
    totlen+= strlen("\"prenomPers\"=$NN") + (mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"prenomPers\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Prenom;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;

  }
  if(Grade != NULL)
  {
    totlen += strlen("\"grade\"=$NN") + (mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"grade\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Grade;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(Email != NULL)
  {
    totlen += strlen("\"emailM\"=$NN") + (mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"emailM\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Email;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(Mdps != NULL)
  {
    totlen += strlen("\"mdpsM\"=$NN") + (mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"mdpsM\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Mdps;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(strlen(cond) == 0)
  {
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END
    return 0;
  }

  totlen += strlen(" AND \"typePers\"= 'membre' ") ;
  bzero(arg, 32 * sizeof(char));
  snprintf(arg, 32, " AND \"typePers\"= 'membre' ");
  strncat(cond, arg, 32);
  
  len = strlen(__DB_PG_QUERY_CHECK_TYPE_VAR) + totlen + 20*mult + 20;
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_CHECK_TYPE_VAR, "Personne", cond);

  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);
  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }
  int re = atoi(PQgetvalue(res, 0, 0));
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return re;
}
int db_pg_chck_externe(
  int IDPersonne,
  const char* Nom, 
  const char* Prenom
)
{  
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(6)

  char cond[32 * 8]; bzero(cond, 32*8);
  char arg[32];
  int mult = 0;
  int len, totlen = 0;
  int arg1;
  if(IDPersonne >= 1)
  {
    totlen += strlen("\"idPers\"=$NN");
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "\"idPers\"=%d", IDPersonne);
    strncat(cond, arg, 32);
  }
  
  if(Nom != NULL)
  {
    totlen = strlen("\"nomPers\"=$NN") + (IDPersonne >= 1 ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"nomPers\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Nom;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(Prenom != NULL)
  {
    totlen+= strlen("\"prenomPers\"=$NN") + (mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"prenomPers\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Prenom;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;

  }
  if(strlen(cond) == 0)
  {
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END
    return 0;
  }

  totlen += strlen(" AND \"typePers\"= 'externe' ") ;
  bzero(arg, 32 * sizeof(char));
  snprintf(arg, 32, " AND \"typePers\"= 'externe' ");
  strncat(cond, arg, 32);
  
  len = strlen(__DB_PG_QUERY_CHECK_TYPE_VAR) + totlen + 20*mult + 20;
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_CHECK_TYPE_VAR, "Personne", cond);

  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);
  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }
  int re = atoi(PQgetvalue(res, 0, 0));
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return re;
}
int db_pg_chck_equipe(
  int NumEqp,
  const char* IntituleEquipe,
  int chefEqp,
  const char* Acronym,
  const char* Domaine
)
{  
  if(chefEqp >= 1)
  {
    int r = db_pg_chck_membre(chefEqp, NULL, NULL, NULL, NULL, NULL);
    if(r != 1)
      return r;
  }
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(5)
  char cond[32 * 5]; bzero(cond, 32*5);
  char arg[32];
  int mult = 0;
  int len, totlen = 0;
  int prev = 0;
  if(NumEqp >= -1)
  {
    totlen += strlen("\"numEqp\"=$NN");
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "\"numEqp\"=%d", NumEqp);
    strncat(cond, arg, 32);
    prev = totlen;
  }
  if(IntituleEquipe != NULL)
  {
    totlen += strlen("\"intituleEqp\"=$NN") + (prev || mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"intituleEqp\"=$%d", prev || mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)IntituleEquipe;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(chefEqp > 1)
  {
    totlen += strlen("\"chefEqp\"=$NN") + (prev || mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"chefEqp\"=%d", prev || mult ? " AND " : "", chefEqp);
    strncat(cond, arg, 32);

    prev = totlen;
  }
  if(Acronym != NULL)
  {
    totlen += strlen("\"acronyme\"=$NN") + (prev || mult  ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"acronyme\"=$%d", prev || mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Acronym;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(Domaine != NULL)
  {
    totlen += strlen("\"domaine\"=$NN") + (prev || mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"domaine\"=$%d", prev || mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Domaine;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(strlen(cond) == 0)
  {
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END
    return 0;
  }
  
  len = strlen(__DB_PG_QUERY_CHECK_TYPE_VAR) + totlen + 20*mult + 20;
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_CHECK_TYPE_VAR, "Equipe", cond);
  
  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);

  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }
  int re = atoi(PQgetvalue(res, 0, 0));
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return re;
}

int db_pg_chck_production(
  int64_t IDProduction,
  const char* Identifiant
)
{  
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(2)
  char cond[32 * 2]; bzero(cond, 32*2);
  char arg[32];
  int mult = 0;
  int len, totlen = 0;
  
  int64_t arg1;
  if(IDProduction >= 1)
  {
    totlen += strlen("\"idProd\"=$NN");
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "\"idProd\"=$%d", mult+1);
    strncat(cond, arg, 32);
    
	  types[mult] = __DB_PG_OID_BIGINT;
	  arg1 = htonll(IDProduction);
	  args[mult] = (char *)&arg1;
	  lens[mult] = sizeof(int64_t);
	  form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
  }
  if(Identifiant != NULL)
  {
    totlen += strlen("\"identifiant\"=$NN") + (mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"identifiant\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Identifiant;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(strlen(cond) == 0)
  {
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END
    return 0;
  }
  
  len = strlen(__DB_PG_QUERY_CHECK_TYPE_VAR) + totlen + 20*mult + 20;
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_CHECK_TYPE_VAR, "Production", cond); 
  
  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);

  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }
  int re = atoi(PQgetvalue(res, 0, 0));
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return re;
}

int db_pg_chck_chapitre(
  int64_t IDProduction, 
  const char* IntituleChapitre,
  const char* EditionChapitre,
  const char* LieuPublication,
  const char* Volume, 
  int64_t DatePublication,
  const char* IntervalPages
)
{  
  if(IDProduction > -1)
  {
    int r = db_pg_chck_production(IDProduction, NULL);
    if(r != 1)
      return r;
  }
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(7)
  char cond[32 * 7]; bzero(cond, 32*7);
  char arg[32];
  int mult = 0;
  int len, totlen = 0;

  int64_t arg1, arg2;
  if(IDProduction > 1)
  {
    totlen += strlen("\"idProd\"=$NN");
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"idProd\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);
    
	  types[mult] = __DB_PG_OID_BIGINT;
	  arg1 = htonll(IDProduction);
	  args[mult] = (char *)&arg1;
	  lens[mult] = sizeof(int64_t);
	  form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
  }
  if(IntituleChapitre != NULL)
  {
    totlen += strlen("\"intituleChap\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"intituleChap\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)IntituleChapitre;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(EditionChapitre != NULL)
  {
    totlen += strlen("\"editionChap\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"editionChap\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)EditionChapitre;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(LieuPublication != NULL)
  {
    totlen += strlen("\"lieuPublicationChap\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"lieuPublicationChap\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)LieuPublication;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(Volume != NULL)
  {
    totlen += strlen("\"volumeChap\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"volumeChap\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Volume;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(DatePublication > 1)
  {
    totlen += strlen("\"datePublicationChap\"=$NN");
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"datePublicationChap\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);
    
    types[mult] = __DB_PG_OID_BIGINT;
    arg2 = htonll(DatePublication);
    args[mult] = (char *)&arg2;
    lens[mult] = sizeof(int64_t);
    form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
  }
  if(IntervalPages != NULL)
  {
    totlen += strlen("\"intervalPagesChap\"=$NN");
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"intervalPagesChap\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);
    
	  types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)IntervalPages;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(strlen(cond) == 0)
  {
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END
    return 0;
  }
  
  len = strlen(__DB_PG_QUERY_CHECK_TYPE_VAR) + totlen + 20*mult + 20;
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_CHECK_TYPE_VAR, "Chapitre", cond); 
  
  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);

  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }
  int re = atoi(PQgetvalue(res, 0, 0));
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return re;
}

int db_pg_chck_communication(
  int64_t IDProduction,
  const char* TitreCommunication,
  const char* TitreManifestation,
  int64_t DateDebut,
  int64_t DateFin,
  const char* LieuCommunication,
  const char* TypeCommunication
)
{  
  if(IDProduction > -1)
  {
    int r = db_pg_chck_production(IDProduction, NULL);
    if(r != 1)
      return r;
  }
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(7)
  char cond[32 * 7]; bzero(cond, 32*7);
  char arg[32];
  int mult = 0;
  int len, totlen = 0;

  int64_t arg1, arg2, arg3, arg4;
  if(IDProduction > 1)
  {
    totlen += strlen("\"idProd\"=$NN");
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"idProd\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);
    
	  types[mult] = __DB_PG_OID_BIGINT;
	  arg1 = htonll(IDProduction);
	  args[mult] = (char *)&arg1;
	  lens[mult] = sizeof(int64_t);
	  form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
  }
  if(TitreCommunication != NULL)
  {
    totlen += strlen("\"titreCom\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"titreCom\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)TitreCommunication;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(TitreManifestation != NULL)
  {
    totlen += strlen("\"titreManifestation\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"titreManifestation\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)TitreManifestation;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(DateDebut > 1)
  {
    totlen += strlen("\"dateComDeb\"=$NN");
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"dateComDeb\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);
    
    types[mult] = __DB_PG_OID_BIGINT;
    arg2 = htonll(DateDebut);
    args[mult] = (char *)&arg2;
    lens[mult] = sizeof(int64_t);
    form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
  }
  if(DateFin > 1)
  {
    totlen += strlen("\"dateComFin\"=$NN");
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"dateComFin\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);
    
    types[mult] = __DB_PG_OID_BIGINT;
    arg3 = htonll(DateFin);
    args[mult] = (char *)&arg3;
    lens[mult] = sizeof(int64_t);
    form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
  }
  if(LieuCommunication != NULL)
  {
    totlen += strlen("\"lieu\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"lieu\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)LieuCommunication;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(TypeCommunication != NULL)
  {
    totlen += strlen("\"typeCom\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"typeCom\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)TypeCommunication;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(strlen(cond) == 0)
  {
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END
    return 0;
  }
  
  len = strlen(__DB_PG_QUERY_CHECK_TYPE_VAR) + totlen + 20*mult + 20;
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_CHECK_TYPE_VAR, "Communication", cond);
  
  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);

  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }
  int re = atoi(PQgetvalue(res, 0, 0));
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return re;
}
int db_pg_chck_ouvrage(
  int64_t IDProduction,
  const char* IntituleOuvrage,
  const char* EditionOuvrage,
  const char* LieuPublication,
  const char* Volume,
  int64_t DatePublication,
  int NbrPages
)
{  
  if(IDProduction > -1)
  {
    int r = db_pg_chck_production(IDProduction, NULL);
    if(r != 1)
      return r;
  }
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(7)
  char cond[32 * 7]; bzero(cond, 32*7);
  char arg[32];
  int mult = 0;
  int len, totlen = 0;

  int64_t arg1, arg2, arg3;
	if(IDProduction > 1)
  {
    totlen += strlen("\"idProd\"=$NN");
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"idProd\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);
    
	  types[mult] = __DB_PG_OID_BIGINT;
	  arg1 = htonll(IDProduction);
	  args[mult] = (char *)&arg1;
	  lens[mult] = sizeof(int64_t);
	  form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
  }
  if(IntituleOuvrage != NULL)
  {
    totlen += strlen("\"intituleOuv\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"intituleOuv\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)IntituleOuvrage;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(EditionOuvrage != NULL)
  {
    totlen += strlen("\"editionOuv\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"editionOuv\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)EditionOuvrage;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(LieuPublication != NULL)
  {
    totlen += strlen("\"lieuPublicationOuv\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"lieuPublicationOuv\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)LieuPublication;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(Volume != NULL)
  {
    totlen += strlen("\"volumeOuv\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"volumeOuv\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Volume;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(DatePublication > 1)
  {
    totlen += strlen("\"datePublicationOuv\"=$NN");
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"datePublicationOuv\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);
    
    types[mult] = __DB_PG_OID_BIGINT;
    arg2 = htonll(DatePublication);
    args[mult] = (char *)&arg2;
    lens[mult] = sizeof(int64_t);
    form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
  }
  if(NbrPages > 1)
  {
    totlen += strlen("\"nbrPages\"=$NN");
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"nbrPages\"=$%d", mult ? " AND " : "", NbrPages);
    strncat(cond, arg, 32);
  }
  if(strlen(cond) == 0)
  {
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END
    return 0;
  }
  
  len = strlen(__DB_PG_QUERY_CHECK_TYPE_VAR) + totlen + 20*mult + 20;
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_CHECK_TYPE_VAR, "Ouvrage", cond); 
  
  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);

  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }
  int re = atoi(PQgetvalue(res, 0, 0));
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return re;
}
int db_pg_chck_publication(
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
  if(IDProduction > -1)
  {
    int r = db_pg_chck_production(IDProduction, NULL);
    if(r != 1)
      return r;
  }
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(8)
  char cond[32 * 8]; bzero(cond, 32*8);
  char arg[32];
  int mult = 0;
  int len, totlen = 0;

  int64_t arg1, arg2;
	if(IDProduction > 1)
  {
    totlen += strlen("\"idProd\"=$NN");
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"idProd\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);
    
	  types[mult] = __DB_PG_OID_BIGINT;
	  arg1 = htonll(IDProduction);
	  args[mult] = (char *)&arg1;
	  lens[mult] = sizeof(int64_t);
	  form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
  }
  if(TitrePublication != NULL)
  {
    totlen += strlen("\"titrePub\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\".\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)TitrePublication;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(TitreJournal != NULL)
  {
    totlen += strlen("\"titreJournal\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"titreJournal\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)TitreJournal;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(VolumePublication != NULL)
  {
    totlen += strlen("\"volumePub\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"volumePub\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)VolumePublication;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(NumeroPage != NULL)
  {
    totlen += strlen("\"numPage\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"numPage\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)NumeroPage;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(IntervalPagesPub != NULL)
  {
    totlen += strlen("\"intervalPagesPub\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"intervalPagesPub\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)IntervalPagesPub;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(Date > 1)
  {
    totlen += strlen("\"datePub\"=$NN");
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"datePub\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);
    
    types[mult] = __DB_PG_OID_BIGINT;
    arg2 = htonll(Date);
    args[mult] = (char *)&arg2;
    lens[mult] = sizeof(int64_t);
    form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
  }
  if(Type != NULL)
  {
    totlen += strlen("\"type\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"type\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Type;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(strlen(cond) == 0)
  {
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END
    return 0;
  }
  
  len = strlen(__DB_PG_QUERY_CHECK_TYPE_VAR) + totlen + 20*mult + 20;
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_CHECK_TYPE_VAR, "Publication", cond); 
  
  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);

  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }
  int re = atoi(PQgetvalue(res, 0, 0));
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return re;
}
int db_pg_chck_publie(
  int IDPersonne,
  int64_t IDProduction,
  int64_t Date
)
{  
  if(IDProduction > -1)
  {
    int r = db_pg_chck_production(IDProduction, NULL);
    if(r != 1)
      return r;
  }
  if(IDPersonne >= 1)
  {
    int r = db_pg_chck_membre(IDPersonne, NULL, NULL, NULL, NULL, NULL);
    if(r != 1)
      return r;
  }
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(3)
  char cond[32 * 3]; bzero(cond, 32*3);
  char arg[32];
  int mult = 0;
  int len, totlen = 0;

  int64_t arg1, arg3;
	if(IDProduction > 1)
  {
    totlen += strlen("\"idProd\"=$NN");
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "\"idProd\"=$%d", mult+1);
    strncat(cond, arg, 32);
    
	  types[mult] = __DB_PG_OID_BIGINT;
	  arg1 = htonll(IDProduction);
	  args[mult] = (char *)&arg1;
	  lens[mult] = sizeof(int64_t);
	  form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
  }

  if(IDPersonne > 1)
  {
    totlen += strlen("\"idPers\"=$NN") + (totlen  ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"idPers\"=$%d", totlen ? " AND " : "", IDPersonne);
    strncat(cond, arg, 32);
  }
  if(Date > 1)
  {
    totlen += strlen("\"date\"=$NN") + (totlen  ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"date\"=$%d", totlen  ? " AND " : "", mult+1);
    strncat(cond, arg, 32);
    
    types[mult] = __DB_PG_OID_BIGINT;
    arg3 = htonll(Date);
    args[mult] = (char *)&arg3;
    lens[mult] = sizeof(int64_t);
    form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
  }

  if(!mult && strlen(cond) == 0)
  {
    totlen += 5;
    strcat(cond, "TRUE");
  }

  len = strlen(__DB_PG_QUERY_CHECK_TYPE_VAR) + totlen + 20*mult + 20;
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_CHECK_TYPE_VAR, "Publie", cond); 
  
  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);

  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }
  int re = atoi(PQgetvalue(res, 0, 0));
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return re;
}
#pragma endregion

#pragma region [Getting Values]

int db_pg_get_equipes(
  int* nReturns,
  EQUIPE*** Returns,
  int*        NumEqp,
  int         nEquipes,
  const char* IntituleEquipe,
  int chefEqp,
  const char* Acronym,
  const char* Domaine
)
{  
  if(chefEqp >= 1)
  {
    int r = db_pg_chck_membre(chefEqp, NULL, NULL, NULL, NULL, NULL);
    if(r != 1)
      return !r ? -4 : r;
  }
  if(nEquipes == 1)
  {
    int r = db_pg_chck_equipe(NumEqp[0], NULL, -1, NULL, NULL);
    if(r != 1)
      return !r ? -4 : r;
  }
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(5 + (nEquipes < 0 ? 0 : nEquipes))
  char cond[128 * 5 + (nEquipes < 0 ? 0 : nEquipes)]; bzero(cond, 128*5 + (nEquipes < 0 ? 0 : nEquipes));
  char arg[128];
  int mult = 0;
  int len, totlen = 0;

  int arg2, *nums2;
  if(nEquipes >= 1)
  {
    totlen += strlen("\"numEqp\"") + nEquipes > 1 ? strlen(" IN ()")+ sizeof(char) * 9 * nEquipes : strlen("= $NNNNNN");
    if(nEquipes == 1)
    {
      bzero(arg, 128 * sizeof(char));
      snprintf(arg, 128, "\"numEqp\"=%d", NumEqp[0]);
      strncat(cond, arg, 128);
    }
    else {
      bzero(arg, 128 * sizeof(char));
      snprintf(arg, 128, "\"numEqp\" IN (");
      strncat(cond, arg, 128);
      nums2 = calloc(nEquipes, sizeof(int));
      for(int i  = 0 ; i < nEquipes ; i++)
      {
        bzero(arg, 128 * sizeof(char));
        snprintf(arg, 128, "%s%d", i == 0 ? "": ", ", NumEqp[i]);
        strncat(cond, arg, 128); 
      }
      strcat(cond, ")");
    }
  }
    int prev = totlen; 
  if(IntituleEquipe != NULL)
  {
    totlen += strlen("\"intituleEqp\"=$NN") + (prev  ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"intituleEqp\"=$%d", prev ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)IntituleEquipe;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(chefEqp > 1)
  {
    totlen += strlen("\"chefEqp\"=$NN") + (prev || mult  ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"chefEqp\"=$%d", prev || mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);
    
    types[mult] = __DB_PG_OID_INT;
    arg2 = htonl(chefEqp);
    args[mult] = (char *)&arg2;
    lens[mult] = sizeof(int);
    form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
  }
  if(Acronym != NULL)
  {
    totlen += strlen("\"acronyme\"=$NN") + (prev || mult  ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"acronyme\"=$%d", prev || mult  ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Acronym;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(Domaine != NULL)
  {
    totlen += strlen("\"domaine\"=$NN") + (prev || mult  ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"domaine\"=$%d", prev || mult  ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Domaine;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }

  if(!(prev || mult))
  {
    totlen += 5;
    strcat(cond, "TRUE ");
  }
  
  len = strlen(__DB_PG_QUERY_GET_TYPE_VAR) + totlen + 20*mult + 20;
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_GET_TYPE_VAR, "Equipe", cond, "numEqp");
  
  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);

  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }
  int re = 1;

  *nReturns = PQntuples(res);
  if(*nReturns >= 1)
  {
    *Returns = calloc(*nReturns, sizeof(EQUIPE *));
    int numeqp_t = PQfnumber(res, "\"numEqp\"");
    int chefeqp_t = PQfnumber(res, "\"chefEqp\"");
    int intitule_t = PQfnumber(res, "\"intituleEqp\"");
    int acronym_t = PQfnumber(res, "acronyme");
    int domaine_t = PQfnumber(res, "domaine");
    for (int i = 0; i < *nReturns; i++) {
      (*Returns)[i] = calloc(1, sizeof(EQUIPE));
      (*Returns)[i]->ID = atoi(PQgetvalue(res, i, numeqp_t));
      (*Returns)[i]->IDCHEF = atoi(PQgetvalue(res, i, chefeqp_t));
      (*Returns)[i]->INTITULE = calloc(PQgetlength(res, i, intitule_t)+1, sizeof(char));
	    strcpy((*Returns)[i]->INTITULE ,PQgetvalue(res, i, intitule_t));
      (*Returns)[i]->ACRONYM = calloc(PQgetlength(res, i, acronym_t)+1, sizeof(char));
	    strcpy((*Returns)[i]->ACRONYM ,PQgetvalue(res, i, acronym_t));
      (*Returns)[i]->DOMAINE = calloc(PQgetlength(res, i, domaine_t)+1, sizeof(char));
	    strcpy((*Returns)[i]->DOMAINE ,PQgetvalue(res, i, domaine_t));
    }
  }
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return re;
}
int db_pg_get_personne(
    int *nReturns,
    PERSONNE ***Returns,
    int *IDPersonnes,
    int nPersonnes,
    int Valide,
    int Supprime,
    int NumEqp,
    const char *Nom,
    const char *Prenom,
    const char *Grade,
    const char *Email,
    const char *Mdps,
    const char *typepers
)
{
  if(nPersonnes == 1)
  {
    int r = db_pg_chck_membre(IDPersonnes[0], NULL, NULL, NULL, NULL, NULL);
    if(r != 1)
      return !r ? -4 : r;
  }
  if(NumEqp >= -1)
  {
    int r = db_pg_chck_equipe(NumEqp, NULL, -1, NULL, NULL);
    if(r != 1)
      return !r ? -4 : r;
  }
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(7+ (nPersonnes < 0 ? 0 : nPersonnes))

  char cond[128 * (7+ (nPersonnes < 0 ? 0 : nPersonnes))]; bzero(cond, 128*(7+ (nPersonnes < 0 ? 0 : nPersonnes)));
  char arg[128];
  int mult = 0;
  int len, totlen = 0;

  int arg1;
  int * nums2;
  int prev = 0;
  if(nPersonnes >= 1)
  {
    totlen += strlen("\"idPers\"") + nPersonnes > 1 ? strlen(" IN ()")+ sizeof(char) * 9 * nPersonnes : strlen("= $NNNNNN");
    prev = totlen;
    if(nPersonnes == 1)
    {
      bzero(arg, 32 * sizeof(char));
      snprintf(arg, 32, "\"idPers\"=%d", IDPersonnes[0]);
      strncat(cond, arg, 32);
    }
    else {
      bzero(arg, 128 * sizeof(char));
      snprintf(arg, 128, "\"idPers\" IN (");
      strncat(cond, arg, 128);
      nums2 = calloc(nPersonnes, sizeof(int));
      for(int i  = 0 ; i < nPersonnes ; i++)
      {
        bzero(arg, 32 * sizeof(char));
        snprintf(arg, 32, "%s%d", i == 0 ? "": ", ", IDPersonnes[i]);
        strncat(cond, arg, 128);
    
      }
      strcat(cond, ")");
    }
  } 
  if(Valide > -1)
  {
    totlen += strlen("\"valide\"=FALSE ") + (prev ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"valide\"=%s ", prev || mult ? " AND " : "", !!Valide ? "TRUE" : "FALSE");
    strncat(cond, arg, 32); 
    prev = totlen;
  }
  if(Supprime > -1)
  {
    totlen += strlen("\"supprime\"=FALSE ")+ (prev ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"supprime\"=%s ", prev || mult ? " AND " : "", !!Supprime ? "TRUE" : "FALSE");
    strncat(cond, arg, 32); 
    prev = totlen;
  }

  if(Nom != NULL)
  {
    totlen = strlen("\"nomPers\"=$NN") + (prev ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"nomPers\"=$%d", prev ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Nom;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(Prenom != NULL)
  {
    totlen+= strlen("\"prenomPers\"=$NN") + (prev || mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"prenomPers\"=$%d", prev || mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Prenom;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;

  }
  if(Grade != NULL)
  {
    totlen += strlen("\"grade\"=$NN") + (prev || mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"grade\"=$%d", prev || mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Grade;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(Email != NULL)
  {
    totlen += strlen("\"emailM\"=$NN") + (prev || mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"emailM\"=$%d", prev || mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Email;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
   if(Mdps != NULL)
  {
    totlen += strlen("\"mdpsM\"=$NN") + (prev || mult ? 5 : 0); 
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"mdpsM\"=$%d", prev || mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Mdps;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(typepers != NULL)
  {
    totlen += strlen("%s\"typePers\"='externe'") + (prev || mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"typePers\"='%s'", prev || mult ? " AND " : "", typepers);
    strncat(cond, arg, 32);
  }

  if(!mult && strlen(cond) == 0)
  {
    totlen += 5;
    strcat(cond, "TRUE");
  }
  
  len = strlen(__DB_PG_QUERY_GET_TYPE_VAR) + totlen + 20*mult + 20;
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_GET_TYPE_VAR, "Personne", cond, "idPers");

  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);
  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }
  int re = 1;

  *nReturns = PQntuples(res);
  if(*nReturns >= 1)
  {
    *Returns = calloc(*nReturns, sizeof(PERSONNE*));
    int id_t = PQfnumber(res, "\"idPers\"");
    int ideq_t = PQfnumber(res, "\"numEqp\"");
	  int nom_t = PQfnumber(res, "\"nomPers\"");
	  int prenom_t = PQfnumber(res, "\"prenomPers\"");
	  int typepers_t = PQfnumber(res, "\"typePers\"");
	  int email_t = PQfnumber(res, "\"emailM\"");
	  int grade_t = PQfnumber(res, "\"grade\"");
    for (int i = 0; i < *nReturns; i++) {
      (*Returns)[i] = calloc(1, sizeof(PERSONNE));
      (*Returns)[i]->ID = atoi(PQgetvalue(res, i, id_t));
      (*Returns)[i]->NOM = calloc(PQgetlength(res, i, nom_t)+1, sizeof(char));
	    strcpy((*Returns)[i]->NOM ,PQgetvalue(res, i, nom_t));
      (*Returns)[i]->PRENOM = calloc(PQgetlength(res, i, prenom_t)+1, sizeof(char));
	    strcpy((*Returns)[i]->PRENOM ,PQgetvalue(res, i, prenom_t));
      (*Returns)[i]->TYPEPERS= calloc(PQgetlength(res, i, typepers_t)+1, sizeof(char));
	    strcpy((*Returns)[i]->TYPEPERS ,PQgetvalue(res, i, typepers_t));
      if(!strcmp("membre", (*Returns)[i]->TYPEPERS))
      {
        (*Returns)[i]->IDEq = atoi(PQgetvalue(res, i, ideq_t));
        (*Returns)[i]->EMAIL = calloc(PQgetlength(res, i, email_t)+1, sizeof(char));
	      strcpy((*Returns)[i]->EMAIL ,PQgetvalue(res, i, email_t));
        (*Returns)[i]->GRADE= calloc(PQgetlength(res, i, grade_t)+1, sizeof(char));
	      strcpy((*Returns)[i]->GRADE ,PQgetvalue(res, i, grade_t));
      }
    }
  }
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return re;
}
int db_pg_get_membre(
  int*        nReturns,
  PERSONNE***   Return,
  int *IDPersonnes,
  int nPersonnes,
  int         Valide,
  int         Supprime,
  int         NumEqp,
  const char* Nom, 
  const char* Prenom, 
  const char* Grade, 
  const char* Email, 
  const char* Mdps
)
{
  return db_pg_get_personne(
    nReturns, 
    Return, 
    IDPersonnes,
    nPersonnes,
    Valide,
    Supprime,
    NumEqp, 
    Nom, 
    Prenom, 
    Grade, 
    Email, 
    Mdps, 
    "membre"
  );
}
int db_pg_get_externe(
  int* nReturns,
  PERSONNE*** Returns,
  int *IDPersonnes,
  int nPersonnes,
  const char* Nom, 
  const char* Prenom
)
{
  return db_pg_get_personne(
    nReturns, 
    Returns, 
    IDPersonnes,
    nPersonnes,
    -1,
    -1,
    -2, 
    Nom, 
    Prenom, 
    NULL, 
    NULL, 
    NULL, 
    "externe"
  );
}

int db_pg_get_publie(
  int *nReturns,
  PUBLIE ***Returns,
  int *IDPersonnes,
  int nPersonnes,
  int64_t *IDProductions,
  int nProductions,
  int64_t DateDebut,
  int64_t DateFin
)
{  
  if(nProductions == 1)
  {
    int r = db_pg_chck_production(IDProductions[0], NULL);
    if(r != 1)
      return !r ? -4 : r;
  }
  if(nPersonnes == 1)
  {
    int r = db_pg_chck_membre(IDPersonnes[0], NULL, NULL, NULL, NULL, NULL);
    if(r != 1)
      return !r ? -4 : r;
  }
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(3 + (nPersonnes < 0 ? 0 : nPersonnes)+ (nProductions < 0 ? 0 : nProductions ))
  char cond[128 * (3 + (nPersonnes < 0 ? 0 : nPersonnes)+ (nProductions < 0 ? 0 : nProductions ))]; 
  bzero(cond, 128*(3 + (nPersonnes < 0 ? 0 : nPersonnes)+ (nProductions < 0 ? 0 : nProductions )));
  char arg[128];
  int mult = 0;
  int len, totlen = 0;

  int64_t arg1, *nums1;
  int arg2, *nums2;
  int64_t arg3, arg4;
  if (nProductions >= 1)
  {
    totlen += strlen("\"idProd\"") + nProductions > 1 ? strlen(" IN ()")+ sizeof(char) * 9 * nProductions : strlen("= $NNNNNN");
    if(nProductions == 1)
    {
      bzero(arg, 32 * sizeof(char));
      snprintf(arg, 32, "\"idProd\"=$%d", mult+1);
      strncat(cond, arg, 32);
    
	    types[mult] = __DB_PG_OID_BIGINT;
	    arg1 = htonll(IDProductions[0]);
	    args[mult] = (char *)&arg1;
	    lens[mult] = sizeof(int64_t);
	    form[mult] = __DB_PG_FORMAT_BINARY;
      mult++;
    }
    else {
      bzero(arg, 32 * sizeof(char));
      snprintf(arg, 32, "\"idProd\" IN (");
      strncat(cond, arg, 128);
      nums1 = calloc(nProductions, sizeof(int64_t));
      for(int i  = 0 ; i < nProductions ; i++)
      {
        bzero(arg, 32 * sizeof(char));
        snprintf(arg, 32, "%s$%d", i == 0 ? "": ", ", mult+1);
        strncat(cond, arg, 128);
    
	      types[mult] = __DB_PG_OID_BIGINT;
	      nums1[i] = htonll(IDProductions[i]);
	      args[mult] = (char *)&(nums1[i]);
	      lens[mult] = sizeof(int64_t);
	      form[mult] = __DB_PG_FORMAT_BINARY;
        mult++;
      }
      strcat(cond, ")");
    }
  }
  if(nPersonnes >= 1)
  {
    totlen += strlen("\"idPers\"") + nPersonnes > 1 ? strlen(" IN ()")+ sizeof(char) * 9 * nPersonnes : strlen("= $NNNNNN");
    if(nPersonnes == 1)
    {
      bzero(arg, 32 * sizeof(char));
      snprintf(arg, 32, "\"idPers\"=%d", IDPersonnes[0]);
      strncat(cond, arg, 32);
    }
    else {
      bzero(arg, 32 * sizeof(char));
      snprintf(arg, 32, "\"idPers\" IN (");
      strncat(cond, arg, 32);
      nums2 = calloc(nPersonnes, sizeof(int));
      for(int i  = 0 ; i < nPersonnes ; i++)
      {
        bzero(arg, 32 * sizeof(char));
        snprintf(arg, 32, "%s%d", i == 0 ? "": ", ", IDPersonnes[i]);
        strncat(cond, arg, 32);
    
      }
      strcat(cond, ")");
    }
  }
  if(DateDebut != -1)
  {
    totlen += strlen("\"date\"=$NN") + DateFin != -1 ? strlen("(> AND date <= $NN)") : 0;
    bzero(arg, 64 * sizeof(char));
    if(DateFin != -1)
      snprintf(
        arg,
        64, 
        "%s(\"date\">=$%d AND \"date\" <=$%d)", 
        mult ? " AND " : "",
        mult +1,
        mult +2
      );
    else
      snprintf(
        arg,
        64, 
        "%s\"date\"=$%d", 
        mult ? " AND " : "",
        mult +1);

    strncat(cond, arg, 64);
    
    types[mult] = __DB_PG_OID_BIGINT;
    arg3 = htonll(DateDebut);
    args[mult] = (char *)&arg3;
    lens[mult] = sizeof(int64_t);
    form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
    if(DateFin != -1)
    {
      types[mult] = __DB_PG_OID_BIGINT;
      arg4 = htonll(DateFin);
      args[mult] = (char *)&arg4;
      lens[mult] = sizeof(int64_t);
      form[mult] = __DB_PG_FORMAT_BINARY;
      mult++;
    }
  }

  if(!mult && strlen(cond) == 0)
  {
    totlen += 5;
    strcat(cond, "TRUE");
  }

  len = strlen(__DB_PG_QUERY_GET_TYPE_VAR) + totlen + 20*mult + 20;
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_GET_TYPE_VAR, "Publie", cond, "idProd"); 
  
  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);

  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }
  int re = 1;

  *nReturns = PQntuples(res);
  if(*nReturns >= 1)
  {
    (*Returns) = calloc(*nReturns, sizeof(PUBLIE *));
	  int idm_t = PQfnumber(res, "\"idPers\"");
    int idProd_t= PQfnumber(res, "\"idProd\"");
    int date_t = PQfnumber(res, "date");
    for (int i = 0; i < *nReturns; i++) {
      (*Returns)[i] = calloc(1, sizeof(PUBLIE));
      (*Returns)[i]->IDPersonne = atoi(PQgetvalue(res, i, idm_t));
      (*Returns)[i]->IDProduction = strtoll(PQgetvalue(res, i, idProd_t), NULL, 10);
      (*Returns)[i]->Date = strtoll(PQgetvalue(res, i, date_t), NULL, 10);	    
    }
  }
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return re;
}  

int db_pg_get_publishers(
  int *nReturns,
  int **Returns,
  int64_t *IDProductions,
  int nProductions,
  int64_t DateDebut,
  int64_t DateFin
)
{  
  if(nProductions == 1)
  {
    int r = db_pg_chck_production(IDProductions[0], NULL);
    if(r != 1)
      return !r ? -4 : r;
  }
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(3) 
  char cond[128 *3 ]; 
  bzero(cond, 128*3 );
  char arg[128];
  int mult = 0;
  int len, totlen = 0;

  int64_t arg1, *nums1;
  int *nums2;
  int64_t arg3, arg4;
  if (nProductions >= 1)
  {
    totlen += strlen("\"idProd\"") + nProductions > 1 ? strlen(" IN ()")+ sizeof(char) * 9 * nProductions : strlen("= $NNNNNN");
    if(nProductions == 1)
    {
      bzero(arg, 32 * sizeof(char));
      snprintf(arg, 32, "\"idProd\"=$%d", mult+1);
      strncat(cond, arg, 32);
    
	    types[mult] = __DB_PG_OID_BIGINT;
	    arg1 = htonll(IDProductions[0]);
	    args[mult] = (char *)&arg1;
	    lens[mult] = sizeof(int64_t);
	    form[mult] = __DB_PG_FORMAT_BINARY;
      mult++;
    }
    else {
      bzero(arg, 32 * sizeof(char));
      snprintf(arg, 32, "\"idProd\" IN (");
      strncat(cond, arg, 128);
      nums1 = calloc(nProductions, sizeof(int64_t));
      for(int i  = 0 ; i < nProductions ; i++)
      {
        bzero(arg, 32 * sizeof(char));
        snprintf(arg, 32, "%s$%d", i == 0 ? "": ", ", mult+1);
        strncat(cond, arg, 128);
    
	      types[mult] = __DB_PG_OID_BIGINT;
	      nums1[i] = htonll(IDProductions[i]);
	      args[mult] = (char *)&(nums1[i]);
	      lens[mult] = sizeof(int64_t);
	      form[mult] = __DB_PG_FORMAT_BINARY;
        mult++;
      }
      strcat(cond, ")");
    }
  }
  if(DateDebut != -1)
  {
    totlen += strlen("\"date\"=$NN") + DateFin != -1 ? strlen("(> AND date <= $NN)") : 0;
    bzero(arg, 64 * sizeof(char));
    if(DateFin != -1)
      snprintf(
        arg,
        64, 
        "%s(\"date\">=$%d AND \"date\" <=$%d)", 
        mult ? " AND " : "",
        mult +1,
        mult +2
      );
    else
      snprintf(
        arg,
        64, 
        "%s\"date\"=$%d", 
        mult ? " AND " : "",
        mult +1);

    strncat(cond, arg, 64);
    
    types[mult] = __DB_PG_OID_BIGINT;
    arg3 = htonll(DateDebut);
    args[mult] = (char *)&arg3;
    lens[mult] = sizeof(int64_t);
    form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
    if(DateFin != -1)
    {
      types[mult] = __DB_PG_OID_BIGINT;
      arg4 = htonll(DateFin);
      args[mult] = (char *)&arg4;
      lens[mult] = sizeof(int64_t);
      form[mult] = __DB_PG_FORMAT_BINARY;
      mult++;
    }
  }

  if(!mult && strlen(cond) == 0)
  {
    totlen += 5;
    strcat(cond, "TRUE");
  }

  len = strlen(__DB_PG_QUERY_GET_UNIQUE_PUBLISHERS) + totlen + 20*mult + 20;
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_GET_UNIQUE_PUBLISHERS, cond); 
  
  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);

  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }
  int re = 1;

  *nReturns = PQntuples(res);
  if(*nReturns >= 1)
  {
    (*Returns) = calloc(*nReturns, sizeof(int ));
	  int idm_t = PQfnumber(res, "\"idPers\"");
    for (int i = 0; i < *nReturns; i++) {
      (*Returns)[i] = atoi(PQgetvalue(res, i, idm_t));	    
    }
  }
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return re;
}  
int db_pg_get_production( 
  int *nReturns,
  PRODUCTION ***Returns,
  int Supprimer,
  int64_t *IDProductions,
  int nProductions,
  const char** Identifiants,
  int nIdentifiants,
  const char* TypeProduction
)
{  
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(2 + (nIdentifiants < 0 ? 0 : nIdentifiants) + (nProductions < 0 ? 0 : nProductions ))
  char cond[128 * 2 + sizeof(char) * 9 * (nProductions < 0 ? 0 : nProductions )+ sizeof(char) * 9 * (nIdentifiants < 0 ? 0 : nIdentifiants)];
  bzero(cond, 128*2 + sizeof(char) * 9 * (nProductions < 0 ? 0 : nProductions ) + sizeof(char) * 9 * (nIdentifiants < 0 ? 0 : nIdentifiants));
  char arg[128];
  int mult = 0, rep=0;
  int len, totlen = 0;
  int64_t arg1, *nums; 
  if(nProductions >= 1)
  {
    totlen += strlen("\"idProd\"") + nProductions > 1 ? strlen(" IN ()")+ sizeof(char) * 9 * nProductions : strlen("= $NNNNNN");
    if(nProductions == 1)
    {
      bzero(arg, 32 * sizeof(char));
      snprintf(arg, 32, "\"idProd\"=$%d", mult+1);
      strncat(cond, arg, 32);
    
	    types[mult] = __DB_PG_OID_BIGINT;
	    arg1 = htonll(IDProductions[0]);
	    args[mult] = (char *)&arg1;
	    lens[mult] = sizeof(int64_t);
	    form[mult] = __DB_PG_FORMAT_BINARY;
      mult++;
    }
    else {
      bzero(arg, 128 * sizeof(char));
      snprintf(arg, 128, "\"idProd\" IN (");
      strncat(cond, arg, 128);
      nums = calloc(nProductions, sizeof(int64_t));
      for(int i  = 0 ; i < nProductions ; i++)
      {
        bzero(arg, 32 * sizeof(char));
        snprintf(arg, 32, "%s$%d", i == 0 ? "": ", ", mult+1);
        strncat(cond, arg, 32);
    
	      types[mult] = __DB_PG_OID_BIGINT;
	      nums[i] = htonll((uint64_t)IDProductions[i]);
	      args[mult] = (char *)&(nums[i]);
	      lens[mult] = sizeof(int64_t);
	      form[mult] = __DB_PG_FORMAT_BINARY;
        mult++;
      }
      strcat(cond, ")");
    }
  }
  if(nIdentifiants >= 1)
  {
    totlen += strlen("\"identifiant\"") + nIdentifiants > 1 ? strlen(" AND IN ()")+ sizeof(char) * 9 * nIdentifiants: strlen(" AND = $NNNNNN");
    if(nIdentifiants == 1)
    {
      bzero(arg, 32 * sizeof(char));
      snprintf(arg, 32, "%s\"identifiant\"=$%d",  mult ? " AND " : "", mult+1);
      strncat(cond, arg, 32);
    
	    types[mult] = __DB_PG_OID_TEXT;
	    args[mult] = (char *)Identifiants[0];
	    lens[mult] = 0;
	    form[mult] = __DB_PG_FORMAT_STRING;
      mult++;
    }
    else {
      bzero(arg, 32 * sizeof(char));
      snprintf(arg, 32, "%s\"identifiant\" IN (",  mult ? " AND " : "");
      strncat(cond, arg, 32);
      int64_t *nums = calloc(nIdentifiants, sizeof(int64_t));
      for(int i  = 0 ; i < nIdentifiants ; i++)
      {
        bzero(arg, 32 * sizeof(char));
        snprintf(arg, 32, "%s$%d", i == 0 ? "": ", ", mult+1);
        strncat(cond, arg, 32);
    
	      types[mult] = __DB_PG_OID_TEXT;
	      args[mult] = (char *)Identifiants[i];
	      lens[mult] = 0;
	      form[mult] = __DB_PG_FORMAT_STRING;
        mult++;
      }
    }
  }
  int prev = 0;
  if(Supprimer > -1)
  {
    prev = (totlen += strlen("\"supprime\"=FALSE ")+(mult ? 5 : 0));
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"supprime\"=%s", mult ? " AND " : "",!!Supprimer ? "TRUE" : "FALSE");
    strncat(cond, arg, 32); 
  }
  if(TypeProduction != NULL)
  {
    totlen += strlen("\"typeprod\"=$NN") +(prev || mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"typeprod\"=$%d", prev || mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)TypeProduction;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }


  if(!mult && strlen(cond) == 0)
  {
    totlen += 5;
    strcat(cond, "TRUE ");
  }

  len = strlen(__DB_PG_QUERY_GET_TYPE_VAR) + totlen + 20*mult + 20;
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_GET_TYPE_VAR, "Production", cond, "idProd"); 
  
  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);

  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }
  
  int re = PQntuples(res);
  if(re >= 1)
  {
	  int idprod_t = PQfnumber(res, "\"idProd\"");
    int ident_t= PQfnumber(res, "identifiant");
    int supp_t = PQfnumber(res, "\"supprime\"");
    int typeprod_t = PQfnumber(res, "\"typeprod\"");
    if(*nReturns <= 0)
    {
      *nReturns = re;
      *Returns = calloc(*nReturns, sizeof(PRODUCTION *));
      for (int i = 0; i < *nReturns; i++) 
      {
        char *Type = PQgetvalue(res, i, typeprod_t);
        if(!strcmp(Type, "chapitre"))
          (*Returns)[i] = calloc(1, sizeof(CHAPITRE));
        else if(!strcmp(Type, "communication"))
          (*Returns)[i] = calloc(1, sizeof(COMMUNICATION));
        else if(!strcmp(Type, "publication"))
          (*Returns)[i] = calloc(1, sizeof(PUBLICATION));
        else if(!strcmp(Type, "ouvrage"))
          (*Returns)[i] = calloc(1, sizeof(OUVRAGE));
        else
          (*Returns)[i] = calloc(1, sizeof(PRODUCTION));

        (*Returns)[i]->ID = strtoll(PQgetvalue(res, i, idprod_t), NULL, 10);
        (*Returns)[i]->SUPPRIMER = !strcmp(PQgetvalue(res, i, supp_t), "FALSE");
        (*Returns)[i]->IDENTIFIANT = calloc(PQgetlength(res, i, ident_t) + 1, sizeof(char));
        strcpy((*Returns)[i]->IDENTIFIANT, PQgetvalue(res, i, ident_t));
        (*Returns)[i]->TYPEPROD = calloc(strlen(Type) +1, sizeof(char));
	      strcpy((*Returns)[i]->TYPEPROD , Type);
      }
    }
    else
    {
      for (size_t i = 0; i < re; i++) { 
        char *Type = PQgetvalue(res, i, typeprod_t);
        int64_t id = strtoll(PQgetvalue(res, i, idprod_t), NULL, 10);
        int Empty = 0;
        for (int u = 0; u < *nReturns; u++) {
          if((*Returns)[u] == NULL)
          {
            if(!strcmp(Type, "chapitre")) {
              (*Returns)[u] = calloc(1, sizeof(CHAPITRE));
            }
            else if(!strcmp(Type, "communication")) {
              (*Returns)[u] = calloc(1, sizeof(COMMUNICATION));
            }
            else if(!strcmp(Type, "publication")) {
              (*Returns)[u] = calloc(1, sizeof(PUBLICATION));
            }
            else if(!strcmp(Type, "ouvrage")) {
              (*Returns)[u] = calloc(1, sizeof(OUVRAGE));
            }
            else {
              (*Returns)[u] = calloc(1, sizeof(PRODUCTION));
            }
            Empty = 1;
          }
          if((*Returns)[u]->ID == id || Empty)
          {
            (*Returns)[u]->ID = Empty ? id : (*Returns)[u]->ID;
            (*Returns)[u]->SUPPRIMER = !strcmp(PQgetvalue(res, i, supp_t), "FALSE");
            (*Returns)[u]->IDENTIFIANT = calloc(PQgetlength(res, i, ident_t) + 1, sizeof(char));
            strcpy((*Returns)[u]->IDENTIFIANT, PQgetvalue(res, i, ident_t));
            (*Returns)[u]->TYPEPROD = calloc(strlen(Type) +1, sizeof(char));
	          strcpy((*Returns)[u]->TYPEPROD , Type);
            break;
          }
        }
      }
    }
  }
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return 1;
}

int db_pg_get_chapitre(
  int* nReturns,
	CHAPITRE*** Returns,
  int64_t *IDProductions,
  int nProductions,
  const char* IntituleChapitre,
  const char* EditionChapitre,
  const char* LieuPublication,
  const char* Volume, 
  int64_t DatePublicationDeb,
  int64_t DatePublicationFin,
  const char* IntervalPages
)
{  
  if(nProductions == 1)
  {
    int r = db_pg_chck_production(IDProductions[0], NULL);
    if(r != 1)
      return !r ? -4 : r;
  }
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(8 + (nProductions < 0 ? 0 : nProductions ))
  char cond[128 * 8 + sizeof(char) * 9 * (nProductions < 0 ? 0 : nProductions)]; 
  bzero(cond, 128*8 + sizeof(char) * 9 * (nProductions < 0 ? 0 : nProductions));
  char arg[128];
  int mult = 0;
  int len, totlen = 0;

  int64_t arg1, *nums, arg3, arg4;
	if(nProductions >= 1)
  {
    totlen += strlen("\"idProd\"") + nProductions > 1 ? strlen(" IN ()")+ sizeof(char) * 9 * nProductions : strlen("= $NNNNNN");
    if(nProductions == 1)
    {
      bzero(arg, 32 * sizeof(char));
      snprintf(arg, 32, "\"idProd\"=$%d", mult+1);
      strncat(cond, arg, 32);
    
	    types[mult] = __DB_PG_OID_BIGINT;
	    arg1 = htonll(IDProductions[0]);
	    args[mult] = (char *)&arg1;
	    lens[mult] = sizeof(int64_t);
	    form[mult] = __DB_PG_FORMAT_BINARY;
      mult++;
    }
    else {
      bzero(arg, 32 * sizeof(char));
      snprintf(arg, 32, "\"idProd\" IN (");
      strncat(cond, arg, 32);
      nums = calloc(nProductions, sizeof(int64_t));
      for(int i  = 0 ; i < nProductions ; i++)
      {
        bzero(arg, 32 * sizeof(char));
        snprintf(arg, 32, "%s$%d", i == 0 ? "": ", ", mult+1);
        strncat(cond, arg, 32);
    
	      types[mult] = __DB_PG_OID_BIGINT;
	      nums[i] = htonll((uint64_t)IDProductions[i]);
	      args[mult] = (char *)&(nums[i]);
	      lens[mult] = sizeof(int64_t);
	      form[mult] = __DB_PG_FORMAT_BINARY;
        mult++;
      }
      strcat(cond, ")");
    }
  }
  if(IntituleChapitre != NULL)
  {
    totlen += strlen("\"intituleChap\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"intituleChap\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)IntituleChapitre;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(EditionChapitre != NULL)
  {
    totlen += strlen("\"editionChap\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"editionChap\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)EditionChapitre;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(LieuPublication != NULL)
  {
    totlen += strlen("\"lieuPublicationChap\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"lieuPublicationChap\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)LieuPublication;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(Volume != NULL)
  {
    totlen += strlen("\"volumeChap\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"volumeChap\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Volume;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(DatePublicationDeb != -1)
  {
    totlen += strlen("\"datePublicationChap\"=$NN") + DatePublicationFin > -1 ? strlen("(> AND datePublicationChap <= $NN)") : 0;
    bzero(arg, 128 * sizeof(char));
    if(DatePublicationFin != -1)
      snprintf(
        arg,
        128, 
        "%s(\"datePublicationChap\">=$%d AND \"datePublicationChap\" <=$%d)", 
        mult ? " AND " : "",
        mult +1,
        mult +2
      );
    else
      snprintf(
        arg,
        64, 
        "%s\"datePublicationChap\"=$%d", 
        mult ? " AND " : "",
        mult +1);

    strncat(cond, arg, 128);
    
    types[mult] = __DB_PG_OID_BIGINT;
    arg3 = htonll(DatePublicationDeb);
    args[mult] = (char *)&arg3;
    lens[mult] = sizeof(int64_t);
    form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
    if(DatePublicationFin != -1)
    {
      types[mult] = __DB_PG_OID_BIGINT;
      arg4 = htonll(DatePublicationFin);
      args[mult] = (char *)&arg4;
      lens[mult] = sizeof(int64_t);
      form[mult] = __DB_PG_FORMAT_BINARY;
      mult++;
    }
  }
  if(IntervalPages != NULL)
  {
    totlen += strlen("\"intervalPagesChap\"=$NN");
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"intervalPagesChap\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);
    
	  types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)IntervalPages;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(!mult)
  {
    totlen += 5;
    strcat(cond, "TRUE ");
  }

  len = strlen(__DB_PG_QUERY_GET_TYPE_VAR) + totlen + 50*mult + 20;
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_GET_TYPE_VAR, "Chapitre", cond, "idProd"); 
  
  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);

  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }

  *nReturns = PQntuples(res);
  if(*nReturns >= 1)
  {
    *Returns = calloc(*nReturns, sizeof(CHAPITRE *));
	  int idProd_t    = PQfnumber(res, "\"idProd\"");
    int intitule_t   = PQfnumber(res, "\"intituleChap\"");
    int edition_t    = PQfnumber(res, "\"editionChap\"");
    int lieu_t      = PQfnumber(res, "\"lieuPublicationChap\"");
    int vol_t       = PQfnumber(res, "\"volumeChap\"");
    int date_t      = PQfnumber(res, "\"datePublicationChap\"");
    int interval_t  = PQfnumber(res, "\"intervalPagesChap\"");
    for (int i = 0; i < *nReturns; i++) {
      (*Returns)[i] = calloc(1, sizeof(CHAPITRE));
      (*Returns)[i]->ID = strtoll(PQgetvalue(res, i, idProd_t), NULL, 10);
      (*Returns)[i]->INTITULE = calloc(PQgetlength(res, i, intitule_t)+1, sizeof(char));
      strcpy((*Returns)[i]->INTITULE ,PQgetvalue(res, i, intitule_t));
	    (*Returns)[i]->EDITION = calloc(PQgetlength(res, i, edition_t)+1, sizeof(char));
      strcpy((*Returns)[i]->EDITION ,PQgetvalue(res, i, edition_t));
      (*Returns)[i]->LIEU = calloc(PQgetlength(res, i, lieu_t)+1, sizeof(char));
      strcpy((*Returns)[i]->LIEU ,PQgetvalue(res, i, lieu_t));
      (*Returns)[i]->VOLUME = calloc(PQgetlength(res, i, vol_t)+1, sizeof(char));
	    strcpy((*Returns)[i]->VOLUME ,PQgetvalue(res, i, vol_t));
      (*Returns)[i]->DATE = strtoll(PQgetvalue(res, i, date_t), NULL, 10);
      (*Returns)[i]->INTERVAL = calloc(PQgetlength(res, i, interval_t)+1, sizeof(char));
	    strcpy((*Returns)[i]->INTERVAL ,PQgetvalue(res, i, interval_t));
    }
  }
  
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  if(*nReturns)
  {
    int n;
    int64_t* IDProds= calloc(sizeof(int64_t), *nReturns);
    for (int i = 0; i < *nReturns; i++) 
      IDProds[i] =  (*Returns)[i]->ID;
    
    int re = db_pg_get_production(
      nReturns,
      (PRODUCTION ***)Returns,
      -1,
      IDProds,
      *nReturns,
      NULL,
      -1,
      NULL
    );
    if(re != 1)
      return re;
  }
  return 1;
}

int db_pg_get_communication(
  int* nReturns,
  COMMUNICATION*** Returns,
  int64_t *IDProductions,
  int nProductions,
  const char* TitreCommunication,
  const char* TitreManifestation,
  int64_t DateDebutA,
  int64_t DateDebutB,
  int64_t DateFinA,
  int64_t DateFinB,
  const char* LieuCommunication,
  const char* TypeCommunication
)
{  
  if(nProductions == 1)
  {
    int r = db_pg_chck_production(IDProductions[0], NULL);
    if(r != 1)
      return !r ? -4 : r;
  }
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(10+ (nProductions < 0 ? 0 : nProductions ))
  char cond[128 * 10 + sizeof(char) * 9 * (nProductions < 0 ? 0 : nProductions)];
  bzero(cond, 128*10 + sizeof(char) * 9 * (nProductions < 0 ? 0 : nProductions));
  char arg[128];
  int mult = 0;
  int len, totlen = 0;


  int64_t arg1, *nums, arg2, arg3, arg4, arg5;
  if(nProductions >= 1)
  {
    totlen += strlen("\"idProd\"") + nProductions > 1 ? strlen(" IN ()")+ sizeof(char) * 9 * nProductions : strlen("= $NNNNNN");
    if(nProductions == 1)
    {
      bzero(arg, 32 * sizeof(char));
      snprintf(arg, 32, "\"idProd\"=$%d", mult+1);
      strncat(cond, arg, 32);
    
	    types[mult] = __DB_PG_OID_BIGINT;
	    arg1 = htonll(IDProductions[0]);
	    args[mult] = (char *)&arg1;
	    lens[mult] = sizeof(int64_t);
	    form[mult] = __DB_PG_FORMAT_BINARY;
      mult++;
    }
    else {
      bzero(arg, 32 * sizeof(char));
      snprintf(arg, 32, "\"idProd\" IN (");
      strncat(cond, arg, 32);
      nums = calloc(nProductions, sizeof(int64_t));
      for(int i  = 0 ; i < nProductions ; i++)
      {
        bzero(arg, 32 * sizeof(char));
        snprintf(arg, 32, "%s$%d", i == 0 ? "": ", ", mult+1);
        strncat(cond, arg, 32);
    
	      types[mult] = __DB_PG_OID_BIGINT;
	      nums[i] = htonll((uint64_t)IDProductions[i]);
	      args[mult] = (char *)&(nums[i]);
	      lens[mult] = sizeof(int64_t);
	      form[mult] = __DB_PG_FORMAT_BINARY;
        mult++;
      }
      strcat(cond, ")");
    }
  }
  if(TitreCommunication != NULL)
  {
    totlen += strlen("\"titreCom\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"titreCom\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)TitreCommunication;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(TitreManifestation != NULL)
  {
    totlen += strlen("\"titreManifestation\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"titreManifestation\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)TitreManifestation;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(DateDebutA > 1)
  {
    totlen += strlen("\"dateComDeb\"=$NN") + DateDebutB > -1 ? strlen("(> AND dateComDeb <= $NN)") : 0;
    bzero(arg, 128 * sizeof(char));
    if(DateDebutB != -1)
      snprintf(
        arg,
        128, 
        "%s(\"dateComDeb\">=$%d AND \"dateComDeb\" <=$%d)", 
        mult ? " AND " : "",
        mult +1,
        mult +2
      );
    else
      snprintf(
        arg,
        64, 
        "%s\"dateComDeb\"=$%d", 
        mult ? " AND " : "",
        mult +1);

    strncat(cond, arg, 128);
    
    types[mult] = __DB_PG_OID_BIGINT;
    arg2 = htonll(DateDebutA);
    args[mult] = (char *)&arg2;
    lens[mult] = sizeof(int64_t);
    form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
    if(DateDebutB != -1)
    {
      types[mult] = __DB_PG_OID_BIGINT;
      arg3 = htonll(DateDebutB);
      args[mult] = (char *)&arg3;
      lens[mult] = sizeof(int64_t);
      form[mult] = __DB_PG_FORMAT_BINARY;
      mult++;
    }
  }
  if(DateFinA > 1)
  {
    totlen += strlen("\"dateComFin\"=$NN") + DateFinB > -1 ? strlen("(> AND dateComFin <= $NN)") : 0;
    bzero(arg, 128 * sizeof(char));
    if(DateFinB != -1)
      snprintf(
        arg,
        128, 
        "%s(\"dateComFin\">=$%d AND \"dateComFin\" <=$%d)", 
        mult ? " AND " : "",
        mult +1,
        mult +2
      );
    else
      snprintf(
        arg,
        64, 
        "%s\"dateComFin\"=$%d", 
        mult ? " AND " : "",
        mult +1);

    strncat(cond, arg, 128);
    
    types[mult] = __DB_PG_OID_BIGINT;
    arg4 = htonll(DateFinA);
    args[mult] = (char *)&arg4;
    lens[mult] = sizeof(int64_t);
    form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
    if(DateFinB != -1)
    {
      types[mult] = __DB_PG_OID_BIGINT;
      arg5 = htonll(DateFinB);
      args[mult] = (char *)&arg5;
      lens[mult] = sizeof(int64_t);
      form[mult] = __DB_PG_FORMAT_BINARY;
      mult++;
    }
  }
  if(LieuCommunication != NULL)
  {
    totlen += strlen("\"lieu\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"lieu\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)LieuCommunication;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(TypeCommunication != NULL)
  {
    totlen += strlen("\"typeCom\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"typeCom\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)TypeCommunication;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }

  if(!mult)
  {
    totlen += 5;
    strcat(cond, "TRUE ");
  }
  len = strlen(__DB_PG_QUERY_GET_TYPE_VAR) + totlen + 20*mult + 20;
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_GET_TYPE_VAR, "Communication", cond, "idProd"); 
  
  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);

  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }
  
  *nReturns = PQntuples(res);
  if(*nReturns >= 1)
  {
    *Returns = calloc(*nReturns, sizeof(COMMUNICATION *));
    int idprod_t = PQfnumber(res, "\"idProd\"");
    int titrecom_t = PQfnumber(res, "\"titreCom\"");
    int titreman_t= PQfnumber(res, "\"titreManifestation\"");
    int datecomdeb_t= PQfnumber(res, "\"dateComDeb\"");
    int datecomfin_t = PQfnumber(res, "\"dateComFin\"");
    int lieu_t = PQfnumber(res, "\"lieu\"");
    int typecom_t = PQfnumber(res, "\"typeCom\"");
    for (int i = 0; i < *nReturns; i++) {
      (*Returns)[i] = calloc(1, sizeof(COMMUNICATION));
      (*Returns)[i]->ID = atoi(PQgetvalue(res, i, idprod_t));
      (*Returns)[i]->TITRECOM = calloc(PQgetlength(res, i, titrecom_t)+1, sizeof(char));
      strcpy((*Returns)[i]->TITRECOM ,PQgetvalue(res, i, titrecom_t));
      (*Returns)[i]->TITREMAN = calloc(PQgetlength(res, i, titreman_t)+1, sizeof(char));
      strcpy((*Returns)[i]->TITREMAN ,PQgetvalue(res, i, titreman_t));
      (*Returns)[i]->DATEDEB = strtoll(PQgetvalue(res, i, datecomdeb_t), NULL, 10);
      (*Returns)[i]->DATEFIN = strtoll(PQgetvalue(res, i, datecomfin_t), NULL, 10);
      (*Returns)[i]->LIEU = calloc(PQgetlength(res, i, lieu_t)+1, sizeof(char));
      strcpy((*Returns)[i]->LIEU ,PQgetvalue(res, i, lieu_t));
      (*Returns)[i]->TYPE = calloc(PQgetlength(res, i, typecom_t)+1, sizeof(char));
      strcpy((*Returns)[i]->TYPE ,PQgetvalue(res, i, typecom_t)); 
    }
  }

  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  if(*nReturns)
  {
    int n;
    int64_t* IDProds= calloc(sizeof(int64_t), *nReturns);
    for (int i = 0; i < *nReturns; i++) 
      IDProds[i] =  (*Returns)[i]->ID;
    
    int re = db_pg_get_production(
      nReturns,
      (PRODUCTION ***)Returns,
      -1,
      IDProds,
      *nReturns,
      NULL,
      -1,
      NULL
    );
    if(re != 1)
      return re;
  }
  return 1;
}
int db_pg_get_ouvrage(
  int* nReturns,
  OUVRAGE*** Returns,
  int64_t *IDProductions,
  int nProductions,
  const char* IntituleOuvrage,
  const char* EditionOuvrage,
  const char* LieuPublication,
  const char* Volume,
  int64_t DatePublicationA,
  int64_t DatePublicationB,
  int NbrPages
)
{  
  if(nProductions == 1)
  {
    int r = db_pg_chck_production(IDProductions[0], NULL);
    if(r != 1)
      return !r ? -4 : r;
  }
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(8+ (nProductions < 0 ? 0 : nProductions ))
  char cond[128 * 8 + sizeof(char) * 9 * (nProductions < 0 ? 0 : nProductions)];
  bzero(cond, 128*8 + sizeof(char) * 9 * (nProductions < 0 ? 0 : nProductions));
  char arg[128];
  int mult = 0;
  int len, totlen = 0;

  int64_t arg1, *nums, arg2, arg4, arg5;
  int arg3;
  if(nProductions >= 1)
  {
    totlen += strlen("\"idProd\"") + nProductions > 1 ? strlen(" IN ()")+ sizeof(char) * 9 * nProductions : strlen("= $NNNNNN");
    if(nProductions == 1)
    {
      bzero(arg, 32 * sizeof(char));
      snprintf(arg, 32, "\"idProd\"=$%d", mult+1);
      strncat(cond, arg, 32);
    
	    types[mult] = __DB_PG_OID_BIGINT;
	    arg1 = htonll(IDProductions[0]);
	    args[mult] = (char *)&arg1;
	    lens[mult] = sizeof(int64_t);
	    form[mult] = __DB_PG_FORMAT_BINARY;
      mult++;
    }
    else {
      bzero(arg, 32 * sizeof(char));
      snprintf(arg, 32, "\"idProd\" IN (");
      strncat(cond, arg, 32);
      int64_t *nums = calloc(nProductions, sizeof(int64_t));
      for(int i  = 0 ; i < nProductions ; i++)
      {
        bzero(arg, 32 * sizeof(char));
        snprintf(arg, 32, "%s$%d", i == 0 ? "": ", ", mult+1);
        strncat(cond, arg, 32);
    
	      types[mult] = __DB_PG_OID_BIGINT;
	      nums[i] = htonll((uint64_t)IDProductions[i]);
	      args[mult] = (char *)&(nums[i]);
	      lens[mult] = sizeof(int64_t);
	      form[mult] = __DB_PG_FORMAT_BINARY;
        mult++;
      }
      strcat(cond, ")");
    }
  }
  if(IntituleOuvrage != NULL)
  {
    totlen += strlen("\"intituleOuv\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"intituleOuv\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)IntituleOuvrage;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(EditionOuvrage != NULL)
  {
    totlen += strlen("\"editionOuv\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"editionOuv\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)EditionOuvrage;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(LieuPublication != NULL)
  {
    totlen += strlen("\"lieuPublicationOuv\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"lieuPublicationOuv\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)LieuPublication;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(Volume != NULL)
  {
    totlen += strlen("\"volumeOuv\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"volumeOuv\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Volume;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(DatePublicationA > 1)
  {
    totlen += strlen("\"datePublicationOuv\"=$NN") + DatePublicationB > -1 ? strlen("(> AND datePublicationOuv <= $NN)") : 0;
    bzero(arg, 128 * sizeof(char));
    if(DatePublicationB != -1)
      snprintf(
        arg,
        128, 
        "%s(\"datePublicationOuv\">=$%d AND \"datePublicationOuv\"<=$%d)", 
        mult ? " AND " : "",
        mult +1,
        mult +2
      );
    else
      snprintf(
        arg,
        64, 
        "%s\"datePublicationOuv\"=$%d", 
        mult ? " AND " : "",
        mult +1);

    strncat(cond, arg, 128);
    
    types[mult] = __DB_PG_OID_BIGINT;
    arg3 = htonll(DatePublicationA);
    args[mult] = (char *)&arg3;
    lens[mult] = sizeof(int64_t);
    form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
    if(DatePublicationB != -1)
    {
      types[mult] = __DB_PG_OID_BIGINT;
      arg4 = htonll(DatePublicationB);
      args[mult] = (char *)&arg4;
      lens[mult] = sizeof(int64_t);
      form[mult] = __DB_PG_FORMAT_BINARY;
      mult++;
    }
  }
  if(NbrPages > 1)
  {
    totlen += strlen("\"nbrPages\"=$NN")  +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"nbrPages\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);
    
    types[mult] = __DB_PG_OID_INT;
    arg5 = htonl(NbrPages);
    args[mult] = (char *)&arg5;
    lens[mult] = sizeof(int);
    form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
  }

  if(!mult)
  {
    totlen += 5;
    strcat(cond, "TRUE ");
  }
  len = strlen(__DB_PG_QUERY_GET_TYPE_VAR) + totlen + 20*mult + 50;
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_GET_TYPE_VAR, "Ouvrage", cond, "idProd"); 
  
  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);

  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }
  *nReturns = PQntuples(res);
  if(*nReturns >= 1)
  {
    *Returns = calloc(*nReturns, sizeof(OUVRAGE *));
	  int idprod_t = PQfnumber(res, "\"idProd\"");
    int intituleouv_t = PQfnumber(res, "\"intituleOuv\"");
    int editionouv_t = PQfnumber(res, "\"editionOuv\"");
    int lieu_t = PQfnumber(res, "\"lieuPublicationOuv\"");
    int volume_t = PQfnumber(res, "\"volumeOuv\"");
    int datepub_t = PQfnumber(res, "\"datePublicationOuv\"");
    int npages_t = PQfnumber(res, "\"nbrPages\"");
    for (int i = 0; i < *nReturns; i++) {
      (*Returns)[i] = calloc(1, sizeof(OUVRAGE));
      (*Returns)[i]->ID = atoi(PQgetvalue(res, i, idprod_t));
      (*Returns)[i]->INTITULE = calloc(PQgetlength(res, i, intituleouv_t)+1, sizeof(char));
      strcpy((*Returns)[i]->INTITULE ,PQgetvalue(res, i, intituleouv_t));
      (*Returns)[i]->EDITION = calloc(PQgetlength(res, i, editionouv_t)+1, sizeof(char));
      strcpy((*Returns)[i]->EDITION ,PQgetvalue(res, i, editionouv_t));
      (*Returns)[i]->LIEU = calloc(PQgetlength(res, i, lieu_t)+1, sizeof(char));
      strcpy((*Returns)[i]->LIEU ,PQgetvalue(res, i, lieu_t));
      (*Returns)[i]->VOLUME = calloc(PQgetlength(res, i, volume_t)+1, sizeof(char));
      strcpy((*Returns)[i]->VOLUME ,PQgetvalue(res, i, volume_t));
      (*Returns)[i]->DATE = strtoll(PQgetvalue(res, i, datepub_t), NULL, 10);
      (*Returns)[i]->NPAGES = atoi(PQgetvalue(res, i, npages_t)); 
    }
  }
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  if(*nReturns)
  {
    int n;
    int64_t* IDProds= calloc(sizeof(int64_t), *nReturns);
    for (int i = 0; i < *nReturns; i++) 
      IDProds[i] =  (*Returns)[i]->ID;
    
    int re = db_pg_get_production(
      nReturns,
      (PRODUCTION ***)Returns,
      -1,
      IDProds,
      *nReturns,
      NULL,
      -1,
      NULL
    );
    if(re != 1)
      return re;
  }
  return 1;
}
int db_pg_get_publication(
  int* nReturns,
  PUBLICATION*** Returns,
  int64_t* IDProductions,
  int nProductions,
  const char* TitrePublication,
  const char* TitreJournal,
  const char* VolumePublication,
  const char* NumeroPage,
  const char* IntervalPagesPub,
  int64_t DateA,
  int64_t DateB,
  const char* Type 
)
{  
  if(nProductions == 1)
  {
    int r = db_pg_chck_production(IDProductions[0], NULL);
    if(r != 1)
      return !r ? -4 : r;
  }
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(10 + (nProductions < 0 ? 0 : nProductions ))
  char cond[128 * 10 + sizeof(char) * 9 * (nProductions < 0 ? 0 : nProductions)]; 
  bzero(cond, 128*10 + sizeof(char) * 9 * (nProductions < 0 ? 0 : nProductions));
  char arg[128];
  int mult = 0;
  int len, totlen = 0;

  int64_t arg1, arg2, *nums, arg3, arg4;
  if(nProductions >= 1)
  {
    totlen += strlen("\"idProd\"") + nProductions > 1 ? strlen(" IN ()")+ sizeof(char) * 9 * nProductions : strlen("= $NNNNNN");
    if(nProductions == 1)
    {
      bzero(arg, 32 * sizeof(char));
      snprintf(arg, 32, "\"idProd\"=$%d", mult+1);
      strncat(cond, arg, 32);
    
	    types[mult] = __DB_PG_OID_BIGINT;
	    arg1 = htonll(IDProductions[0]);
	    args[mult] = (char *)&arg1;
	    lens[mult] = sizeof(int64_t);
	    form[mult] = __DB_PG_FORMAT_BINARY;
      mult++;
    }
    else {
      bzero(arg, 32 * sizeof(char));
      snprintf(arg, 32, "\"idProd\" IN (");
      strncat(cond, arg, 32);
      nums = calloc(nProductions, sizeof(int64_t));
      for(int i  = 0 ; i < nProductions ; i++)
      {
        bzero(arg, 32 * sizeof(char));
        snprintf(arg, 32, "%s$%d", i == 0 ? "": ", ", mult+1);
        strncat(cond, arg, 32);
    
	      types[mult] = __DB_PG_OID_BIGINT;
	      nums[i] = htonll((uint64_t)IDProductions[i]);
	      args[mult] = (char *)&(nums[i]);
	      lens[mult] = sizeof(int64_t);
	      form[mult] = __DB_PG_FORMAT_BINARY;
        mult++;
      }
      strcat(cond, ")");
    }
  }
  if(TitrePublication != NULL)
  {
    totlen += strlen("\"titrePub\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"titrePub\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)TitrePublication;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(TitreJournal != NULL)
  {
    totlen += strlen("\"titreJournal\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"titreJournal\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)TitreJournal;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(VolumePublication != NULL)
  {
    totlen += strlen("\"volumePub\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"volumePub\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)VolumePublication;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(NumeroPage != NULL)
  {
    totlen += strlen("\"numPage\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"numPage\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)NumeroPage;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(IntervalPagesPub != NULL)
  {
    totlen += strlen("\"intervalPagesPub\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"intervalPagesPub\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)IntervalPagesPub;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(DateA != -1)
  {
    totlen += strlen("\"datePub\"=$NN") + DateB > -1 ? strlen("(> AND datePub <= $NN)") : 0;
    bzero(arg, 128 * sizeof(char));
    if(DateB != -1)
      snprintf(
        arg,
        128, 
        "%s(\"datePub\">=$%d AND \"datePub\" <=$%d)", 
        mult ? " AND " : "",
        mult +1,
        mult +2
      );
    else
      snprintf(
        arg,
        64, 
        "%s\"datePub\"=$%d", 
        mult ? " AND " : "",
        mult +1);

    strncat(cond, arg, 128);
    
    types[mult] = __DB_PG_OID_BIGINT;
    arg3 = htonll(DateA);
    args[mult] = (char *)&arg3;
    lens[mult] = sizeof(int64_t);
    form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
    if(DateB != -1)
    {
      types[mult] = __DB_PG_OID_BIGINT;
      arg4 = htonll(DateB);
      args[mult] = (char *)&arg4;
      lens[mult] = sizeof(int64_t);
      form[mult] = __DB_PG_FORMAT_BINARY;
      mult++;
    }
  }
  if(Type != NULL)
  {
    totlen += strlen("\"type\"=$NN") +(mult ? 5 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"type\"=$%d", mult ? " AND " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Type;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(!mult)
  {
    totlen += 5;
    strcat(cond, "TRUE ");
  }
  len = strlen(__DB_PG_QUERY_GET_TYPE_VAR) + totlen + 50*mult + 20;
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_GET_TYPE_VAR, "Publication", cond, "idProd"); 
  
  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);

  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }

  *nReturns = PQntuples(res);
  if (*nReturns >= 1)
  {
    *Returns = calloc(*nReturns, sizeof(PUBLICATION *));
    int idprod_t = PQfnumber(res, "\"idProd\"");
    int titrepub_t = PQfnumber(res, "\"titrePub\"");
    int titrejrnl_t = PQfnumber(res, "\"titreJournal\"");
    int volumepub_t = PQfnumber(res, "\"volumePub\"");
    int numpage_t = PQfnumber(res, "\"numPage\"");
    int interval_t = PQfnumber(res, "\"intervalPagesPub\"");
    int datepub_t = PQfnumber(res, "\"datePub\"");
    int type_t = PQfnumber(res, "\"type\"");
    for (int i = 0; i < *nReturns; i++) {
      (*Returns)[i] = calloc(1, sizeof(PUBLICATION));
      (*Returns)[i]->ID = atoll(PQgetvalue(res, i, idprod_t));
      (*Returns)[i]->TITREPUB = calloc(PQgetlength(res, i, titrepub_t)+1, sizeof(char));
      strcpy((*Returns)[i]->TITREPUB ,PQgetvalue(res, i, titrepub_t));
      (*Returns)[i]->TITREJRNL = calloc(PQgetlength(res, i, titrejrnl_t)+1, sizeof(char));
      strcpy((*Returns)[i]->TITREJRNL ,PQgetvalue(res, i, titrejrnl_t));
      (*Returns)[i]->VOLUME = calloc(PQgetlength(res, i, volumepub_t)+1, sizeof(char));
      strcpy((*Returns)[i]->VOLUME ,PQgetvalue(res, i, volumepub_t));
      (*Returns)[i]->NUMPAGE = calloc(PQgetlength(res, i, numpage_t)+1, sizeof(char));
      strcpy((*Returns)[i]->NUMPAGE ,PQgetvalue(res, i, numpage_t));
      (*Returns)[i]->INTERVALPAGES = calloc(PQgetlength(res, i, interval_t)+1, sizeof(char));
      strcpy((*Returns)[i]->INTERVALPAGES ,PQgetvalue(res, i, interval_t));
      (*Returns)[i]->DATE = strtoll(PQgetvalue(res, i, datepub_t), NULL, 10);
      (*Returns)[i]->TYPE = calloc(PQgetlength(res, i, type_t)+1, sizeof(char));
      strcpy((*Returns)[i]->TYPE ,PQgetvalue(res, i, type_t));
    }
  } 
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  if(*nReturns)
  {
    int n;
    int64_t* IDProds= calloc(sizeof(int64_t), *nReturns);
    for (int i = 0; i < *nReturns; i++) 
      IDProds[i] = (*Returns)[i]->ID;
    
    int re = db_pg_get_production(
      nReturns,
      (PRODUCTION ***)Returns,
      -1,
      IDProds,
      *nReturns,
      NULL,
      -1,
      "publication"
    );
    if(re != 1)
      return re;
  }
  return 1;
}
int db_pg_get_years(int *nReturns, int64_t **Returns)
{
  __DB_PG_CONN_INIS
  
  res = PQexecParams(
    con,
    __DB_PG_QUERY_GET_YEARS,
    0,
    NULL,
    NULL,
    NULL,
    NULL,
    __DB_PG_FORMAT_STRING
  );

  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }

  *nReturns = PQntuples(res);
  if (*nReturns >= 1)
  {
    *Returns = calloc(*nReturns, sizeof(int64_t));
    int y = PQfnumber(res, "year");
    for (int i = 0; i < *nReturns; i++) {
      (*Returns)[i] = atoll(PQgetvalue(res, i, y));
    }
  } 
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return 1;
}
#pragma endregion

#pragma region [Updating Values]

int db_pg_updt_equipe(
  int         NumEqp,
  int         NewNumEqp,
  const char* IntituleEquipe,
  int         chefEqp,
  const char* Acronym,
  const char* Domaine
)
{   
  if(NumEqp >= -1)
  {
    int r = db_pg_chck_equipe(NumEqp, NULL, -1, NULL, NULL);
    if(r != 1)
      return !r ? -4 : r;
  }

  if(chefEqp >= 1)
  {
    int r = db_pg_chck_membre(chefEqp, NULL, NULL, NULL, NULL, NULL);
    if(r != 1)
      return !r ? -4 : r;
  }

  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(6)
  char cond[32 * 6]; bzero(cond, 32*6);
  char arg[32];
  int mult = 0;
  int len, totlen = 0;

  int arg2; 
  if(IntituleEquipe != NULL)
  {
    totlen += strlen("\"intituleEqp\"=$NN");
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "\"intituleEqp\"=$%d", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)IntituleEquipe;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(chefEqp > 1)
  {
    totlen += strlen("\"chefEqp\"=$NN") + (mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"chefEqp\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);
    
    types[mult] = __DB_PG_OID_INT;
    arg2 = htonl(chefEqp);
    args[mult] = (char *)&arg2;
    lens[mult] = sizeof(int);
    form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
  }
  if(Acronym != NULL)
  {
    totlen += strlen("\"acronyme\"=$NN") + (mult  ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"acronyme\"=$%d", mult  ? ", " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Acronym;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(Domaine != NULL)
  {
    totlen += strlen("\"domaine\"=$NN") + (mult  ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"domaine\"=$%d", mult  ? ", " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Domaine;
    lens[mult] = -1;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(NewNumEqp > -1)
  {
    totlen += strlen("\"numEqp\"=$NN") + (mult  ? 2 : 0);
    bzero(arg, 31 * sizeof(char));
    snprintf(arg, 31, "%s\"numEqp\"=%d", mult  ? ", " : "", NewNumEqp);
    strncat(cond, arg, 31); 
  }

  if(!mult)
  {
    __DB_PG_CONN_END
    return -5; // NOTE : -5 Return means Nothing To Change.
  }
  
  len = strlen(__DB_PG_QUERY_UPDT_TYPE_VAR) + totlen + 10 + strlen("\"numEqp\"=$NN");
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_UPDT_TYPE_VAR, "Equipe", cond);

  bzero(arg, 32 * sizeof(char));
  snprintf(arg, 32, "\"numEqp\"=%d;", NumEqp);
  strncat(Query, arg, 32);

  
  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);

  if(PQresultStatus(res) != PGRES_COMMAND_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }
  int re = 1;
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return re;
}
int db_pg_updt_admin(
    int IDAdmin,
    const char *Mdps
)
{
  if(IDAdmin >= 1)
  {
    int r = db_pg_chck_membre(IDAdmin, NULL, NULL, NULL, NULL, NULL);
    if(r != 1)
      return !r ? -4 : r;
  }
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(8)

  char cond[32 * 8]; bzero(cond, 32*8);
  char arg[32];
  int mult = 0;
  int len, totlen = 0;

  int arg1;
  int * nums2;
  int prev = 0;
  
  if(Mdps != NULL)
  {
    totlen += strlen("\"mdpsA\"=$NN") + (prev || mult ? 2 : 0); 
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"mdpsA\"=$%d", prev || mult ? ", " : "", mult+1);
    strncat(cond, arg, 32); 

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Mdps;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }

  if(!mult)
  {
    __DB_PG_CONN_END
    return -2;
  }
  
  len = strlen(__DB_PG_QUERY_UPDT_TYPE_VAR) + totlen + 10 + strlen("'idA' =  $NN;");
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_UPDT_TYPE_VAR, "Admin", cond);

  bzero(arg, 32 * sizeof(char));
  snprintf(arg, 32, "\"idA\"= %d;", IDAdmin);
  strncat(Query, arg, 32);

  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);
  if(PQresultStatus(res) != PGRES_COMMAND_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }

  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return 1;
}
//NOTE: Never Call this function directly unless you know what you're doing!
int db_pg_updt_personne(
    int IDPersonne,
    const char *typepers,
    int Valide,
    int Supprime,
    int NumEqp,
    const char *Nom,
    const char *Prenom,
    const char *Grade,
    const char *Email,
    const char *Mdps
)
{
  if(IDPersonne >= 1)
  {
    int r = db_pg_chck_membre(IDPersonne, NULL, NULL, NULL, NULL, NULL);
    if(r != 1)
      return !r ? -4 : r;
  }
  if(NumEqp >= -1)
  {
    int r = db_pg_chck_equipe(NumEqp, NULL, -1, NULL, NULL);
    if(r != 1)
      return !r ? -4 : r;
  }
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(8)

  char cond[32 * 8]; bzero(cond, 32*8);
  char arg[32];
  int mult = 0;
  int len, totlen = 0;

  int arg1;
  int * nums2;
  int prev = 0;
  if(Valide > -1)
  {
    totlen += strlen("\"valide\"=FALSE ");
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "\"valide\"=%s ", !!Valide ? "TRUE" : "FALSE");
    strncat(cond, arg, 32); 
    prev = totlen;
  }
  if(Supprime > -1)
  {
    totlen += strlen("\"supprime\"=FALSE ") + (prev ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"supprime\"=%s ", prev ? ", " : "", !!Supprime ? "TRUE" : "FALSE");
    strncat(cond, arg, 32); 
    prev = totlen;
  }
  if(Nom != NULL)
  {
    totlen = strlen("\"nomPers\"=$NN") + (prev ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"nomPers\"=$%d", prev ? ", " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Nom;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(Prenom != NULL)
  {
    totlen+= strlen("\"prenomPers\"=$NN") + (prev || mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"prenomPers\"=$%d", prev || mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Prenom;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;

  }
  if(Grade != NULL)
  {
    totlen += strlen("\"grade\"=$NN") + (prev || mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"grade\"=$%d", prev || mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Grade;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(Email != NULL)
  {
    totlen += strlen("\"emailM\"=$NN") + (prev || mult ? 1 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"emailM\"=$%d",prev || mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Email;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
   if(Mdps != NULL)
  {
    totlen += strlen("\"mdpsM\"=$NN") + (prev || mult ? 2 : 0); 
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"mdpsM\"=$%d", prev || mult ? ", " : "", mult+1);
    strncat(cond, arg, 32); 

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Mdps;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(NumEqp >= -1)
  {
    totlen += strlen("\"numEqp\"=$NN") + (prev || mult  ? 2 : 0);
    bzero(arg, 31 * sizeof(char));
    snprintf(arg, 31, "%s\"numEqp\"=%d", prev || mult  ? ", " : "", NumEqp);
    strncat(cond, arg, 31);
    prev = totlen;
  }

  if(!(prev || mult))
  {
    __DB_PG_CONN_END
    return -2;
  }
  
  len = strlen(__DB_PG_QUERY_UPDT_TYPE_VAR) + totlen + 10 + strlen("'idPers' = $NN AND 'typePers'='externe';");
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_UPDT_TYPE_VAR, "Personne", cond);

  bzero(arg, 32 * sizeof(char));
  snprintf(arg, 32, "\"idPers\"= %d AND", IDPersonne);
  strncat(Query, arg, 32);

  bzero(arg, 32 * sizeof(char));
  snprintf(arg, 32, "\"typePers\"= '%s';", typepers);
  strncat(Query, arg, 32);


  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);
  if(PQresultStatus(res) != PGRES_COMMAND_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }

  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return 1;
}
int db_pg_updt_membre(
  int IDPersonne,
  int Valide,
  int Supprime,
  int NumEqp,
  const char *Nom,
  const char *Prenom,
  const char *Grade,
  const char *Email,
  const char *Mdps
)
{
  return db_pg_updt_personne(
    IDPersonne, 
    "membre", 
    Valide, 
    Supprime,
    NumEqp, 
    Nom, 
    Prenom, 
    Grade, 
    Email, 
    Mdps
  );
}
int db_pg_updt_externe(
  int IDPersonne,
  const char *Nom,
  const char *Prenom
)
{
  return db_pg_updt_personne(
    IDPersonne, 
    "externe", 
    -2, 
    -2,
    -2,
    Nom, 
    Prenom, 
    NULL, 
    NULL, 
    NULL
  );
}

int db_pg_updt_production(
  int64_t IDProduction,
  int Supprimer,
  const char* Identifiant,
  const char** TypeProdOut
)
{  
  int r = db_pg_chck_production(IDProduction, NULL);
  if(r != 1)
  {
    return -4;
  }
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(2)
  char cond[128 * 2];
  bzero(cond, 128*2);
  char arg[128];
  int mult = 0, rep=0;
  int len, totlen = 0;
  int64_t arg1, *nums; 

  if(Identifiant != NULL)
  {
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "\"identifiant\"=$%d", mult+1);
    strncat(cond, arg, 32);
  
    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Identifiant;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  int prev = 0;
  if(Supprimer > -1)
  {
    prev = (totlen += strlen("\"supprime\"=FALSE ")+(mult ? 2 : 0));
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"supprime\"=%s", mult ? ", " : "",!!Supprimer ? "TRUE" : "FALSE");
    strncat(cond, arg, 32); 
  }

  if(!mult && !prev)
  {
    __DB_PG_CONN_END
    return -2; 
  }

  len = strlen(__DB_PG_QUERY_UPDT_TYPE_VAR) + totlen + 10 + 128;
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_UPDT_TYPE_VAR, "Production", cond); 
  
  bzero(arg, 128 * sizeof(char));
  snprintf(arg, 128, "\"idProd\"=$%d RETURNING \"Production\".typeprod ; ", mult+1);
  strncat(Query, arg, 128);
    
  types[mult] = __DB_PG_OID_BIGINT;
  arg1 = htonll(IDProduction);
  args[mult] = (char *)&arg1;
  lens[mult] = sizeof(int64_t);
  form[mult] = __DB_PG_FORMAT_BINARY;
  mult++;

  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);

  if(PQresultStatus(res) != PGRES_TUPLES_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }
  if(TypeProdOut != NULL)
  {
    (*TypeProdOut) = calloc(PQgetlength(res, 0, 0)+1, sizeof(char));
    strcpy((char *)(*TypeProdOut),PQgetvalue(res, 0, 0));
  }
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return 1;
}
int db_pg_updt_chapitre(
  int64_t IDProduction,
  const char* IntituleChapitre,
  const char* EditionChapitre,
  const char* LieuPublication,
  const char* Volume, 
  int64_t DatePublication,
  const char* IntervalPages
)
{  
  int r = db_pg_chck_production(IDProduction, NULL);
    if(r != 1)
      return !r ? -4 : r;

  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(7 )
  char cond[128 * 7]; 
  bzero(cond, 128* 7);
  char arg[128];
  int mult = 0;
  int len, totlen = 0;

  int64_t arg1, *nums, arg3, arg4;	
  if(IntituleChapitre != NULL)
  {
    totlen += strlen("\"intituleChap\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"intituleChap\"=$%d", mult ? "1 " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)IntituleChapitre;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(EditionChapitre != NULL)
  {
    totlen += strlen("\"editionChap\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"editionChap\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)EditionChapitre;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(LieuPublication != NULL)
  {
    totlen += strlen("\"lieuPublicationChap\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"lieuPublicationChap\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)LieuPublication;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(Volume != NULL)
  {
    totlen += strlen("\"volumeChap\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"volumeChap\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Volume;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(DatePublication != -1)
  {
    totlen += strlen("\"datePublicationChap\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 128 * sizeof(char));
    snprintf(
      arg,
      64, 
      "%s\"datePublicationChap\"=$%d", 
      mult ? ", " : "",
      mult +1);

    strncat(cond, arg, 128);
    
    types[mult] = __DB_PG_OID_BIGINT;
    arg3 = htonll(DatePublication);
    args[mult] = (char *)&arg3;
    lens[mult] = sizeof(int64_t);
    form[mult] = __DB_PG_FORMAT_BINARY;
    mult++; 
  }
  if(IntervalPages != NULL)
  {
    totlen += strlen("\"intervalPagesChap\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"intervalPagesChap\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);
    
	  types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)IntervalPages;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(!(mult))
  {
    __DB_PG_CONN_END
    return -2;
  }

  len = strlen(__DB_PG_QUERY_UPDT_TYPE_VAR) + totlen + 10 + strlen("\"idProd\"=$NNNN  ");
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_UPDT_TYPE_VAR, "Chapitre", cond); 
  
  bzero(arg, 128 * sizeof(char));
  snprintf(arg, 128, "\"idProd\"=$%d ;", mult+1);
  strncat(Query, arg, 128);
  
  types[mult] = __DB_PG_OID_BIGINT;
  arg1 = htonll(IDProduction);
  args[mult] = (char *)&arg1;
  lens[mult] = sizeof(int64_t);
  form[mult] = __DB_PG_FORMAT_BINARY;
  mult++;

  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);

  if(PQresultStatus(res) != PGRES_COMMAND_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }

 
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return 1;
}

int db_pg_updt_communication(
  int64_t IDProduction,
  const char* TitreCommunication,
  const char* TitreManifestation,
  int64_t DateDebut,
  int64_t DateFin,
  const char* LieuCommunication,
  const char* TypeCommunication
)
{  
  {
    int r = db_pg_chck_production(IDProduction, NULL);
    if(r != 1)
      return !r ? -4 : r;
  }
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(7)
  char cond[128 * 7 ];
  bzero(cond, 128*7);
  char arg[128];
  int mult = 0;
  int len, totlen = 0;


  int64_t arg1, *nums, arg2, arg3; 
  if(TitreCommunication != NULL)
  {
    totlen += strlen("\"titreCom\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"titreCom\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)TitreCommunication;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(TitreManifestation != NULL)
  {
    totlen += strlen("\"titreManifestation\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"titreManifestation\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)TitreManifestation;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(DateDebut != -1)
  {
    totlen += strlen("\"dateComDeb\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"dateComDeb\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);
    
    types[mult] = __DB_PG_OID_BIGINT;
    arg2 = htonll(DateDebut);
    args[mult] = (char *)&arg2;
    lens[mult] = sizeof(int64_t);
    form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
  }
  if(DateFin != 1)
  {
    totlen += strlen("\"dateComFin\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"dateComFin\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);
    
    types[mult] = __DB_PG_OID_BIGINT;
    arg3 = htonll(DateFin);
    args[mult] = (char *)&arg3;
    lens[mult] = sizeof(int64_t);
    form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
  }
  if(LieuCommunication != NULL)
  {
    totlen += strlen("\"lieu\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"lieu\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)LieuCommunication;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(TypeCommunication != NULL)
  {
    totlen += strlen("\"typeCom\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"typeCom\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)TypeCommunication;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(!( mult))
  {
    __DB_PG_CONN_END
    return -2;
  }
  len = strlen(__DB_PG_QUERY_UPDT_TYPE_VAR) + totlen + 15 + strlen("\"idProd\"=$NNNN  ");
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_UPDT_TYPE_VAR, "Communication", cond); 
  
  bzero(arg, 128 * sizeof(char));
  snprintf(arg, 128, "\"idProd\"=$%d ;", mult+1);
  strncat(Query, arg, 128);
  
  types[mult] = __DB_PG_OID_BIGINT;
  arg1 = htonll(IDProduction);
  args[mult] = (char *)&arg1;
  lens[mult] = sizeof(int64_t);
  form[mult] = __DB_PG_FORMAT_BINARY;
  mult++;

  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);

  if(PQresultStatus(res) != PGRES_COMMAND_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }
  
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END 
  return 1;
}
int db_pg_updt_ouvrage(
  int64_t IDProduction,
  const char* IntituleOuvrage,
  const char* EditionOuvrage,
  const char* LieuPublication,
  const char* Volume,
  int64_t DatePublication,
  int NbrPages
)
{  
  {
    int r = db_pg_chck_production(IDProduction, NULL);
    if(r != 1)
      return !r ? -4 : r;
  }
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(6)
  char cond[128 * 6];
  bzero(cond, 128* 6);
  char arg[128];
  int mult = 0;
  int len, totlen = 0;

  int64_t arg1, *nums, arg2;
  int arg3; 
  if(IntituleOuvrage != NULL)
  {
    totlen += strlen("\"intituleOuv\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"intituleOuv\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)IntituleOuvrage;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(EditionOuvrage != NULL)
  {
    totlen += strlen("\"editionOuv\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"editionOuv\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)EditionOuvrage;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(LieuPublication != NULL)
  {
    totlen += strlen("\"lieuPublicationOuv\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"lieuPublicationOuv\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)LieuPublication;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(Volume != NULL)
  {
    totlen += strlen("\"volumeOuv\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"volumeOuv\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Volume;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(DatePublication > 1)
  {
    totlen += strlen("\"datePublicationOuv\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"datePublicationOuv\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);
    
    types[mult] = __DB_PG_OID_BIGINT;
    arg2 = htonll(DatePublication);
    args[mult] = (char *)&arg2;
    lens[mult] = sizeof(int64_t);
    form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
  }
  if(NbrPages > 1)
  {
    totlen += strlen("\"nbrPages\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"nbrPages\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);
    
    types[mult] = __DB_PG_OID_INT;
    arg3 = htonl(NbrPages);
    args[mult] = (char *)&arg3;
    lens[mult] = sizeof(int);
    form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
  }
  if(!(mult))
  {
    __DB_PG_CONN_END
    return -2;
  }
  len = strlen(__DB_PG_QUERY_UPDT_TYPE_VAR) + totlen + 15 + strlen("\"idProd\"=$NNNN  ");
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_UPDT_TYPE_VAR, "Ouvrage", cond); 
  
  bzero(arg, 128 * sizeof(char));
  snprintf(arg, 128, "\"idProd\"=$%d ;", mult+1);
  strncat(Query, arg, 128);
  
  types[mult] = __DB_PG_OID_BIGINT;
  arg1 = htonll(IDProduction);
  args[mult] = (char *)&arg1;
  lens[mult] = sizeof(int64_t);
  form[mult] = __DB_PG_FORMAT_BINARY;
  mult++;


  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);

  if(PQresultStatus(res) != PGRES_COMMAND_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }
  
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return 1;
}
int db_pg_updt_publication(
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
  {
    int r = db_pg_chck_production(IDProduction, NULL);
    if(r != 1)
      return !r ? -4 : r;
  }
  __DB_PG_CONN_INIS
  __DB_PG_TABLES_INIS(8)
  char cond[128 * 8]; 
  bzero(cond, 128*8);
  char arg[128];
  int mult = 0;
  int len, totlen = 0;

  int64_t arg1, arg2, *nums;
  if(TitrePublication != NULL)
  {
    totlen += strlen("\"titrePub\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"titrePub\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)TitrePublication;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(TitreJournal != NULL)
  {
    totlen += strlen("\"titreJournal\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"titreJournal\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)TitreJournal;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(VolumePublication != NULL)
  {
    totlen += strlen("\"volumePub\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"volumePub\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)VolumePublication;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(NumeroPage != NULL)
  {
    totlen += strlen("\"numPage\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"numPage\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)NumeroPage;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(IntervalPagesPub != NULL)
  {
    totlen += strlen("\"intervalPagesPub\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"intervalPagesPub\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)IntervalPagesPub;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(Date > 1)
  {
    totlen += strlen("\"datePub\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"datePub\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);
    
    types[mult] = __DB_PG_OID_BIGINT;
    arg2 = htonll(Date);
    args[mult] = (char *)&arg2;
    lens[mult] = sizeof(int64_t);
    form[mult] = __DB_PG_FORMAT_BINARY;
    mult++;
  }
  if(Type != NULL)
  {
    totlen += strlen("\"type\"=$NN") +(mult ? 2 : 0);
    bzero(arg, 32 * sizeof(char));
    snprintf(arg, 32, "%s\"type\"=$%d", mult ? ", " : "", mult+1);
    strncat(cond, arg, 32);

    types[mult] = __DB_PG_OID_TEXT;
    args[mult] = (char *)Type;
    lens[mult] = 0;
    form[mult] = __DB_PG_FORMAT_STRING;
    mult++;
  }
  if(!( mult))
  {
    __DB_PG_CONN_END
    return -2;
  }
  len = strlen(__DB_PG_QUERY_UPDT_TYPE_VAR) + totlen + 15 + strlen("\"idProd\"=$NNNN  ");
  char *Query = calloc(len, sizeof(char));
  snprintf(Query, len, __DB_PG_QUERY_UPDT_TYPE_VAR, "Publication", cond); 
  
  bzero(arg, 128 * sizeof(char));
  snprintf(arg, 128, "\"idProd\"=$%d ;", mult+1);
  strncat(Query, arg, 128);
  
  types[mult] = __DB_PG_OID_BIGINT;
  arg1 = htonll(IDProduction);
  args[mult] = (char *)&arg1;
  lens[mult] = sizeof(int64_t);
  form[mult] = __DB_PG_FORMAT_BINARY;
  mult++;

  res = PQexecParams(
    con,
    Query,
    mult,
    types,
    __DB_PG_CAST_ARGS_TABLE args,
    lens,
    form,
    __DB_PG_FORMAT_STRING
  );
  free(Query);

  if(PQresultStatus(res) != PGRES_COMMAND_OK)
  {
    fprintf(stderr, "Error : %s\n", PQerrorMessage(con));
    __DB_PG_FREE_RESULT
    __DB_PG_CONN_END;
    return -3;
  }

   
  __DB_PG_FREE_RESULT
  __DB_PG_CONN_END
  return 1;
}
#pragma endregion
