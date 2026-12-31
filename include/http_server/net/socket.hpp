#pragma once

#include <cstdint>
#include <string>

namespace http_server::net {

// Creates, configures, binds, and starts listening on the server socket.
int create_server_socket(const std::string& ip_address,
                         std::uint16_t port,
                         int backlog);

// Accepts an incoming client connection and retrieves its address.
int accept_client(int server_fd);

}