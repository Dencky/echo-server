#include "server.h"


static int server_add_listeners ( server_t* s, const server_config_t* config )
{
    s->socket_fd = net_listen ( config->host, config->port ); // TODO: rewrite to support multiple listeners
    if ( s->socket_fd < 0 ) return -1;

    return 0;
}


static void server_add_conn ( server_t *s, int fd )
{
    if (fd >= s->max_connections)
    {
        close ( fd );
        return;
    }

    conn_t *c = conn_new ( fd );
    if ( !c )
    {
        close ( fd );
        return;
    }

    c->events = EPOLLIN | EPOLLRDHUP;
    struct epoll_event ev = { .events = c->events, .data.fd = fd };
    if ( epoll_ctl ( s->epoll_fd, EPOLL_CTL_ADD, fd, &ev ) < 0)
    {
        perror ( "epoll_ctl add" );
        conn_free ( c );
        return;
    }

    s->connections[ fd ] = c;
}


static void server_close_conn ( server_t *s, conn_t *c )
{
    epoll_ctl ( s->epoll_fd, EPOLL_CTL_DEL, c->fd, NULL );
    s->connections[ c->fd ] = NULL;
    conn_free ( c );
}


int server_init ( server_t* s, const server_config_t* config )
{
    memset ( s, 0, sizeof ( server_t ) );
    s->socket_fd = -1;
    s->epoll_fd = -1;

    s->max_connections = 1000;
    s->connections = calloc ( ( size_t ) s->max_connections, sizeof ( *s->connections ) );
    if ( !s->connections ) { perror ( "calloc" ); goto fail; }

    if ( server_add_listeners ( s, config ) != 0 ) goto fail;

    s->epoll_fd = epoll_create1 ( EPOLL_CLOEXEC );
    if ( s->epoll_fd < 0 ) { perror ( "epoll_create1" ); goto fail; }

    struct epoll_event ev;
    memset ( &ev, 0, sizeof ( ev ) );

    ev.events = EPOLLIN;
    ev.data.fd = s->socket_fd;

    if ( epoll_ctl ( s->epoll_fd, EPOLL_CTL_ADD, s->socket_fd, &ev ) < 0 )
    {
        perror ( "epoll_ctl" );
        goto fail;
    }

    s->running = 1;
    return 0;

fail:
    {
    server_destroy ( s );
    return -1;
    }
}


int server_loop ( server_t* s )
{
    struct epoll_event evs[ 64 ];
    while ( s->running )
    {
        int n = epoll_wait ( s->epoll_fd, evs, 64, -1 );
        if ( n < 0 )
        {
            if ( errno == EINTR ) continue;
            perror ( "epoll_wait" );
            return -1;
        }

        for (int i = 0; i < n; i++)
        {
            if ( evs[ i ].data.fd == s->socket_fd )
            {
                for (;;)
                {
                    int cfd = accept4 ( s->socket_fd, NULL, NULL, SOCK_NONBLOCK | SOCK_CLOEXEC );

                    if ( cfd < 0 )
                    {
                        if (errno == EAGAIN || errno == EWOULDBLOCK) break;
                        if (errno == EINTR || errno == ECONNABORTED) continue;
                        perror("accept4");
                        break;
                    }
                    printf ("accepted fd=%d\n", cfd);
                    server_add_conn ( s, cfd );
                }
            }
            else
            {
                conn_t* c =  s->connections[ evs[ i ].data.fd ];
                if ( c && conn_handle ( s, c, evs[ i ].events ) )
                    server_close_conn ( s, c );
            }
        }
    }

    return 0;
}


void server_destroy ( server_t* s )
{
    if ( s->connections )
    {
        for ( int i = 0; i < s->max_connections; i++ )
        {
            if ( s->connections[ i ] )
                conn_free ( s->connections[ i ]);
        }
        free ( s->connections );
        s->connections = NULL;
    }

    if ( s->socket_fd >= 0 ) close ( s->socket_fd );
    if ( s->epoll_fd >= 0 ) close ( s->epoll_fd );
    s->socket_fd = -1;
    s->epoll_fd = -1;
}
