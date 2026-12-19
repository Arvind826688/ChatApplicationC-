# Roadmap

Future work for **ChatApplicationC--**, strictly within the declared scope:
a multi-client TCP chat over blocking Boost.Asio with thread-per-connection.
Items close gaps within that scope; async rewrites, auth systems, and
persistence are plan revisions, not additions.

Legend: 🔎 researched (see [research-log.md](research-log.md)) · 🧪 test strategy known · 📄 spec exists

## Next (v1.2.0) — protocol & hardening

### 1. Server-side identity: make the greeting a contract 🧪📄
Clients already send `#new client: <name>` as a convention; the server treats
it as an ordinary line. Make it the protocol: **first line must be the
name**; the server prefixes every broadcast with it (`<name>: msg`), rejects
duplicate names (error line + close), and drops clients that never identify
(within N seconds).
- Tests: duplicate name refused; broadcasts carry the server-side prefix.
- Unlocks per-client targeting later without changing the wire shape.

### 2. Message size cap 🧪
`read_until("\n")` is bounded only by memory: a client streaming gigabytes
without a newline grows the streambuf indefinitely. Cap `buf.size()` (e.g.
64 KB → treat as protocol violation, close).
- Tests: oversized line → connection closed, server healthy.

### 3. Per-connection write timeout 🧪
A stalled receiver blocks `broadcast()` for everyone (sync writes). Add a
socket option/short deadline (e.g. 5 s) so a write to a stuck peer errors and
drops it instead of freezing the room.
- Tests: simulated stuck socket (no read) doesn't stall others beyond the
  timeout.
- The classic blocking-model limitation — documented as the pattern's cost
  ([spec-engine.md](spec-engine.md) §4).

### 4. Graceful server shutdown 🧪
Ctrl-C currently kills mid-write. Install a `SIGINT` handler (signal_set) →
close acceptor, notify sessions, join what's joinable, exit 0. Test asserts
clean exit code on SIGTERM.

## Later (v1.3.0) — operability

### 5. Listen-address argument 📄
`chat_server [port [bind_addr]]` — default stays `0.0.0.0` behavior for the
demo, but localhost-only becomes a flag ([security.md](security.md) §3).

### 6. Message-rate ceiling 🧪
Per-connection tokens (e.g. 60 lines/min) → excess closes the connection.
Protects the shared broadcast from a flooding peer.

### 7. Optional logging to file with timestamps 📄
Console lines gain a timestamp; `--log-file` writes the same stream — pure
presentation, no behavior change.

## Explicitly out of scope (do not add without a plan revision)

Async/io_context-per-core rewrite (the blocking pattern is the teaching
subject; C10K limits documented — [research-log.md](research-log.md) R2) ·
TLS · persistence/history · rooms/channels · authentication · Windows/MSVC
support · container images.

## Release checklist (every version)

1. CI green (Boost install, cmake build, integration tests) — [spec-ci.md](spec-ci.md)
2. [changelog.md](changelog.md) updated (Keep a Changelog)
3. Version noted in changelog; README status line refreshed
4. [commits.md](commits.md) convention respected; docs cross-links intact
