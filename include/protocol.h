#ifndef CANARYD_PROTOCOL_H
#define CANARYD_PROTOCOL_H

/* Sending req struct in chunks */
int protocol_send_request(int sender_fd, canaryd_build_req_t *req);

int protocol_recv_request(int sender_fd, canaryd_build_req_t *req);

int protocol_send_response(int sender_fd, canaryd_build_response_t *resp);

int protocol_recv_response(int sender_fd, canaryd_build_response_t *resp);

#endif