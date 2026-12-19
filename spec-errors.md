# Spec — Errors (spec-errors)

Error-handling model across server, client, and the test harness.

## 1. Error taxonomy

| Layer | Kind | Mechanism |
|---|---|---|
| Server startup | invalid port arg | stderr + exit 1 before binding |
| Server runtime | per-session I/O errors | caught in `session` → unregister + log + thread ends |
| Server broadcast | write failure to one peer | peer dropped, broadcast continues |
| Server lifecycle | process killed | abrupt (documented; graceful shutdown on roadmap) |
| Client startup | connect refused | caught → "Exception: …" + exit 1 |
| Client send | write after server death | "Send failed: …" + exit 1 |
| Client recv | server closed connection | "Disconnected from server." + exit 0 |
| Client usage | wrong argc | usage line + exit 1 |

## 2. Failure-handling invariants

| Invariant | Enforced by |
|---|---|
| One dead peer never blocks/stops the broadcast | try/catch per write + dead-list drop inside the locked pass |
| A crashed session never leaks its registry entry | unregister in the post-catch block (all exit paths flow through it) |
| Registry pointers are never stale | session owns the socket on its stack; unregister happens before the frame dies |
| Online counts are truthful | size read inside the critical section (both insert and erase paths) |
| Client never dies from an unhandled exception | every thread body and `main` wrapped in try/catch (the original `std::terminate` class of bug) |
| Malformed lines never broadcast garbage | NUL-strip + empty-line skip |

## 3. Silent-ignore contract (server protocol)

| Case | Handling |
|---|---|
| Line with NUL bytes | NULs stripped; remainder broadcast |
| Line empty after stripping | skipped |
| Partial line (no `\n` yet) | held in the streambuf until completed |
| Multi-line segments | each line extracted and broadcast separately |

## 4. Client error UX contract

| Event | Output | Exit |
|---|---|---|
| Connect refused | `Exception: Connection refused` (from boost) | 1 |
| Send to dead server | `Send failed: <what>` | 1 |
| Recv interrupted | `\nDisconnected from server.` | 0 |
| User quits | (silent socket close) | 0 |
| Bad usage | `Usage: ./chat_client <Name>` | 1 |

Recv-exit-0 is deliberate: the server going away is not the *client's*
failure; supervisors treat 0 as clean.

## 5. Test-harness error handling

| Case | Handling |
|---|---|
| Connect to server fails | `FAIL: cannot connect to server on port N` + exit 1 |
| Read timeout (5 s) | detached reader (shared_ptr state — no dangling), assertion fails cleanly |
| Missing build artifacts | script exits 1 naming the cmake command |
| Server dies mid-test | reads fail with exceptions → assertions fail; `server.log` (printed by CI) shows why |

## 6. Known error-handling gaps (documented, roadmap)

| Gap | Path |
|---|---|
| Unbounded line length (memory growth) | roadmap §2 |
| Stalled peer can stall broadcast (sync writes, no timeout) | roadmap §3 |
| No graceful shutdown (in-flight writes cut by SIGINT) | roadmap §4 |
| Broadcast blocked while the mutex is held by a slow write | same as §3 — inherent to the blocking model; async rewrite is out of scope (ADR-CHAT-1) |

## 7. Message change policy

Server/client log lines and the test's PASS/FAIL labels are the observable
contract; behavior-asserting tests pin the load-bearing ones. Wording changes
ride with their asserting tests in the same commit ([commits.md](commits.md)
§4).
