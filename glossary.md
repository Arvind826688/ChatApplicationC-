# Glossary

Terms as used in this project's documentation.

## Networking

**Blocking I/O** — calls (`accept`, `read_until`, `write`) don't return until
complete; the model this project teaches.

**Thread-per-connection** — one detached `std::thread` per accepted client;
the concurrency pattern ([spec-engine.md](spec-engine.md) §2).

**Accept loop** — the server's `while (true) accept(...)` main loop.

**Session** — one client's connection handled by one thread: register →
read lines → broadcast → unregister.

**C10K** — the ~10,000-connections ceiling of thread-per-connection designs
(stack memory, scheduler load); documented as this model's boundary
([spec-engine.md](spec-engine.md) §5).

**SO_REUSEADDR** — socket option allowing rebinding to a recently-closed
port; set by Boost's acceptor constructor by default (`reuse_addr=true`).

**`io_context`** — Boost.Asio's I/O execution context (the modern name;
`io_service` was removed in Boost 1.90).

**`make_address`** — Boost.Asio's modern IP-address parser (replacing the
removed `address::from_string`).

**`read_until`** — reads into a streambuf until a delimiter (`"\n"`) arrives;
may deliver more than one line per call.

**streambuf persistence** — the buffer must outlive a single read so leftover
bytes (partial/extra lines) aren't lost — the framing-bug fix.

## Chat semantics

**Registry** — `unordered_set<tcp::socket*>` of live client sockets,
mutex-guarded; entries point at session-stack sockets and never outlive them.

**No-echo** — broadcasts exclude the sender's socket (asserted by test 3).

**Dead-peer drop** — failed writes remove the peer from the registry inside
the same locked pass (a dead client can't stall the room).

**Broadcast** — fan-out of one client's line to every *other* connected
client.

**Greeting** — the client's first line, `#new client: <name>` (a convention;
server-side enforcement is roadmap §1).

**Online count** — registry size, read inside the critical section.

**Line framing** — `\n`-delimited; NUL bytes stripped; empty lines skipped.

**`quit`** — client-side command: close socket, exit 0 (not broadcast).

## Concurrency

**Detached thread** — a `std::thread` never joined; its lifetime must end
within its own function (the registry contract makes this safe).

**Critical section** — the mutex-guarded spans: insert+count, broadcast
fan-out, erase+count.

**`shared_ptr` read helper** — the test's timeout-guarded read: state on the
heap so a detached timed-out reader can't dangle ([spec-ci.md](spec-ci.md) §3).

**C10K** — see above.

## Build

**Boost component vs headers-only** — `find_package(Boost COMPONENTS system)`
→ `Boost::system`; fallback to `Boost::headers` when the split-packaging
config is absent (Boost ≥1.69 makes system header-only).

**`Threads::Threads`** — CMake's pthreads target (required for `std::thread`
on Linux; its absence was a real build failure).

**`-MMD`-free** — CMake handles dependency tracking (unlike a Makefile).

**ADR** — architecture decision record ([decisions.md](decisions.md)).
