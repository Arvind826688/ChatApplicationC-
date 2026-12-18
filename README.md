# ChatApplicationC++

A multi-client TCP chat server and CLI client written in C++11 using Boost.Asio.

[![CI](https://github.com/Arvind826688/ChatApplicationC-/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Arvind826688/ChatApplicationC-/actions/workflows/ci.yml)

**Status:** Available — fixed, tested (integration suite over real TCP), and
continuously verified by CI (build + tests on every push). Licensed under MIT.

## Key Capabilities

- **TCP Server** (`server.cpp`): accepts concurrent client connections (default
  port `5208`, optional port argument) using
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
  the `chat_test` integration binary, linked against `Boost::system` and
  `Threads::Threads`.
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
every push and pull request.

## Tech Stack
- C++11, Boost.Asio, CMake, `std::thread`.

## License
MIT — see [LICENSE](LICENSE).
