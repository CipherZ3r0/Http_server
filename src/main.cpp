#include "http_server/config.hpp"
#include "http_server/net/socket.hpp"
#include "http_server/server.hpp"

#include <iostream>

// Entry point: initializes the server and continuously accepts clients.
int main() {

    // Create and start the listening socket.
    int server_fd =
        http_server::net::create_server_socket(
            "127.0.0.1",
            http_server::config::SERVER_PORT,
            http_server::config::LISTEN_BACKLOG
        );

    if (server_fd == -1) {
        return 1;
    }

    // Sequentially accept and handle incoming clients.
    while (true) {

        int client_fd = http_server::net::accept_client(server_fd);

        std::cout << "===== new request =====" << std::endl;

        if (client_fd == -1) {
            continue;
        }

        http_server::server::handle_client(client_fd);
    }

    return 0;
}