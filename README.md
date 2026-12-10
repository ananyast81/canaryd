# canaryd

> A roundabout way to solve the pre-push build problem, mainly to use Linux daemons.

`canaryd` is a small C daemon that builds your project before a `git push`. A `pre-push` hook sends the pushed commit to the daemon over a Unix domain socket. The daemon builds a clean checkout of that commit, captures the output, saves the logs and sends the result back. A failed build blocks the push.
 
## Table of Contents

1. [Overview](#overview)
2. [Architecture](#architecture)
3. [Setup](#setup)
4. [Configuration](#configuration)
5. [Hook behaviour](#hook-behavior)
6. [Protocol](#protocol)
7. [Design decisions](#design-decisions)
8. [Known limitations](#known-limitations)
9. [Demo output](#demo-output)
10. [License](#license)

## Overview

A plain `pre-push` shell script can already do this, and CI covers the rest. This project uses a persistent daemon to practice the systems programming involved:

- Daemonization (double fork, `setsid`, pidfile with `flock`)
- IPC over Unix domain sockets (`SOCK_STREAM`)
- A custom binary wire protocol with a variable-length output payload
- Handling partial `send()`/`recv()` on stream sockets
- Subprocess management: `fork`/`exec`, process groups, pipe capture with `poll()`, timeouts with `killpg`, `waitpid`
- Separate client and daemon binaries sharing one protocol layer

## Architecture

```mermaid
flowchart TD
    A[git push] --> B["pre-push hook (pushd-hook)"]
    B -- "request over Unix socket" --> C[canaryd daemon]
    subgraph D [canaryd]
        C --> E["checkout: git archive of the commit into a temp dir"]
        E --> F["build_runner: sh -c cmd, capture output, enforce timeout"]
        F --> G["protocol: frame the response"]
    end
    G -- "response + build output" --> H{Build passed?}
    H -- yes --> I["hook exits 0: push proceeds"]
    H -- no --> J["hook exits 1: push blocked"]
```

```
canaryd
├── assets                       // demo output
├── hook                         // client
│   └── pre_push.c
├── include                      // shared headers
│   ├── canaryd_common.h
│   ├── checkout.h
│   └── protocol.h
├── Makefile                     // writes separate binaries for server / client into build folder
├── README.md
└── src                          // daemon (server)
    ├── build_runner.c / .h
    ├── checkout.c
    ├── daemonize.c / .h
    ├── main.c
    ├── protocol.c
    └── socket_server.c / .h

```

## Setup

**1. Build and start the daemon**

```bash
make
./build/canaryd        # foreground, output printed to the terminal (good for troubleshooting)
./build/canaryd -d     # background daemon
```

| Option | Description |
|---|---|
| `-d`, `--daemon` | Detach from the terminal and run in the background |

Stop a background daemon with `pkill canaryd`. Daemon mode discards stdout and stderr, so troubleshoot in foreground mode.\
Alternatively. find its PID, then terminate it:\
```bash
ps aux | grep canaryd
kill <PID>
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

**Build Logs File**\
The logs are saved into a file `build.log` at `<your-repo>/.git/canary/build.log`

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

- No result cache: Every push triggers a fresh build in a new directory, requiring the entire build process to run from scratch and consume local machine resources.
- Submodules are not included in the checkout.
- Requires Linux.

## Demo output
**Server side (canaryd terminal):**\
<img src="assets/demo1_canaryd.png" alt="canaryd server side terminal" width="600">

**Client side:**\
<img src="assets/demo1_canarytest.png" alt="canaryd client side terminal" width="600">


## License

MIT