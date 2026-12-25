#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "server.h"


static int parse_arguments ( int argc, char* argv[], server_config_t* config )
{
    for ( int i = 1; i < argc; ++i )
    {
        if (    strcmp ( argv[ i ], "-h" ) == 0 ||
                strcmp ( argv[ i ], "--host" ) == 0 )
        {
            if ( i + 1 >= argc )
            {
                fprintf( stderr, "Missing argument for --host\n" );
                return -1;
            }

            config->host = argv[ ++i ];
        }
        else if (   strcmp ( argv[ i ], "-p" ) == 0 ||
                    strcmp ( argv[ i ], "--port" ) == 0 )
        {
            if ( i + 1 >= argc )
            {
                fprintf( stderr, "Missing argument for --port\n" );
                return -1;
            }

            char* end = NULL;
            errno = 0;
            long port = strtol( argv[ i + 1 ], &end, 10 );

            if ( argv[ i + 1 ] == end || errno == ERANGE ||
                *end != '\0' || port <= 0 || port > 65535 )
            {
                fprintf( stderr, "Invalid port number: %s\n", argv[ i + 1 ] );
                return -1;
            }

            config->port = argv[ ++i ];
        }
        else
        {
            fprintf( stderr, "Unknown argument: %s\n", argv[ i ] );
            return -1;
        }
    }

    return 0;
}


int main ( int argc, char* argv[] )
{
    server_t s;
    server_config_t config = { NULL, "8080" };

    if ( parse_arguments( argc, argv, &config ) != 0 )
    {
        fprintf( stderr, "Failed to parse arguments\n" );
        return EXIT_FAILURE;
    }

    if ( server_init ( &s, &config ) != 0 )
    {
        fprintf( stderr, "Failed to initialize server\n" );
        return EXIT_FAILURE;
    }

    printf ( "DONE\n" );

    server_destroy ( &s );

    return EXIT_SUCCESS;
}
