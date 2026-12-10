#include <stdio.h>
#include <signal.h>

#include "daemonize.h"
#include "socket_server.h"

int main()
{
    // daemonize();
    printf("Canary server starting\n");

    signal(SIGPIPE, SIG_IGN);

    socket_server_t server_data;
    canaryd_build_req_t req;

    socket_server_create(&server_data);
    socket_server_run(&server_data, &req);

    return 0;
}