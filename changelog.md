# Changelog

All notable changes to this project are documented in this file.
The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.1.0] — 2026-12-18

### Fixed
- **Broadcast never worked** — the original server declared a `clients` map
  but never registered connections, so the broadcast loop iterated an empty
  map and *no client ever received anyone's message*. Clients are now
  registered on connect (pointer into the session thread's socket), and
  removed on disconnect.
- **Dead clients aborted broadcasts** — a failed write to one peer raised out
  of the loop and killed delivery for everyone. Writes are now try/caught per
  peer; failures drop that peer from the registry within the same locked
  pass.
- **No disconnect cleanup** — sessions now unregister themselves
  (mutex-guarded) and log the online count.
- **Sender echo** — broadcasts exclude the sender, so clients no longer see
  their own messages twice (client-side echo was the old behavior).
- **Client thread crashes on disconnect** — send/recv threads now catch
  exceptions (previously a server disconnect during `write` would hit an
  uncaught exception → `std::terminate`).
- **NUL-byte protocol artifacts** — raw streambuf iteration injected stray
  `^@` bytes into lines (diagnosed from CI's `server.log`); lines are now
  extracted via `istream`/`getline` and NUL-stripped; empty lines are skipped.
- **CMake missing `-pthread`** — `std::thread` on Linux needs the threads
  package; `Threads::Threads` is now linked into all targets.

### Added
- **Port argument** — `chat_server [port]` (default 5208 preserved);
  invalid ports rejected with a message.
- **Online-count logging** — "client connected (N online)" /
  "client disconnected (N online)" with counts read inside the critical
  section.
- **Integration test suite** — `test_chat.cpp` (4 assertions over real TCP:
  cross-client delivery, reply back, no-echo, disconnect survival + new-client
  service) with a timeout-guarded read helper (shared_ptr state, C++11-safe
  captures); `scripts/run_tests.sh` boots the server on port 52080 and runs
  it; `chat_test` CMake target.
- **CI workflow** — Boost install (`libboost-all-dev libboost-system-dev`),
  toolchain versions, cmake configure/build, integration run with
  `server.log` printed on failure. Green in run
  [50323991777](https://github.com/Arvind826688/ChatApplicationC-/actions/runs/50323991777).
- **LICENSE** (MIT), `.gitignore`, README rewrite (delivery guarantees,
  architecture diagram, testing section), documentation system (22 files).

### Changed
- **Boost modernization** — `boost::asio::io_service` → `io_context` and
  `address::from_string` → `make_address` (both removed in Boost 1.90;
  available since 1.66, within the declared 1.70+ floor).
- **SO_REUSEADDR** — documented as the acceptor constructor's default
  (`reuse_addr=true`) rather than set post-construction.
- CMake: `CMAKE_CXX_STANDARD_REQUIRED`, Boost component → header-only
  fallback (split packaging on runners lacking `boost_system` config).

## [1.0.0] — 2026-12-18 (initial implementation)

### Added
- Blocking TCP chat server (accept loop + detached session threads) and CLI
  client with concurrent send/recv threads over Boost.Asio.
- CMake build for `chat_server` and `chat_client`.

[1.1.0]: https://github.com/Arvind826688/ChatApplicationC-/compare/v1.0.0...v1.1.0
[1.0.0]: https://github.com/Arvind826688/ChatApplicationC-/releases/tag/v1.0.0
