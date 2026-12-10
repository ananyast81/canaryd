/* UDS Client*/
#define _XOPEN_SOURCE 700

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
        return EXT_ERR_SOCK_INIT;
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
        close(data->cfd);
        return EXT_ERR_SOCK_CONNECT;
    }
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

// Helper that fills output with the build command
static void get_build_cmd(char *out, size_t size)
{
    char *env = getenv("CANARY_BUILD_CMD");
    if(env != NULL && env[0] != '\0')
    {
        snprintf(out, size, "%s", env);
        return;
    }

    FILE *p = popen("git config --get canary.buildcmd 2>/dev/null", "r"); // popen: runs the cmd and gives FILE * connected to its output
    if (p != NULL)
    {
        char buf[256] = {0};
        if (fgets(buf, sizeof(buf), p) != NULL)
        {
            buf[strcspn(buf, "\n")] = '\0';
            if(buf[0] != '\0')
                snprintf(out, size, "%s", buf);
        }
        pclose(p);

        if(out[0] != '\0')
            return;
    }

    // dafualt
    // snprintf(out, size, "make");
    return;
}

int main()
{
    char repo[PATH_LENGTH];
    if(getcwd(repo, sizeof(repo)) == NULL)      
        return 0;                               // fail open

    // Git sends: <local ref> <local sha> <remote ref> <remote sha> per line
    char line[1024], ref_l[256], sha_l[64], ref_r[256], sha_r[64];
    char build_cmd[256] = {0};

    get_build_cmd(build_cmd, sizeof(build_cmd));

    while(fgets(line, sizeof(line), stdin))
    {
        if(sscanf(line, "%255s %63s %255s %63s", ref_l, sha_l, ref_r, sha_r) != 4)
            continue;
        
        // all zeroes = branch deletion, nothing to build
        if(strspn(sha_l, "0") == strlen(sha_l))
            continue;

        socket_client_t data;
        canaryd_build_req_t req;
        canaryd_build_response_t resp;

        if(socket_client_create(&data) != EXT_SUCCESS || socket_client_connect(&data) != EXT_SUCCESS)
        {
            fprintf(stderr, "canary: daemon not running, skipping check\n");
            return 0;                 // fail open
        }
        
        memset(&req, 0, sizeof(req));           // set to 0
        memset(&resp, 0, sizeof(resp));

        req.protocol_version = 1;
        req.req_id = 1;
        strncpy(req.repo_path, repo, sizeof(req.repo_path)-1);
        strncpy(req.commit_hash, sha_l, sizeof(req.commit_hash)-1);
        strncpy(req.build_cmd, build_cmd, sizeof(req.build_cmd)-1);
        req.timeout_sec = 0;

        if(socket_client_send_req(&data, &req) != EXT_SUCCESS || socket_client_recv_resp(&data, &resp) != EXT_SUCCESS)
        {
            fprintf(stderr, "canary: protocol error, skipping check\n");
            close(data.cfd);
            return 0;                 // fail open
        }
        close(data.cfd);

        if(resp.status == CANARYD_STATUS_SUCCESS || resp.status == CANARYD_STATUS_CACHED_SUCCESS)
            printf("canary: build passed (%u ms)\n", (unsigned)resp.build_duration_ms);
        else if(resp.status == CANARYD_STATUS_BUILD_FAIL || resp.status == CANARY_STATUS_TIMEOUT)
        {
            fprintf(stderr, "canary: build FAILED (exit code %d), push blocked\n", resp.exit_code);
            return 1;
        }
        else
            fprintf(stderr, "canary: could not verify (status %d), allowing push\n", resp.status);
    }
    return 0;
}