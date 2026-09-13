#include <stdio.h>

#include "daemonize.h"
#include "socket_server.h"

int main()
{
    // daemonize();
    printf("Canary starting\n");

    // Start the server side UDS
    socket_server_t server_data;
    // char buf[4096];
    canaryd_build_req_t req;


    socket_server_create(&server_data);
    socket_server_run(&server_data, &req);
    
}