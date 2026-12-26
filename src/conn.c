#include "conn.h"
#include "server.h"


conn_t *conn_new ( int fd )
{
    conn_t *c = calloc(1, sizeof *c);
    if (c) c->fd = fd;
    return c;
}


void conn_free ( conn_t* c )
{
    if ( !c ) return;
    close ( c->fd );
    free ( c );
}


static int conn_read ( conn_t* c )
{
    if ( c->off > 0 ) {
        memmove( c->buf, c->buf + c->off, c->len - c->off );
        c->len -= c->off;
        c->off = 0;
    }

    while ( c->len < CONN_BUF_SIZE ) {

        ssize_t n = read ( c->fd, c->buf + c->len, CONN_BUF_SIZE - c->len );

        if ( n > 0 )
        {
            c->len += n;
            continue;
        }

        if ( n == 0 )
        {
            c->eof = true;
            break;
        }

        if ( errno == EINTR ) continue;
        if ( errno == EAGAIN || errno == EWOULDBLOCK ) break;
        return -1;
    }

    return 0;
}


static int conn_flush(conn_t* c)
{
    while ( c->off < c->len ) {
        ssize_t n = send( c->fd, c->buf + c->off, c->len - c->off, MSG_NOSIGNAL );
        if ( n > 0 )
        {
            c->off += n;
            continue;
        }
        if ( n < 0 && errno == EINTR ) continue;
        if ( n < 0 && ( errno == EAGAIN || errno == EWOULDBLOCK ) ) break;
        return -1;
    }

    return 0;
}


static int conn_update_events(server_t* s, conn_t* c)
{
    uint32_t want = 0;
    if ( !c->eof && ( c->len - c->off ) < CONN_BUF_SIZE )
        want |= EPOLLIN | EPOLLRDHUP;
    if ( c->off < c->len )
        want |= EPOLLOUT;

    if ( want == c->events ) return 0;
    struct epoll_event ev = { .events = want, .data.fd = c->fd };
    if ( epoll_ctl ( s->epoll_fd, EPOLL_CTL_MOD, c->fd, &ev ) < 0 ) return -1;
    c->events = want;
    return 0;
}


int conn_handle(server_t* s, conn_t* c, uint32_t ev)
{
    if ( ev & ( EPOLLERR | EPOLLHUP ) ) return -1;
    if ( ( ev & ( EPOLLIN | EPOLLRDHUP ) ) && conn_read ( c ) < 0 ) return -1;
    if ( conn_flush ( c ) < 0 ) return -1;
    if ( c->eof && c->off == c->len ) return -1;
    return conn_update_events ( s, c );
}
