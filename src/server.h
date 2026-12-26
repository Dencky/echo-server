#ifndef SERVER_H
#define SERVER_H


#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/epoll.h>
#include "net.h"
#include "conn.h"


typedef struct conn conn_t;


typedef struct server
{
    int socket_fd; // TODO: change to a list of listeners~
    int epoll_fd;
    conn_t** connections;
    int max_connections;
    volatile sig_atomic_t running;
} server_t;


typedef struct
{
    const char* host;
    const char* port;
} server_config_t;


int server_init ( server_t* s, const server_config_t* config );
int server_loop ( server_t* s );
void server_destroy ( server_t* s );

#endif // SERVER_H