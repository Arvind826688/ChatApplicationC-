# ChatApplicationC++

A multi-client TCP chat server and CLI client prototype written in C++11 using Boost.Asio.

**Status:** Prototype (early-stage TCP server and client implementation)

## Key Capabilities

- **TCP Server** (`server.cpp`): Accepts concurrent client connections on port `5208` using `boost::asio::ip::tcp::acceptor` and detached `std::thread` sessions.
- **CLI Client** (`client.cpp`): Connects to `127.0.0.1:5208` with a username argument, sending and receiving newline-delimited messages concurrently.
- **CMake Build** (`CMakeLists.txt`): Builds `chat_server` and `chat_client` targets linked against `Boost::system`.

## Architecture

```mermaid
flowchart LR
    C1["chat_client 1 (send/recv threads)"] -->|TCP :5208| S["chat_server (Boost.Asio acceptor)"]
    C2["chat_client 2 (send/recv threads)"] -->|TCP :5208| S
    S --> Sessions["Detached session threads"]
```

## Quick Start

### Prerequisites
- C++11 compiler, CMake 3.10+, Boost 1.70+ (`system`)

### Build & Run
```bash
mkdir build && cd build
cmake ..
cmake --build .
./chat_server
# In another terminal:
./chat_client Alice
```

## Tech Stack
- C++11, Boost.Asio, CMake, `std::thread`.

## License
No license file is currently present in this repository.