#include "server.h"
#include "Handler.h"
#include "auth.h"
#include "vars.h"
#include <SNF/epoll.h>
#include <SNF/network.h>
#include <SNF/vars.h>
#include <SNF/network.h>
#include <stdlib.h>
#include <sys/epoll.h>
#include <signal.h>
#include <sys/socket.h>

SNF_thpool *ThreadPool;


struct sockaddr_in _SERVER_ADDR;
struct sockaddr_in _CLIENT_ADDR;
socklen_t _CLIENT_LEN;

void server_setup()
{
  snf_var_default();
  

  snf_var_set(SNF_VAR_EPOLL_TIMEOUT, &(int){-1});
  vars_load();
  handler_initialize();
  signal(SIGPIPE, SIG_IGN);  
  auth_initialize();
  SNF_SERVER_SOCKET = socket(AF_INET, SOCK_STREAM, 0);
  bzero(&_SERVER_ADDR, sizeof(struct sockaddr_in));
  _SERVER_ADDR.sin_family = AF_INET;
  _SERVER_ADDR.sin_port = htons(_PORT);
  _SERVER_ADDR.sin_addr.s_addr = htonl(INADDR_ANY);
  if (bind(SNF_SERVER_SOCKET, (struct sockaddr *)&_SERVER_ADDR, sizeof(_SERVER_ADDR)) < 0)
  {
    fprintf(stderr, "Le Port %d est deja pris\n", _PORT);
    exit(EXIT_FAILURE);
  }
  fprintf(stderr, "le Port %d est pris\n", _PORT);
  if (listen(SNF_SERVER_SOCKET, _MAX_QUEUE))
  {
    fprintf(stderr, "Erreur Lors l'attente des Clients\n");
    exit(EXIT_FAILURE);
  }
  fprintf(stderr, "Connection a Postgres .. \n");
  if(db_pg_initialize() < 0)
    exit(EXIT_FAILURE);
  fprintf(stderr, "Attente des clients\n");
  fprintf(stderr, "Demarrage de Server Worker.\n");
  if (snf_thpool_inis(&ThreadPool, __MAX_THREADS, server_worker, NULL) < 0)
  {
    perror("Demarrage de Thread principale a echoue, ( Verifiez si MAX_Threads est >= 3 )");
    exit(EXIT_FAILURE);
  }
  snf_epoll_init();
  
  snf_thpool_join(ThreadPool);
  close(SNF_SERVER_SOCKET);
}

void *server_worker(void *arg)
{
  fprintf(stderr, "Server Worker a dermaree.\n");
  while (1)
  {
    snf_epoll_getList();
    struct epoll_event* clts = snf_var_get(SNF_VAR_EPOLL_EVENTS, struct epoll_event);
    for(int i = 0 ; i < SNF_NFDS; i++)
    {
      snf_epoll_del(clts[i].data.fd);

      if(clts[i].data.fd < SNF_SERVER_SOCKET)
        continue;
      int *sockclt = calloc(1, sizeof(int));

      if(clts[i].data.fd == SNF_SERVER_SOCKET)
      {
        *sockclt = accept(SNF_SERVER_SOCKET, (struct sockaddr *)&_CLIENT_ADDR, &_CLIENT_LEN);
        snf_epoll_add(SNF_SERVER_SOCKET);
      }
      else
      {
        *sockclt = clts[i].data.fd;
      }
      snf_thpool_addwork(ThreadPool, handle_client, (void*)sockclt);
    }
  }
}
