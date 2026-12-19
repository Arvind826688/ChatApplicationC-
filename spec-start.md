# Spec — Getting Started (spec-start)

Zero to a three-terminal chat, then zero to contributing.

## 1. Prerequisites

| Requirement | Version | Notes |
|---|---|---|
| Compiler | GCC/Clang with C++11 | CI uses Ubuntu g++ |
| CMake | 3.10+ | |
| Boost | 1.70+ (`system`) | component or headers-only both work (CMake fallback) |
| Threads | pthreads (Linux) | linked via `Threads::Threads` |

## 2. Build

```bash
git clone https://github.com/Arvind826688/ChatApplicationC-.git
cd ChatApplicationC--
cmake -S . -B build
cmake --build build
```

Artifacts: `build/chat_server`, `build/chat_client`, `build/chat_test`.

## 3. Run — three terminals

```bash
# terminal 1
./build/chat_server                 # "chat server listening on port 5208"
# terminal 2
./build/chat_client Alice           # "#new client: Alice" is sent on connect
# terminal 3
./build/chat_client Bob             # Alice sees "#new client: Bob"
```

Type in either client → the other receives `<name>: <message>`. Type `quit`
to exit that client. Everyone else keeps chatting when someone leaves.

Variant ports: `./build/chat_server 6000` then
`./build/chat_client Alice` (client is hardcoded to 5208 — same-host demos
use the default; the port argument exists for tests and side-by-side runs).

## 4. Run the tests

```bash
cmake -S . -B build && cmake --build build
bash scripts/run_tests.sh
```

What happens: the script boots `chat_server` on port 52080 (logging to
`server.log`), runs `chat_test`, and kills the server on exit. The test
asserts, over real TCP:

1. Bob's greeting reaches Alice,
2. Alice's reply reaches Bob,
3. Bob never receives his own message (no echo),
4. After Alice disconnects, the server still accepts Carol and delivers Bob's
   next message to her.

CI runs the identical steps plus a CMake build on every push
([spec-ci.md](spec-ci.md)).

## 5. Troubleshooting

| Symptom | Cause | Fix |
|---|---|---|
| `Address already in use` | previous server still bound (SO_REUSEADDR makes restarts quick; a live process still holds it) | stop the old process or use another port |
| Client exits immediately with "Send failed" | server not running | start `chat_server` first |
| "Disconnected from server." | the server died or closed your socket | restart the server; reconnect |
| `invalid port: …` | port arg not numeric/out of range | pass 1–65535 |
| Boost not found in cmake | dev headers missing | `sudo apt-get install libboost-all-dev libboost-system-dev` (what CI does) |
| `Boost::system` config error in cmake | Boost ≥1.90 split packaging | handled automatically — CMake falls back to header-only (`Boost::headers`) |
| Threads not linking (`pthread_create` undefined) | platform without pthread | `Threads::Threads` is linked; ensure a POSIX environment (Windows/MSVC untested — [spec-delivery.md](spec-delivery.md) §4) |

## 6. Contributor quick-path

1. Read [plan.md](plan.md) §2 (scope: blocking/thread-per-connection is the
   subject) and [decisions.md](decisions.md) (ADR-CHAT-1).
2. `bash scripts/run_tests.sh` green before and after your change.
3. Follow [commits.md](commits.md); protocol/behavior changes need a matching
   assertion in `test_chat.cpp`.
4. Architectural proposals (async rewrite, TLS) are plan revisions — record
   an ADR first.
