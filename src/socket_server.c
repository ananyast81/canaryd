#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <errno.h>

#include "socket_server.h"
#include "canaryd_common.h"
#include "protocol.h"
#include "build_runner.h"

int socket_server_create(socket_server_t *data)
{
    data->sfd = socket(AF_UNIX, SOCK_STREAM, 0);
    if(data->sfd < 0)
    {
        perror("socket init failed");;
        exit(EXT_ERR_SOCK_INIT);
    }

    memset(&data->my_addr, 0, sizeof(data->my_addr));
    data->my_addr.sun_family = AF_UNIX;
    strncpy(data->my_addr.sun_path, SERVER_SOCKET_PATH, sizeof(data->my_addr.sun_path)-1);

    // Remove any stale socket file left behind from previous runs
    if (unlink(SERVER_SOCKET_PATH) == -1 && errno != ENOENT)
    {
        perror("unlink() failed removing stale socket");
        exit(EXT_ERR_SOCK_BIND);
    }

    // Assign address to this socket server
    if(bind(data->sfd, (struct sockaddr *)&data->my_addr, sizeof(data->my_addr)) == -1)
    {
        perror("bind() error");
        exit(EXT_ERR_SOCK_BIND);
    }

    // Ready to form connections
    if(listen(data->sfd, LISTEN_BACKLOG) == -1)
    {
        perror("listen() failed");
        exit(EXT_ERR_SOCK_LISTEN);
    }

    return EXT_SUCCESS;
}

int socket_server_run(socket_server_t *data, canaryd_build_req_t *req)
{
    socklen_t peer_addr_size;
    while(1)
    {
        peer_addr_size = sizeof(data->peer_addr);
        printf("\nWaiting for connection... \n");
        data->cfd = accept(data->sfd, (struct sockaddr *)&data->peer_addr, &peer_addr_size);
        if(data->cfd == -1)
        {
            fprintf(stderr, "Client connection failed\n");
            exit(EXT_ERR_SOCK_CONNECT);
        }
        printf("Server connected to client\n\n");

        protocol_recv_request(data->cfd, req);

        printf("Protocol version: %d\n", req->protocol_version);
        printf("Request ID: %ld\n", req->req_id);
        printf("Repo path: %s\n", req->repo_path);
        printf("Commit Hash: %s\n", req->commit_hash);
        printf("Build cmd: %s\n", req->build_cmd);
        printf("Timeout sec: %d\n\n", req->timeout_sec);

        // Call the build runner
        run_build_cmd(req->repo_path, req->build_cmd);

        /*FAKE RESPONSE*/
        canaryd_build_response_t resp;
        resp.protocol_version = req->protocol_version;
        resp.req_id = req->req_id;
        resp.status = CANARYD_STATUS_SUCCESS;
        resp.exit_code = 1;
        resp.build_duration_ms = 72;
        resp.output_len = 100;

        printf("\nSending fake response...\n");
        if(protocol_send_response(data->cfd, &resp) != EXT_SUCCESS)
        {
            fprintf(stderr, "Failed to send response\n");
        }
    }

    return EXT_SUCCESS;
}

int socket_server_destroy(socket_server_t data)
{
    if(close(data.sfd) == -1)
    {
        fprintf(stderr, "Error closing server socket endpoint\n");
        exit(EXT_ERR_SOCK_CLOSE);
    }
    
    if(unlink(SERVER_SOCKET_PATH) == -1)
    {
        fprintf(stderr, "Socket unlinking error\n");
        exit(EXT_ERR_SOCK_UNLINK);
    }

    return EXT_SUCCESS;
}