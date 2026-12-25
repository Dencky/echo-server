#undef NDEBUG // assert must stay active even with -DNDEBUG
#include <assert.h>
#include "net.h"


static int listen_on_free_port ( struct sockaddr_in* addr )
{
    int fd = net_listen ( "127.0.0.1", "0" );
    assert ( fd >= 0 );

    socklen_t len = sizeof ( *addr );
    assert ( getsockname ( fd, ( struct sockaddr* ) addr, &len ) == 0 );

    return fd;
}


static void test_client_can_connect ( void )
{
    struct sockaddr_in addr;
    int listener = listen_on_free_port ( &addr );

    int client = socket ( AF_INET, SOCK_STREAM, 0 );
    assert ( client >= 0 );
    assert ( connect ( client, ( struct sockaddr* ) &addr, sizeof ( addr ) ) == 0 );

    close ( client );
    close ( listener );
}


static void test_busy_port_fails ( void )
{
    struct sockaddr_in addr;
    int listener = listen_on_free_port ( &addr );

    char port[ 16 ];
    snprintf ( port, sizeof ( port ), "%d", ntohs ( addr.sin_port ) );
    assert ( net_listen ( "127.0.0.1", port ) == -1 );

    close ( listener );
}


int main ( void )
{
    test_client_can_connect ();
    test_busy_port_fails ();

    printf ( "test_net: OK\n" );
    return 0;
}
