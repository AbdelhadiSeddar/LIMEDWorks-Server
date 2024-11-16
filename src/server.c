#include "server.h"
#include "auth.h"
#include "vars.h"
#include <stdlib.h>

SNF_thpool *ThreadPool;

int SOCKET = 0;
struct sockaddr_in _SERVER_ADDR;
struct sockaddr_in _CLIENT_ADDR;
socklen_t _CLIENT_LEN;

void server_setup()
{
  vars_load();
  handler_initialize();
  fprintf(stderr, "Connection a Postgres .. \n");
  if(db_pg_initialize() < 0)
    exit(EXIT_FAILURE);
  auth_initialize();
  SOCKET = socket(AF_INET, SOCK_STREAM, 0);
  bzero(&_SERVER_ADDR, sizeof(struct sockaddr_in));
  _SERVER_ADDR.sin_family = AF_INET;
  _SERVER_ADDR.sin_port = htons(_PORT);
  _SERVER_ADDR.sin_addr.s_addr = htonl(INADDR_ANY);
  if (bind(SOCKET, (struct sockaddr *)&_SERVER_ADDR, sizeof(_SERVER_ADDR)) < 0)
  {
    fprintf(stderr, "Le Port %d est deja pris\n", _PORT);
    exit(EXIT_FAILURE);
  }
  fprintf(stderr, "le Port %d est pris\n", _PORT);
  if (listen(SOCKET, _MAX_QUEUE))
  {
    fprintf(stderr, "Erreur Lors l'attente des Clients\n");
    exit(EXIT_FAILURE);
  }
  fprintf(stderr, "Attente des clients\n");
  fprintf(stderr, "Demarrage de Server Worker.\n");
  if (snf_thpool_inis(&ThreadPool, __MAX_THREADS, server_worker, NULL) < 0)
  {
    perror("Demarrage de Thread principale a echoue, ( Verifiez si MAX_Threads est >= 3 )");
    exit(EXIT_FAILURE);
  }
  
  snf_thpool_join(ThreadPool);
  close(SOCKET);
}

void *server_worker(void *arg)
{
    fprintf(stderr, "Server Worker a dermaree.\n");
    while (1)
    {
        int *sockclt = calloc(1, sizeof(int));
        *sockclt = accept(SOCKET, (struct sockaddr *)&_CLIENT_ADDR, &_CLIENT_LEN);
        if (*sockclt < SOCKET)
        {
            fprintf(stderr, "Une erreur est survenu lors l'acceptation des clients.\nError (%d) %s\n", errno, strerror(errno));
            exit(EXIT_FAILURE);
        }
        if (*sockclt > SOCKET)
        {
            snf_thpool_addwork(ThreadPool, handle_clients, (void *)sockclt);
        }
    }
}
