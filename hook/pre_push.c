/* UDS Client*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/types.h>

#include "canaryd_common.h"
#include "protocol.h"

typedef struct
{
    int cfd;
    struct sockaddr_un my_addr;
} socket_client_t;


int socket_client_create(socket_client_t *data)
{
    data->cfd = socket(AF_UNIX, SOCK_STREAM, 0);
    if(data->cfd < 0)
    {
        perror("clien socket init failed");
        exit(EXT_ERR_SOCK_INIT);
    }
    return EXT_SUCCESS;
}

int socket_client_connect(socket_client_t *data)
{
    memset(&data->my_addr, 0, sizeof(data->my_addr));
    data->my_addr.sun_family = AF_UNIX;
    strncpy(data->my_addr.sun_path, SERVER_SOCKET_PATH, sizeof(data->my_addr)-1);

    if(connect(data->cfd, (struct sockaddr *)&data->my_addr, sizeof(data->my_addr)) == -1)
    {
        perror("client connect() failed");
        exit(EXT_ERR_SOCK_CONNECT);
    }

    printf("Client connected to server\n");
    return EXT_SUCCESS;
}

int socket_client_send_req(socket_client_t *data, canaryd_build_req_t *req)
{
    return protocol_send_request(data->cfd, req);
}

int socket_client_recv_resp(socket_client_t *data, canaryd_build_response_t *resp)
{
    return protocol_recv_response(data->cfd, resp);
}

int main()
{
    canaryd_build_req_t req;
    req.protocol_version = 1;
    req.req_id = 1;
    strcpy(req.repo_path, "/home/ananya/Makefiles");
    strcpy(req.commit_hash, "734713bc047d87bf7eac9674765ae793478c50d3");
    strcpy(req.build_cmd, "make");
    req.timeout_sec = 0;

    canaryd_build_response_t resp;

    socket_client_t data;

    socket_client_create(&data);
    socket_client_connect(&data);
    socket_client_send_req(&data, &req);

    if(socket_client_recv_resp(&data, &resp) == EXT_SUCCESS)
    {
        printf("\nResponse received by server\n");
        printf("Protocol version: %d\n", resp.protocol_version);
        printf("Request ID: %ld\n", resp.req_id);
        printf("Status: %d\n", resp.status);
        printf("Exit code: %d\n", resp.exit_code);
        printf("Build duration (ms): %d\n", resp.build_duration_ms);
        printf("Output len: %d\n", resp.output_len);
    }
    else
        printf("No response received\n");
    
}