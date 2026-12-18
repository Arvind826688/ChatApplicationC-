#include <boost/asio.hpp>
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_set>
#include <vector>

#define SERVER_PORT 5208

using boost::asio::ip::tcp;

namespace {

// Registry of live client connections, guarded by mtx. Each entry points
// at the tcp::socket owned by its session thread's stack frame; entries
// are removed when the session ends, so pointers never outlive the
// socket objects they reference.
std::unordered_set<tcp::socket*> connections;
std::mutex mtx;

// Broadcast a newline-terminated message to every connected client
// except the sender. Clients whose write fails are dropped from the
// registry so one dead connection cannot break the whole broadcast.
void broadcast(const std::string& message, tcp::socket* sender) {
    std::lock_guard<std::mutex> lock(mtx);
    std::vector<tcp::socket*> dead;
    for (tcp::socket* client : connections) {
        if (client == sender) {
            continue;  // never echo back to the sender
        }
        try {
            boost::asio::write(*client, boost::asio::buffer(message));
        } catch (std::exception&) {
            dead.push_back(client);
        }
    }
    for (tcp::socket* client : dead) {
        connections.erase(client);
    }
}

void session(tcp::socket sock) {
    tcp::socket* sockPtr = &sock;
    std::size_t online = 0;
    {
        std::lock_guard<std::mutex> lock(mtx);
        connections.insert(sockPtr);
        online = connections.size();
    }
    std::cout << "client connected (" << online << " online)" << std::endl;

    try {
        boost::asio::streambuf buf;  // persists across reads (leftover bytes)
        while (true) {
            boost::asio::read_until(sock, buf, "\n");
            std::istream is(&buf);
            std::string line;
            std::getline(is, line);
            if (!is) {
                break;  // stream exhausted
            }

            // Line-oriented text protocol: strip embedded NUL bytes and
            // skip lines that become empty.
            line.erase(std::remove(line.begin(), line.end(), '\0'),
                       line.end());
            if (line.empty()) {
                continue;
            }

            std::cout << line << std::endl;
            broadcast(line + "\n", sockPtr);
        }
    } catch (std::exception& e) {
        std::cerr << "Exception in session: " << e.what() << std::endl;
    }

    {
        std::lock_guard<std::mutex> lock(mtx);
        connections.erase(sockPtr);
        online = connections.size();
    }
    std::cout << "client disconnected (" << online << " online)" << std::endl;
}

}  // namespace

int main(int argc, char* argv[]) {
    int port = SERVER_PORT;
    if (argc > 1) {
        port = std::atoi(argv[1]);
    }
    if (port <= 0 || port > 65535) {
        std::cerr << "invalid port: " << (argc > 1 ? argv[1] : "") << std::endl;
        return 1;
    }

    boost::asio::io_context io_context;

    // The acceptor constructor sets SO_REUSEADDR by default (reuse_addr
    // parameter defaults to true) and binds to the given endpoint.
    tcp::acceptor acceptor(
        io_context, tcp::endpoint(tcp::v4(), static_cast<unsigned short>(port)));

    std::cout << "chat server listening on port " << port << std::endl;

    while (true) {
        tcp::socket socket(io_context);
        acceptor.accept(socket);

        std::thread(session, std::move(socket)).detach();
    }

    return 0;
}
