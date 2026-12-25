#ifndef NET_H
#define NET_H


#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <netdb.h>
#include <unistd.h>
#include <errno.h>


int net_listen ( const char* host, const char* port );


#endif // NET_H