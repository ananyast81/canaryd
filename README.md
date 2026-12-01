# canaryd

A roundabout way to solve the pre-push build problem, mainly to learn about Linux daemons.

`canaryd` is a small C daemon that builds your project before a `git push`. A `pre-push` hook sends the commit to the daemon over a Unix domain socket. The daemon runs the build, captures the output and sends the result back to the hook.

## Why this exists

A plain `pre-push` shell script can already run a build before pushing and CI covers the rest. This project uses a persistent daemon to practice the systems programming involved, not to replace existing tools.

Things it exercises:

- Daemonization (double fork, `setsid`, pidfile with `flock`)
- IPC over Unix domain sockets (`SOCK_STREAM`)
- A custom binary wire protocol with fixed-size request/response structs and a variable-length output payload
- Handling partial `send()`/`recv()` on stream sockets
- Subprocess management: `fork`/`exec`, process groups, pipe capture with `poll()`, timeouts with `killpg`, and `waitpid`
- Separate client and daemon binaries sharing one protocol layer

## Architecture

```
git push
   │
   ▼
.git/hooks/pre-push  (pushd-hook)
   │  request struct over Unix socket
   ▼
canaryd (daemon)
   ├─ build_detect : picks a build command if none is given
   ├─ build_runner : fork/exec `sh -c <cmd>`, captures stdout+stderr, enforces timeout
   └─ protocol     : framing for request/response
   │
   ▼
response struct + build output  ──►  hook prints result
```

### Layout

```
include/   shared headers (canaryd_common.h, protocol.h)
src/       daemon: main, daemonize, socket_server, build_runner, build_detect, protocol
hook/      client: pre_push.c
```

## Build and run

```bash
make            # builds build/canaryd and build/pushd-hook
./build/canaryd # start the daemon
```

In a repo you want checked, install the hook:

```bash
ln -s /absolute/path/to/build/pushd-hook .git/hooks/pre-push
```

Then `git push` as usual.

## Protocol

Each connection carries one request and one response.

- **Request** (`canaryd_build_req_t`, fixed size): protocol version, request ID, repo path, commit hash, build command, timeout.
- **Response** (`canaryd_build_response_t`, fixed size): protocol version, request ID, status, exit code, build duration, output length. The captured build output follows as `output_length` raw bytes.

Structs are sent as raw bytes. This assumes the client and daemon are built by the same compiler on the same architecture, which holds here because both run on the same machine. A portable protocol would serialize field by field with explicit byte order.

## Design decisions

- **Local, single-user only.** The build command is run through `sh -c` as the invoking user. The daemon trusts the client, which is acceptable only because both run as the same user on the same machine. Do not expose the socket to untrusted users or a network.
- **Merged output.** stdout and stderr go through one pipe so errors appear in the order they were written.
- **Timeouts kill the whole process group**, so child processes spawned by the build don't survive.
- **Advisory by default.** The hook is a guardrail, not enforcement. `git push --no-verify` bypasses it and CI remains the real gate.

## Known limitations

- Builds currently run in the repo's working directory, so uncommitted changes can affect the result.
- Builds are not cached, so every push does a full build.
- Requires Linux. Developed on Linux only.

## License

MIT