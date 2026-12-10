# canaryd

> A roundabout way to solve the pre-push build problem, mainly to learn about Linux daemons.

`canaryd` is a small C daemon that builds your project before a `git push`. A `pre-push` hook sends the pushed commit to the daemon over a Unix domain socket. The daemon builds a clean checkout of that commit, captures the output and sends the result back. A failed build blocks the push.

## Why this exists

A plain `pre-push` shell script can already do this, and CI covers the rest. This project uses a persistent daemon to practice the systems programming involved:

- Daemonization (double fork, `setsid`, pidfile with `flock`)
- IPC over Unix domain sockets (`SOCK_STREAM`)
- A custom binary wire protocol with a variable-length output payload
- Handling partial `send()`/`recv()` on stream sockets
- Subprocess management: `fork`/`exec`, process groups, pipe capture with `poll()`, timeouts with `killpg`, `waitpid`
- Separate client and daemon binaries sharing one protocol layer

## Architecture

```
git push
   │
   ▼
.git/hooks/pre-push  (pushd-hook)
   │  request over Unix socket
   ▼
canaryd (daemon)
   ├─ checkout     : git archive of the pushed commit into a temp dir
   ├─ build_runner : fork/exec `sh -c <cmd>`, captures output, enforces timeout
   └─ protocol     : request/response framing
   │
   ▼
response + build output  ──►  hook prints result, exits 0 (push) or 1 (block)
```

```
include/   shared headers (canaryd_common.h, protocol.h)
src/       daemon: main, daemonize, socket_server, build_runner, build_detect, checkout, protocol
hook/      client: pre_push.c
```

## Setup

**1. Build and start the daemon**

```bash
make
./build/canaryd
```

**2. Install the hook in a repo**

```bash
cd /path/to/your/repo
ln -sf /absolute/path/to/canaryd/build/pushd-hook .git/hooks/pre-push
```

**3. Push as usual**

```bash
git push
```

## Configuration

The build command is resolved by the hook in this order:

| Priority | Source | Use |
|---|---|---|
| 1 | `CANARY_BUILD_CMD` env var | One-off override |
| 2 | `git config canary.buildcmd` | Persistent, per repo |
| 3 | `make` | Default |

```bash
# persistent, per repo (stored in .git/config, not committed)
git config canary.buildcmd "make test"
git config --unset canary.buildcmd

# one-off
CANARY_BUILD_CMD="make clean all" git push
```

Notes:

- The command runs via `sh -c` inside a clean checkout of the pushed commit, so only committed files are present (no `.git`, no gitignored files).
- Commands are limited to 255 characters. For longer ones, put them in a script in the repo (e.g. `./ci.sh`).
- Timeout: `0` in the request means the daemon default.
- Socket path is set by `SERVER_SOCKET_PATH` in `canaryd_common.h`. Use a path you can write to (e.g. `/tmp/canaryd.sock`).

## Hook behavior

| Situation | Hook exit | Result |
|---|---|---|
| Build passed | 0 | Push proceeds |
| Build failed or timed out | 1 | Push blocked |
| Daemon not running, protocol error, checkout error | 0 | Push proceeds with a warning (fail open) |
| Branch deletion | 0 | Skipped |

Bypass the hook with `git push --no-verify`.

## Protocol

One request and one response per connection.

- **Request** (fixed size): protocol version, request ID, repo path, commit hash, build command, timeout.
- **Response** (fixed size): protocol version, request ID, status, exit code, duration, output length. The build output follows as `output_length` raw bytes.

Structs are sent as raw bytes, which assumes the client and daemon are built by the same compiler on the same architecture. A portable protocol would serialize field by field with explicit byte order.

## Design decisions

- **Local, single-user only.** The build command runs through `sh -c` as the invoking user, and the daemon trusts the client. Do not expose the socket to other users or a network.
- **Clean checkout.** Builds run on `git archive` output in a temp dir, so uncommitted changes never affect the result. The user's repo is only read.
- **Merged output.** stdout and stderr share one pipe so errors keep their order.
- **Timeouts kill the whole process group**, so build subprocesses don't survive.
- **Guardrail, not enforcement.** `--no-verify` bypasses the hook. CI remains the real gate.

## Known limitations

- No result cache: every push does a full build in a fresh directory.
- Submodules are not included in the checkout.
- Requires Linux.

## License

MIT