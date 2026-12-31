#include "http_server/http/response.hpp"

#include <cstdio>
#include <iostream>
#include <sys/socket.h>

namespace http_server::http {

// Constructs a complete HTTP response using the supplied status and body.
std::string build_response(const std::string& status,
                           const std::string& body) {

    return
        "HTTP/1.1 " + status + "\r\n"
        "Content-Type: text/plain\r\n"
        "Content-Length: " + std::to_string(body.size()) + "\r\n"
        "Connection: close\r\n\r\n" +
        body;
}

// Sends the complete response, handling cases where send() writes
// fewer bytes than requested.
bool send_response(int client_fd, const std::string& response) {

    std::size_t sent_bytes = 0;

    while (sent_bytes < response.size()) {

        ssize_t send_result =
            send(client_fd,
                 response.data() + sent_bytes,
                 response.size() - sent_bytes,
                 0);

        if (send_result < 0) {
            std::perror("send");
            return false;
        }

        if (send_result == 0) {
            std::cerr << "Connection closed while sending response."
                      << std::endl;
            return false;
        }

        sent_bytes += static_cast<std::size_t>(send_result);

        std::cout << "Sent bytes: " << send_result << std::endl;
    }

    return true;
}

}