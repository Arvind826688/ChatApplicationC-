# Spec — Engine (spec-engine)

Server internals: the registry, broadcast, sessions, and the concurrency
model — with the failure modes that shaped each rule.

## 1. Components

| Piece | File | Role |
|---|---|---|
| Accept loop | `server.cpp::main` | blocking `acceptor.accept()` → spawn detached session |
| Session | `server.cpp::session` | register → read lines → broadcast → unregister |
| Registry | `connections` + `mtx` | the only shared state |
| Broadcast | `broadcast()` | fan-out to others, drop dead peers |
| Client | `client.cpp` | connect, greeting, send/recv threads |

## 2. Concurrency model

**Blocking I/O, thread-per-connection.** Each session owns its socket on its
own stack; the only shared state is the registry, guarded by one mutex.
Detached threads: a session's lifetime ends inside `session()` (unregister
before return), so no joins are needed and no pointer outlives its owner.

```mermaid
flowchart TD
    A[accept returns socket] --> B[spawn detached session]
    B --> C[lock, insert ptr, read count]
    C --> D[read_until loop on own stack]
    D --> E[broadcast: lock, write to others, drop failures]
    D --> F[exception/close: unregister, log count]
```

Critical sections are minimal: insert+count, broadcast fan-out, erase+count.
Online-count logging reads the size **inside** the lock (the v1.1.0 review
fix — reading it outside would race with concurrent join/leave).

## 3. Broadcast semantics

```
broadcast(message, sender):
    lock
    for peer in connections:
        if peer == sender: skip          # no echo
        try write(peer) → ok
        catch → dead.push_back(peer)     # don't abort the loop
    for peer in dead: erase              # same locked pass
```

Design points:
- **No echo** — the sender's own line never returns to it (assertion 3).
- **Failures don't propagate** — a dead peer is a registry update, not an
  error; the broadcast completes for everyone healthy (assertion 4's
  precondition).
- **Synchronous writes inside the lock** — the honest cost of the blocking
  model: a slow/stalled peer delays the whole room (bounded by TCP
  timeouts). The per-connection write timeout on the roadmap addresses the
  pathological case; the model itself is the subject, not a bug
  ([decisions.md](decisions.md) ADR-CHAT-1, [research-log.md](research-log.md) R2).

## 4. Failure modes that shaped the code

| Failure | Handling | Introduced |
|---|---|---|
| Peer disconnected between accept and first broadcast | write throws → dropped from registry | v1.1.0 |
| Session thread crashes mid-line | catch-all in `session` → unregister before return | v1.1.0 |
| NUL bytes / multi-line segments in streambuf | hoisted buffer + `getline` + NUL strip | v1.1.0 (CI `server.log` diagnosis) |
| Server killed while threads run | process death — accepted (no graceful shutdown yet; roadmap §4) | documented |
| Client-side write after server death | exception caught → "Send failed" + exit 1 | v1.1.0 |
| Server closes while recv blocks | exception caught → "Disconnected from server." + exit 0 | v1.1.0 |

## 5. Complexity

| Path | Cost |
|---|---|
| accept + spawn | O(1) |
| broadcast | O(clients) writes, serialized by the mutex |
| delivery latency | bound by the slowest peer's write (blocking model) |

Thread-per-connection scales to hundreds of clients comfortably and degrades
past ~10k (the classic C10K boundary — [research-log.md](research-log.md) R2).
That ceiling is the *point* of the exercise: see the pattern, see its limit.

## 6. Extension seams (within scope)

- **Identity**: the greeting line is already first-on-connection — server-side
  enforcement plugs in at `session()`'s first read ([roadmap.md](roadmap.md) §1).
- **Size cap**: a check on `buf.size()` after `read_until` ([roadmap.md](roadmap.md) §2).
- **Shutdown**: a `boost::asio::signal_set` on `io_context` integrates with
  the accept loop via a second thread or async accept — the one place the
  blocking model needs care ([roadmap.md](roadmap.md) §4).
