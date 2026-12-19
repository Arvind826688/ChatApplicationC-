# Spec — Backend Services & Interfaces (spec-backend)

Surfaces, build system, and process contracts.

## 1. Processes

| Binary | Args | Needs |
|---|---|---|
| `chat_server` | `[port]` (default 5208) | Boost (system or headers), pthreads |
| `chat_client` | `<Name>` (exactly one arg) | same |
| `chat_test` | `[port]` (default 52080) | a running server (provided by run_tests.sh) |

## 2. Server surface

| Behavior | Detail |
|---|---|
| Bind | `tcp::v4()` on the given port; SO_REUSEADDR set by the acceptor constructor's default `reuse_addr=true` |
| Accept loop | blocking, forever; one detached `std::thread` per client |
| Logging (stdout) | `chat server listening on port N`, `client connected (N online)`, echoed chat lines, `client disconnected (N online)` |
| Port validation | `atoi` → must be 1–65535, else stderr + exit 1 |
| Shutdown | none graceful — kill/Ctrl-C (roadmap §4) |

## 3. Client surface

| Behavior | Detail |
|---|---|
| Args | exactly one (`<Name>`), else usage + exit 1 |
| Connect | `127.0.0.1:5208` via `make_address` (hardcoded — roadmap candidate) |
| On connect | sends `#new client: <name>\n` |
| Send loop | `quit` → close + exit 0; otherwise `<name>: <line>\n` |
| Recv loop | print each line + flush; on exception → "\nDisconnected from server." + exit 0 |
| Failure paths | connect errors caught → exit 1; send errors → "Send failed" + exit 1 |

## 4. Wire protocol

See [spec-data.md](spec-data.md) §1 — newline-framed text, `quit` as the only
client-side command, no server-side identity enforcement yet.

## 5. Build system (CMake)

| Element | Detail |
|---|---|
| Standard | C++11, `CMAKE_CXX_STANDARD_REQUIRED ON` |
| Threads | `find_package(Threads REQUIRED)` → `Threads::Threads` (the missing `-pthread` was a real build failure class) |
| Boost | `find_package(Boost 1.70 QUIET COMPONENTS system)` → `Boost::system`; **fallback**: plain `find_package(Boost 1.70 REQUIRED)` → `Boost::headers` (header-only usage — valid since Boost 1.69) |
| Targets | `chat_server`, `chat_client`, `chat_test` — all three link Boost + Threads |

The fallback exists because Boost ≥1.90's split packaging on some runners
lacks the `boost_system` component config while the library remains
header-only — the CMake message states which path was taken
([research-log.md](research-log.md) R3).

## 6. Integration harness (`scripts/run_tests.sh`)

```bash
cd "$(dirname "$0")/.."          # repo root (script lives in scripts/)
SERVER=./build/chat_server; TEST=./build/chat_test; PORT=52080
[ -x both ] || exit 1 with guidance
"$SERVER" $PORT >server.log 2>&1 &   # background, logs captured
trap 'kill …' EXIT                    # always reap
sleep 0.5                             # acceptor settle
"$TEST" $PORT                         # assertions run against the live server
```

- `set -euo pipefail`; artifacts-missing guard names the exact cmake command.
- `server.log` is preserved for CI to print on failure — the diagnostic
  channel that found the NUL-byte bug ([spec-ci.md](spec-ci.md) §2).

## 7. Configuration surface

| Knob | Where | Default |
|---|---|---|
| Port | server argv[1] | 5208 |
| Bind address | constant (`v4()`, all interfaces) | roadmap: add argument |
| Client target | constants `IP_ADDRESS`/`SERVER_PORT` in client.cpp | 127.0.0.1:5208 |
| Message cap | none yet | roadmap §2 |

No env vars, no config files — argv and constants only
([decisions.md](decisions.md) ADR-CHAT-3).

## 8. Observability

- Server stdout is the operational log (connections, counts, echoed lines).
- `server.log` in test runs doubles as the failure-diagnosis record.
- No metrics/health endpoints — the process either binds or exits 1
  (the port-argument guard doubles as the startup check).
