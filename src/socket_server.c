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
#include "checkout.h"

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
        canaryd_build_response_t resp = {0};
        peer_addr_size = sizeof(data->peer_addr);
        printf("\nWaiting for connection... \n");
        data->cfd = accept(data->sfd, (struct sockaddr *)&data->peer_addr, &peer_addr_size);
        if(data->cfd == -1)
        {
            fprintf(stderr, "Client connection failed\n");
            exit(EXT_ERR_SOCK_CONNECT);
        }
        printf("Server connected to client\n\n");
        
        if(protocol_recv_request(data->cfd, req) != EXT_SUCCESS)
        {
            fprintf(stderr, "Failed to receive request\n");
            close(data->cfd);
            continue;
        }

        printf("[SERVER] Request received\n");
        printf("Protocol version: %d\n", req->protocol_version);
        printf("Request ID: %ld\n", req->req_id);
        printf("Repo path: %s\n", req->repo_path);
        printf("Commit Hash: %s\n", req->commit_hash);
        printf("Build cmd: %s\n", req->build_cmd);
        printf("Timeout sec: %d\n\n", req->timeout_sec);

        resp.protocol_version = req->protocol_version;
        resp.req_id = req->req_id;

        // Extraxt the pushed commit into temp dir
        char workdir[PATH_LENGTH];
        if(checkout_create(req->repo_path, req->commit_hash, workdir, sizeof(workdir)) != EXT_SUCCESS)
        {
            fprintf(stderr, "Checkout failed\n");
            resp.status = CANARYD_STATUS_INTERNAL_ERR;
        }
        else
        {
            // Build in temp dir
            if(run_build_cmd(workdir, req->build_cmd, req->repo_path, &resp) != EXT_SUCCESS)
                resp.status = CANARYD_STATUS_BUILD_FAIL;
            else
                resp.status = CANARYD_STATUS_SUCCESS;

            // Delete temp dir once build has returned
            checkout_destroy(workdir);
        }

        printf("\nSending response...\n");
        if(protocol_send_response(data->cfd, &resp) != EXT_SUCCESS)
        {
            fprintf(stderr, "Failed to send response\n");
        }

        close(data->cfd);
    }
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