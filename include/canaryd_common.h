#ifndef CANARYD_COMMON_H
#define CANARYD_COMMON_H

/* Defines the request and reply struct common to server and client*/
#include <stdint.h>

#define PATH_LENGTH 4096
#define SERVER_SOCKET_PATH "/tmp/canary_server.sock"
#define LISTEN_BACKLOG 50

#define EXT_SUCCESS 0
#define EXT_ERR_SOCK_INIT 1
#define EXT_ERR_SOCK_BIND 2
#define EXT_ERR_SOCK_LISTEN 3
#define EXT_ERR_SOCK_CONNECT 4
#define EXT_ERR_SOCK_CLOSE 5
#define EXT_ERR_SOCK_UNLINK 6
#define EXT_ERR_SOCK_SEND 7
#define EXT_ERR_SOCK_RECV 8
#define EXT_ERR_INSUFFICIENT_ARGS 9
#define EXT_ERR_FORK 10
#define EXT_ERR_CHDIR 11
#define EXT_ERR_EXECLP 12
#define EXT_ERR_PIPE 13
#define EXT_NULL_REPO_PATH 14
#define EXT_NULL_DIR_OUT 15
#define EXT_INVALID_SHA 16
#define EXT_ERR_OPEN_DEVNULL 17
#define EXT_ERR_WAITPID 18
#define EXT_ERR_CHILD_EXIT 19
#define EXT_ERR_DIR_BUFF_TOO_SMALL 20
#define EXT_ERR_MKDTEMP 21
#define EXT_ERR_TAR_BUFF_TOO_SMALL 22
#define EXT_ERR_CHECKOUT_COMMIT 23

typedef enum
{
    CANARYD_STATUS_SUCCESS = 0,
    CANARYD_STATUS_BUILD_FAIL,
    CANARY_STATUS_TIMEOUT,
    CANARY_STATUS_BUILD_CMD_NOT_FOUND,  /* build_detect couldn't resolve a command */
    CANARYD_STATUS_INTERNAL_ERR,        /* daemon-side failure unrelated to the build itself */
    CANARYD_STATUS_CACHED_SUCCESS,      /* distinguish "we verified this, cached" from a fresh run */
} canaryd_status_t;

typedef struct
{
    uint32_t protocol_version;
    uint64_t req_id;
    char repo_path[PATH_LENGTH];
    char commit_hash[41]; // 40 hex chars + null char
    char build_cmd[256];
    uint32_t timeout_sec; /* 0 = use daemon default */
} canaryd_build_req_t;

typedef struct
{
    uint32_t protocol_version;
    uint64_t req_id;
    canaryd_status_t status;
    int32_t exit_code; // build exit code
    uint32_t build_duration_ms;
    uint32_t output_len;
    /* output bytes streamed separately, not embedded here */
} canaryd_build_response_t;


#endif