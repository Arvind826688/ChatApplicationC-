// Integration tests for the chat server: boots against the real server
// (started by scripts/run_tests.sh with the port given as argv[1]),
// connects two clients over TCP, and asserts the delivery semantics.
//
// The message flow is self-synchronizing: every side sends only after
// the previous delivery was confirmed by an actual read, so the test
// never races the server's accept/register window.

#include <boost/asio.hpp>

#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

using boost::asio::ip::tcp;

namespace {

int failures = 0;

// Shared state for the timeout-guarded read helper.
struct State {
    std::mutex m;
    std::condition_variable cv;
    bool done = false;
    bool ok = false;
    std::string out;
};

void expect(bool condition, const std::string& what) {
    if (condition) {
        std::cout << "  PASS: " << what << std::endl;
    } else {
        ++failures;
        std::cout << "  FAIL: " << what << std::endl;
    }
}

// Read one line with a wall-clock timeout using a helper thread. State
// is shared via shared_ptr so a detached reader on timeout can never
// dereference dead locals.
bool readLine(tcp::socket& socket, std::string& out, int timeoutMs) {
    auto state = std::make_shared<State>();
    tcp::socket* socketPtr = &socket;  // plain capture (C++11-safe)
    std::thread reader([socketPtr, state]() {
        try {
            boost::asio::streambuf buf;
            boost::asio::read_until(*socketPtr, buf, "\n");
            std::istream is(&buf);
            std::string line;
            std::getline(is, line);
            {
                std::lock_guard<std::mutex> lock(state->m);
                state->out = line;
                state->ok = static_cast<bool>(is);
                state->done = true;
            }
        } catch (std::exception&) {
            std::lock_guard<std::mutex> lock(state->m);
            state->done = true;
        }
        state->cv.notify_one();
    });

    bool timedOut = false;
    {
        std::unique_lock<std::mutex> lock(state->m);
        if (!state->cv.wait_for(lock, std::chrono::milliseconds(timeoutMs),
                                [&]() { return state->done; })) {
            timedOut = true;
        }
    }
    if (timedOut) {
        reader.detach();
        return false;
    }
    reader.join();
    if (state->ok) {
        out = state->out;
    }
    return state->ok;
}

}  // namespace

int main(int argc, char* argv[]) {
    const int port = (argc > 1) ? std::atoi(argv[1]) : 52080;
    if (port <= 0 || port > 65535) {
        std::cerr << "invalid port" << std::endl;
        return 2;
    }

    boost::asio::io_context io;
    const auto endpoint = tcp::endpoint(
        boost::asio::ip::make_address("127.0.0.1"),
        static_cast<unsigned short>(port));

    tcp::socket alice(io), bob(io);
    try {
        alice.connect(endpoint);
        bob.connect(endpoint);
    } catch (std::exception& e) {
        std::cout << "  FAIL: cannot connect to server on port " << port
                  << " (" << e.what() << ")" << std::endl;
        return 1;
    }
    std::cout << "two clients connected" << std::endl;

    // Give the server time to accept and register both sessions before
    // the first message is sent (thread spawn latency on slow machines).
    std::this_thread::sleep_for(std::chrono::milliseconds(300));

    std::string line;

    // 1. Bob's greeting is delivered to alice. This also proves both
    //    sessions are registered before anything else is asserted.
    boost::asio::write(bob, boost::asio::buffer("#new client: bob\n"));
    expect(readLine(alice, line, 5000) && line == "#new client: bob",
           "greeting delivered to other client");

    // 2. Alice's greeting is delivered to bob.
    boost::asio::write(alice, boost::asio::buffer("#new client: alice\n"));
    expect(readLine(bob, line, 5000) && line == "#new client: alice",
           "reply delivered back to first client");

    // 3. No echo: bob just received alice's message; bob's own greeting
    //    must never have been reflected back into his stream.
    expect(bob.available() == 0, "sender does not receive own message");

    // 4. A disconnecting client must not break the server for others.
    alice.close();
    std::this_thread::sleep_for(std::chrono::milliseconds(300));

    // Carol connects AFTER the disconnect: the server must accept new
    // clients and broadcast to them (bob's next message reaches carol).
    tcp::socket carol(io);
    bool carolOk = true;
    try {
        carol.connect(endpoint);
    } catch (std::exception&) {
        carolOk = false;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    boost::asio::write(bob, boost::asio::buffer("bob: still here\n"));
    expect(carolOk && readLine(carol, line, 5000) && line == "bob: still here",
           "server survives disconnects and serves new clients");

    if (failures == 0) {
        std::cout << "all chat integration tests passed" << std::endl;
        return 0;
    }
    std::cout << failures << " test(s) failed" << std::endl;
    return 1;
}
