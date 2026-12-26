#ifndef CONN_H
#define CONN_H


#include <stdint.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/epoll.h>


typedef struct server server_t;


#define CONN_BUF_SIZE 16384


typedef struct conn {
    int      fd;
    uint8_t  buf[CONN_BUF_SIZE];
    size_t   len;
    size_t   off;
    uint32_t events;
    bool     eof;
} conn_t;


conn_t* conn_new ( int fd );
void conn_free ( conn_t* c );
int conn_handle ( server_t* s, conn_t* c, uint32_t ev );


#endif // CONN_H