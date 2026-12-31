#pragma once

namespace http_server::server {

// Handles the complete lifecycle of one client connection.
void handle_client(int client_fd);

}