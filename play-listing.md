# Play Listing — Hands-on Scenarios

Guided, self-verifying scenarios for ChatApplicationC--. Each play: goal,
steps, expected outcome, and the test that automates the same behavior.

## Play 1 — Three terminals, one room (the core demo)

- **Goal:** watch broadcast work live.
- **Steps:**
  ```bash
  cmake -S . -B build && cmake --build build
  ./build/chat_server &
  ./build/chat_client Alice &
  ./build/chat_client Bob &
  ```
  Type `hello from Alice` in Alice's terminal.
- **Expected:** Bob's terminal shows `Alice: hello from Alice`; the server
  console logs both connections with online counts and the echoed line.
- **Automated by:** `test_chat.cpp` assertions 1–2.

## Play 2 — No echo

- **Goal:** verify the sender never hears itself.
- **Steps:** same setup; type several lines in Alice's terminal.
- **Expected:** Alice's terminal shows only lines from *others*; her own
  lines appear only on Bob's side (and the server console).
- **Automated by:** assertion 3 (`bob.available() == 0`).

## Play 3 — Disconnect survival

- **Goal:** one leaving client doesn't break the room.
- **Steps:** three clients (Alice, Bob, Carol) → quit Alice → Bob types.
- **Expected:** Bob's send succeeds; Carol receives it; server logs
  "client disconnected (N online)" and continues.
- **Automated by:** assertion 4 (carol receives after alice closes).

## Play 4 — Dead-peer drop

- **Goal:** the underlying mechanism of Play 3.
- **Steps:** connect two clients; kill one client's process with SIGKILL (no
  graceful quit); type from the survivor.
- **Expected:** the survivor's broadcast completes (the dead peer's write
  fails and it's dropped in the same pass); the server's next log shows the
  reduced count.
- **Mechanics:** `broadcast()`'s dead-list ([spec-engine.md](spec-engine.md) §3).

## Play 5 — Port argument

- **Goal:** run a second isolated server.
- **Steps:** `./build/chat_server 6000` → try `./build/chat_server abc`.
- **Expected:** the second server binds 6000 ("chat server listening on port
  6000"); the invalid one prints `invalid port: abc` and exits 1.
- **Mechanics:** argv guard ([spec-backend.md](spec-backend.md) §2).

## Play 6 — Client resilience

- **Goal:** the client's failure contract.
- **Steps:** start a client with no server → observe; start server, connect,
  kill the server → observe.
- **Expected:** first case: `Exception: Connection refused` + exit 1; second:
  `Send failed: …` + exit 1 (or `Disconnected from server.` + exit 0 if the
  recv thread catches it first — whichever thread hits the error ends the
  process).
- **Contract:** [spec-errors.md](spec-errors.md) §4.

## Play 7 — Protocol hygiene (NUL bytes)

- **Goal:** see why the istream/getline fix exists.
- **Steps:** run the server with logging; connect a raw client:
  `printf 'a\0b\n' | nc localhost 5208` from another terminal.
- **Expected:** the server console shows `ab` (NUL stripped) — pre-fix, the
  log showed `^@ab` artifacts (visible in CI's server.log).
- **History:** [commits.md](commits.md) §3 (run 50322731002 diagnosis).

## Play 8 — Full integration suite

- **Goal:** one command proves the delivery contract.
- **Steps:**
  ```bash
  cmake -S . -B build && cmake --build build
  bash scripts/run_tests.sh
  ```
- **Expected:**
  ```
  two clients connected
    PASS: greeting delivered to other client
    PASS: reply delivered back to first client
    PASS: sender does not receive own message
    PASS: server survives disconnects and serves new clients
  all chat integration tests passed
  ```
- **CI parity:** identical steps in the workflow ([spec-ci.md](spec-ci.md) §1).

## Play 9 — Boost fallback visibility

- **Goal:** see which Boost linkage CMake picked.
- **Steps:** `cmake -S . -B build` and read the `-- Boost …` STATUS line.
- **Expected:** either "Boost system component found - linking Boost::system"
  or "Boost system component not found - using header-only Boost" — both are
  supported builds ([decisions.md](decisions.md) ADR-CHAT-6 history).

## Play 10 — Contributor onboarding path

- **Goal:** clone → green → first change.
- **Steps:**
  1. Plays 1–5. 2. `bash scripts/run_tests.sh` green.
  3. Read [plan.md](plan.md) §2 (blocking/thread-per-connection is the
     subject) + [decisions.md](decisions.md) (ADR-CHAT-1 before proposing
     async).
  4. Take a [roadmap.md](roadmap.md) item (identity, size cap, write
     timeout); behavior changes need a matching assertion in the same change
     ([commits.md](commits.md)).
- **Exit:** CI green on your branch ([spec-ci.md](spec-ci.md)).
