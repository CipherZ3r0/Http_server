#pragma once

#include <string>

namespace http_server::http {

// Constructs a complete HTTP response using the supplied status and body.
std::string build_response(const std::string& status,
                           const std::string& body);

// Sends the complete response, handling cases where send() writes
// fewer bytes than requested.
bool send_response(int client_fd, const std::string& response);

}