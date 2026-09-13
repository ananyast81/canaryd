#ifndef CANARYD_SOCKET_SERVER_H
#define CANARYD_SOCKET_SERVER_H

#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>

#include "canaryd_common.h"

/*
 * socket_server_t
 *
 * Opaque handle representing a running listener. Callers (main.c)
 * shouldn't need to touch its fields directly — hence no struct
 * body exposed here, only a forward declaration. Keeps socket_server.c
 * free to change its internal representation without breaking callers.
 */
typedef struct
{
    int sfd, cfd;
    struct sockaddr_un my_addr, peer_addr;

} socket_server_t;

/*
 * socket_server_create()
 *
 * Creates and binds a Unix domain socket at `socket_path`, and
 * starts listening for incoming connections.
 *
 * Handles the usual UDS gotchas:
 *   - unlinks any stale socket file left behind by a crashed
 *     previous instance before binding (safe because the pidfile
 *     lock already guarantees no other live daemon owns it)
 *   - sets socket file permissions (0660) so only the daemon's
 *     user/group can connect, not world-writable
 *
 * `queue` is stored internally and used to enqueue parsed build
 * requests as connections come in.
 *
 * Returns a valid handle on success, or NULL on failure (errno set).
 */
int socket_server_create(socket_server_t *data);


/*
 * socket_server_run()
 *
 * Blocking accept loop. Accepts incoming connections one at a time,
 * reads a request (via protocol.c's parsing functions), enqueues it
 * on the build queue, and — once a result is available — writes the
 * response back to the client before closing that connection.
 *
 * Intended to run on the daemon's main thread (or a dedicated
 * accept thread, if build_runner ends up needing worker threads).
 *
 * Returns 0 on clean shutdown (triggered by socket_server_stop()
 * from a signal handler), or -1 on unrecoverable error.
 */
int socket_server_run(socket_server_t *data, canaryd_build_req_t *req);


/*
 * socket_server_stop()
 *
 * Signals the blocking wait accept loop in socket_server_run() to exit cleanly on
 * its next iteration. Safe to call from a signal handler (e.g. on
 * SIGTERM) — only sets an internal flag / writes to a self-pipe,
 * does no unsafe work inside the handler itself.
 */
void socket_server_stop();


/*
 * socket_server_destroy()
 *
 * Closes the listening socket, unlinks the socket file, and frees
 * the handle. Should be called after socket_server_run() returns,
 * as part of the daemon's shutdown sequence.
 */
int socket_server_destroy(socket_server_t data);

#endif