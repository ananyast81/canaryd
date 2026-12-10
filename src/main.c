#include <stdio.h>
#include <signal.h>

#include "daemonize.h"
#include "socket_server.h"

int main(int argc, char *argv[])
{
    int run_as_daemon = 0;

    for(int i=0; i<argc; i++)
    {
        if(strcmp(argv[i], "-d") == 0 || strcmp(argv[i], "--daemon") == 0)
            run_as_daemon = 1;
        else
        {
            fprintf(stderr, "Usage: %s [-d | --daemon]\n -d, --daemon run in the background\n", argv[0]);
            return 1;
        }
    }

    signal(SIGPIPE, SIG_IGN);

    if(run_as_daemon)
    {
        printf("Canary server starting in background\n");
        fflush(stdout);                 // flush before fork so it isn't printed twice
        daemonize();
    }
    else
        printf("Canary server starting\n");

    socket_server_t server_data;
    canaryd_build_req_t req;

    socket_server_create(&server_data);
    socket_server_run(&server_data, &req);

    return 0;
}