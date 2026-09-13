#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>

#include "canaryd_common.h"

int protocol_send_request(int sender_fd, canaryd_build_req_t *req)
{
    int len = sizeof(*req);
    printf("Length of request struct: %d\n", len);
    const char *data = (const char*)req; // Points to the same struct as req pointer

    ssize_t n = send(sender_fd, data, len, 0);
    printf("n = %ld\n", n);
    if(n < 0)
    {
        perror("request client send() failed");
        return EXT_ERR_SOCK_SEND;
    }

    return EXT_SUCCESS;
}

int protocol_recv_request(int sender_fd, canaryd_build_req_t *req)
{
    int n;
    int len = sizeof(*req);
    void *data = (void *)req;

    if((n = recv(sender_fd, data, len, 0)) < 0)
    {
        perror("request server recv() failed");
        return EXT_ERR_SOCK_RECV;
    }
    printf("Received request struct successfully!\n");
    return EXT_SUCCESS;
}

int protocol_send_response(int client_fd, const canaryd_build_response_t *resp)
{
    int len = sizeof(*resp);
    printf("Length of response struct: %d\n", len);
    const char *data = (const char*)resp;

    ssize_t n = send(client_fd, data, len, 0);
    printf("n = %ld\n", n);
    if(n < 0)
    {
        perror("response client send() failed");
        return EXT_ERR_SOCK_SEND;
    }

    return EXT_SUCCESS;
}

int protocol_recv_response(int client_fd, canaryd_build_response_t *resp)
{
    int n;
    int len = sizeof(*resp);
    void *data = (void *)resp;

    if((n = recv(client_fd, data, len, 0)) < 0)
    {
        perror("response server recv() failed");
        return EXT_ERR_SOCK_RECV;
    }
    printf("Received response struct successfully!\n");
    return EXT_SUCCESS;
}