# README — ChatApplicationC++

A multi-client TCP chat server and CLI client written in C++11 using
Boost.Asio.

[![CI](https://github.com/Arvind826688/ChatApplicationC-/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Arvind826688/ChatApplicationC-/actions/workflows/ci.yml)
![C++](https://img.shields.io/badge/C%2B%2B-11-blue)
![License](https://img.shields.io/badge/license-MIT-green)

**Status:** Available — fixed, tested (integration suite over real TCP), and
continuously verified by CI (build + tests on every push). Licensed under MIT.

## Key Capabilities

- **TCP Server** (`server.cpp`): accepts concurrent client connections
  (default port `5208`, optional port argument) using
  `boost::asio::ip::tcp::acceptor` and one detached `std::thread` session per
  client; broadcasts each newline-delimited message to every other connected
  client.
- **Delivery guarantees**: clients are registered on connect and cleaned up on
  disconnect or failed write, so a dead connection can never break the
  broadcast; the sender does not receive its own messages back.
- **CLI Client** (`client.cpp`): connects to `127.0.0.1:5208` with a username
  argument, sending and receiving newline-delimited messages concurrently,
  with graceful handling of server disconnects and `quit` to exit.
- **CMake Build** (`CMakeLists.txt`): builds `chat_server`, `chat_client`, and
  the `chat_test` integration binary, linked against Boost (component or
  header-only fallback) and `Threads::Threads`.
- **Integration tests** (`test_chat.cpp` + `scripts/run_tests.sh`): boots the
  real server on an ephemeral port and asserts greeting delivery, no-echo,
  bidirectional reply, and server survival across client disconnects.

## Architecture

```mermaid
flowchart LR
    C1["chat_client 1 (send/recv threads)"] -->|TCP :5208| S["chat_server (Boost.Asio acceptor)"]
    C2["chat_client 2 (send/recv threads)"] -->|TCP :5208| S
    S --> Sessions["Detached session threads"]
    Sessions --> Reg["Connection registry (mutex-guarded)"]
    Reg --> B["Broadcast to all other clients"]
```

## Quick Start

### Prerequisites
- C++11 compiler, CMake 3.10+, Boost 1.70+ (`system`)

### Build & Run
```bash
cmake -S . -B build
cmake --build build
./build/chat_server            # default port 5208 (or: ./build/chat_server 6000)
# In another terminal:
./build/chat_client Alice
```

## Testing

```bash
cmake -S . -B build && cmake --build build
bash scripts/run_tests.sh      # boots the server and runs the integration suite
```

CI installs Boost, builds all three targets, and runs the integration suite on
every push and pull request — details in [spec-ci.md](spec-ci.md).

## Wire protocol (summary)

| Direction | Message |
|---|---|
| client → server | newline-terminated lines; first line conventionally `#new client: <name>` |
| server → clients | each accepted line, broadcast verbatim to every *other* client |
| client → server | `quit` (client-side: closes the socket and exits) |

Full semantics: [spec-data.md](spec-data.md); delivery guarantees:
[spec-engine.md](spec-engine.md).

## Project Documentation

| Document | Purpose |
|---|---|
| [plan.md](plan.md) | Objectives, scope, requirements, milestones |
| [roadmap.md](roadmap.md) | Future work, in scope |
| [changelog.md](changelog.md) | Version history (Keep a Changelog) |
| [spec-engine.md](spec-engine.md) | Server internals: registry, broadcast, sessions |
| [spec-backend.md](spec-backend.md) | Surfaces, wire protocol, build system |
| [spec-data.md](spec-data.md) | Protocol framing & state |
| [spec-ux.md](spec-ux.md) | CLI experience |
| [spec-delivery.md](spec-delivery.md) | Build, packaging, release process |
| [spec-ci.md](spec-ci.md) | CI pipeline design |
| [spec-errors.md](spec-errors.md) | Error handling model |
| [spec-i18n.md](spec-i18n.md) | Localization & encoding posture |
| [spec-visual.md](spec-visual.md) | Output & presentation standards |
| [spec-start.md](spec-start.md) | Getting-started guide |
| [security.md](security.md) | Threat model & hardening |
| [privacy-policy.md](privacy-policy.md) | Data handling & privacy |
| [terms-of-service.md](terms-of-service.md) | Usage terms |
| [research-log.md](research-log.md) | Research sources & findings |
| [glossary.md](glossary.md) | Terminology |
| [decisions.md](decisions.md) | Architecture decision records |
| [commits.md](commits.md) | Commit conventions & history |
| [play-listing.md](play-listing.md) | Hands-on scenarios |

## Tech Stack
- C++11, Boost.Asio, CMake, `std::thread`.

## License
MIT — see [LICENSE](LICENSE).
