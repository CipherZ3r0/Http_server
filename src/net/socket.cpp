#include "http_server/net/socket.hpp"

#include <arpa/inet.h>
#include <cstdio>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

namespace http_server::net {

// Creates, configures, binds, and starts listening on the server socket.
int create_server_socket(const std::string& ip_address,
                         std::uint16_t port,
                         int backlog) {

    std::cout << "Creating socket..." << std::endl;

    // Create an IPv4 TCP socket.
    int server_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (server_fd < 0) {
        std::perror("socket");
        return -1;
    }

    // Configure the server's IPv4 address and port.
    sockaddr_in server_address{};
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(port);

    // Convert the human-readable IP address into network format.
    int ip_conversion_result =
        inet_pton(AF_INET, ip_address.c_str(), &server_address.sin_addr);

    if (ip_conversion_result != 1) {
        if (ip_conversion_result == 0) {
            std::cerr << "Invalid IP address: " << ip_address << std::endl;
        } else {
            perror("inet_pton");
        }

        close(server_fd);
        return -1;
    }

    // Associate the socket with the configured IP address and port.
    int bind_result =
        bind(server_fd,
             reinterpret_cast<const sockaddr*>(&server_address),
             sizeof(server_address));

    if (bind_result == -1) {
        std::perror("bind");
        close(server_fd);
        return -1;
    }

    std::cout << "Socket bound to: "
              << ip_address << ":" << port << std::endl;

    // Mark the socket as passive so it can accept incoming connections.
    int listen_result = listen(server_fd, backlog);

    if (listen_result == -1) {
        std::perror("listen");
        close(server_fd);
        return -1;
    }

    std::cout << "Server listening on: "
              << ip_address << ":" << port << std::endl;

    return server_fd;
}

// Accepts an incoming client connection and retrieves its address.
int accept_client(int server_fd) {

    sockaddr_in client_address{};
    socklen_t client_address_length = sizeof(client_address);

    int client_fd =
        accept(server_fd,
               reinterpret_cast<sockaddr*>(&client_address),
               &client_address_length);

    if (client_fd == -1) {
        std::perror("accept");
        return -1;
    }

    // Convert the client's IP address into a readable string.
    char client_ip[INET_ADDRSTRLEN]{};

    if (inet_ntop(AF_INET, &client_address.sin_addr,
                  client_ip, sizeof(client_ip)) != nullptr) {

        std::cout << "Client connected\n"
                  << "  IP:   " << client_ip << "\n"
                  << "  Port: " << ntohs(client_address.sin_port)
                  << std::endl;
    }

    return client_fd;
}

}