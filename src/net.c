#include "net.h"


static int open_listener ( const struct addrinfo* ai )
{
    int fd = socket (   ai->ai_family,
                        ai->ai_socktype | SOCK_NONBLOCK | SOCK_CLOEXEC,
                        ai->ai_protocol );

    if ( fd < 0 ) return -1;

    int one = 1;
    if ( setsockopt ( fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof ( one ) ) < 0 )
        goto fail;
    if ( ai->ai_family == AF_INET6 &&
        setsockopt ( fd, IPPROTO_IPV6, IPV6_V6ONLY, &one, sizeof ( one ) ) < 0 )
        goto fail;

    if (    bind ( fd, ai->ai_addr, ai->ai_addrlen ) < 0 ||
            listen ( fd, SOMAXCONN ) < 0 )
        goto fail;

    return fd;

fail:
    {
        int err = errno;
        close( fd );
        errno = err;
        return -1;
    }
}


int net_listen ( const char* host, const char* port )
{
    struct addrinfo hints, *res = NULL, *ai = NULL;
    memset ( &hints, 0, sizeof ( hints ) );
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    int rc = getaddrinfo ( host , port, &hints, &res );
    if ( rc != 0 )
    {
        fprintf ( stderr, "getaddrinfo: %s\n", gai_strerror ( rc ) );
        return -1;
    }

    int fd = -1;
    for ( ai = res; ai != NULL; ai = ai->ai_next )
    {
        fd = open_listener ( ai );
        if ( fd >= 0 ) break; // TODO: add to server_t struct
    }

    if ( fd < 0 )
        fprintf ( stderr, "Cannot listen on %s:%s: %s\n", host ? host : "*", port, strerror ( errno ) );

    freeaddrinfo ( res );
    return fd;
}
