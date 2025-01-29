#ifndef SERVER_H
#define SERVER_H
#define __STDC_WANT_LIB_EXT1__ 1
#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <strings.h>
#include <string.h>
#include <arpa/inet.h>
#include <SNF/thpool.h>
#include <SNF/network.h>
#include <SNF/vars.h>
#include "lib/cJSON.h"

#include "db/postgres.h"
#include "Handler.h"
#include "vars.h"

extern void server_setup();
extern void *server_worker(void *arg);
extern void server_send();
extern void server_recv();

extern void *handle_clients(void *arg);

#endif
