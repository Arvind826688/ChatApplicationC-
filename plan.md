# ChatApp — Project Plan

**ChatApplicationC--** — a multi-client TCP chat server and CLI client built
in C++11 with Boost.Asio.

> Status: **Implemented & verified** — integration suite (4 assertions over
> real TCP) green in CI (build + tests + server.log diagnostics). See
> [roadmap.md](roadmap.md) for future work and [decisions.md](decisions.md)
> for reasoning.

---

## 1. Objectives

1. **Demonstrate the canonical blocking-networking pattern** — accept loop +
   thread-per-connection + mutex-guarded shared registry — in readable C++11.
2. **Make the chat semantics correct**: every client receives every other
   client's message; the sender doesn't hear itself; one dead connection can
   never stall or crash the broadcast.
3. **Prove behavior with tests, not claims**: an integration binary drives
   the real server over real TCP and asserts delivery, no-echo, and
   disconnect survival.

## 2. Scope

### In scope
- Server: blocking accept loop, detached session threads, pointer-registry
  with mutex, no-echo broadcast with dead-client drop, NUL-strip + empty-line
  protocol hygiene, optional port argument, SO_REUSEADDR, online-count
  logging.
- Client: connect to `127.0.0.1:5208`, greeting message, concurrent
  send/recv threads, `quit` command, graceful disconnect handling.
- Integration tests (`test_chat.cpp` + `scripts/run_tests.sh`) and a CMake
  build with a Boost component/header-only fallback.

### Out of scope (explicitly)
- **Authentication, nicknames enforcement, private messages, rooms/channels**
  — it's one global broadcast room by design.
- **Async/io_context-per-core architectures** — blocking threads *is* the
  lesson ([decisions.md](decisions.md) ADR-CHAT-1); the C10K ceiling is
  documented, not fought.
- **TLS, message history/persistence, rate limiting, max message size caps**
  (NUL-strip and newline framing are the only protocol hygiene).
- **Windows support** — CI is Linux/g++; POSIX threading assumptions.

## 3. Functional requirements (as implemented)

| # | Requirement | Status | Verified by |
|---|---|---|---|
| FR-1 | Server accepts multiple concurrent clients (thread per session) | Implemented | CI build; test connects 3 clients |
| FR-2 | A client's message is delivered to all *other* clients | Implemented | `test_chat.cpp` assertions 1–2 |
| FR-3 | The sender never receives its own message back | Implemented | assertion 3 (`bob.available() == 0`) |
| FR-4 | A disconnecting client doesn't break others; new clients are served | Implemented | assertion 4 (carol receives after alice dies) |
| FR-5 | Dead clients are dropped from broadcast on write failure | Implemented | `broadcast()`'s dead-list logic (underpins assertion 4) |
| FR-6 | NUL bytes stripped from lines; empty lines skipped | Implemented | added after CI diagnosis (server.log showed `^@` artifacts); covered by the same assertions passing |
| FR-7 | Port configurable via argv (default 5208); invalid port rejected | Implemented | `main()` guard; run_tests.sh uses 52080 |
| FR-8 | Client sends a greeting on connect; `quit` closes cleanly | Implemented | client code; greeting asserted in test 1 |
| FR-9 | Client survives server-side disconnects (recv thread exits gracefully) | Implemented | `recv_msg` catch → exit 0 |
| FR-10 | Leftover streambuf bytes persist across reads (no frame splitting bugs) | Implemented | buf hoisted outside read loop; NUL artifact fix |

## 4. Non-functional requirements

| # | Requirement | Approach |
|---|---|---|
| NFR-1 | Readable C++11 | three source files, no frameworks, comments explain *why* (registry lifetime, NUL strip) |
| NFR-2 | Correct concurrency | one mutex; online-count reads inside the critical section; detached threads with no shared stack data |
| NFR-3 | Deterministic-enough tests | self-synchronizing message flow (each send awaits the previous delivery), grace periods for thread-spawn latency, timeout-guarded reads with shared_ptr state |
| NFR-4 | Buildable on modern Boost | CMake fallback: `Boost::system` component → header-only `Boost::headers`; `io_context`/`make_address` (post-1.89 API) |
| NFR-5 | CI-verified | Boost install, cmake build, integration run with server.log diagnostics |

## 5. Architecture at a glance

```mermaid
flowchart LR
    C1["chat_client 1 (send/recv threads)"] -->|TCP :5208| S["chat_server accept loop"]
    C2["chat_client 2"] -->|TCP :5208| S
    S --> T1["session thread (detached)"]
    S --> T2["session thread"]
    T1 & T2 --> Reg["connections registry (mutex)"]
    Reg --> B["broadcast to others"]
```

Details: [spec-engine.md](spec-engine.md) (server internals), [spec-backend.md](spec-backend.md)
(wire & build), [spec-data.md](spec-data.md) (protocol & state).

## 6. Milestones

| Milestone | Status |
|---|---|
| M1 — Original server/client (broadcast never worked: registry never populated) | Done→replaced |
| M2 — Fixed server: registration, no-echo, dead-drop, cleanup, port arg | Done (v1.1.0) |
| M3 — Boost modernization: `io_context`, `make_address` (1.90 deprecations) | Done (v1.1.0) |
| M4 — NUL-byte protocol hygiene via istream/getline | Done (v1.1.0) |
| M5 — Integration test suite + CMake test target + run_tests.sh | Done (v1.1.0) |
| M6 — CI with Boost, build, tests, server.log diagnostics | Done (v1.1.0) |
| M7 — Client identity protocol (names enforced server-side) | Planned — [roadmap.md](roadmap.md) |
| M8 — Configurable message size cap + per-connection write timeout | Planned — [roadmap.md](roadmap.md) |

## 7. Risks & mitigations

| Risk | Mitigation |
|---|---|
| Detached threads + shared registry → lifetime bugs | registry holds *pointers to session-stack sockets*; entries removed before the socket dies (session function owns the lifetime end) |
| Broadcast stalls on one dead peer | write failures collected and dropped *within* the same locked pass |
| CI flakiness (thread spawn latency, ordering) | 300 ms registration grace, self-synchronizing test flow, timeout-guarded reads with shared_ptr state |
| Boost API churn (io_service removal in 1.90) | modern APIs (`io_context`, `make_address`) — within the declared Boost 1.70+ floor |
| Test-blindness on runtime failures | CI prints `server.log` on failure — this diagnosed the NUL-byte bug |
