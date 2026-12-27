#include <algorithm>
#include <arpa/inet.h>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <netinet/in.h>
#include <sstream>
#include <string>
#include <sys/socket.h>
#include <unistd.h>
#include <unordered_map>

// Server configuration
constexpr std::uint16_t SERVER_PORT = 3000;
constexpr int LISTEN_BACKLOG = 10;
constexpr std::size_t BUFFER_SIZE = 1024;

using HttpHeaders = std::unordered_map<std::string, std::string>;

// Creates, configures, binds, and starts listening on the server socket.
int create_server_socket(const std::string& ip_address,
                         std::uint16_t port,
                         int backlog) {
    std::cout << "Creating socket..." << std::endl;

    // Create an IPv4 TCP socket.
    int server_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (server_fd < 0) {
        perror("socket");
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
        perror("bind");
        close(server_fd);
        return -1;
    }

    std::cout << "Socket bound to: "
              << ip_address << ":" << port << std::endl;

    // Mark the socket as passive so it can accept incoming connections.
    int listen_result = listen(server_fd, backlog);

    if (listen_result == -1) {
        perror("listen");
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
        perror("accept");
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

// Receives incoming bytes and accumulates them into the request string.
// Currently, this reads until the HTTP header terminator is received.
bool receive_headers(int client_fd, std::string& data) {
    char buffer[BUFFER_SIZE];

    int counter = 0;

    while (true) {
        ssize_t receive_result =
            recv(client_fd, buffer, sizeof(buffer), 0);

        if (receive_result == 0) {
            std::cout << "Client closed the connection." << std::endl;
            return false;
        }

        if (receive_result < 0) {
            perror("recv");
            return false;
        }

        // Append exactly the number of bytes received.
        // recv() does not automatically append a null terminator.
        data.append(buffer, static_cast<std::size_t>(receive_result));

        counter++;

        std::cout << "Received chunk " << counter
                << ": " << receive_result << " bytes"
                << std::endl;

        // The header terminator indicates that all request headers arrived.
        if (data.find("\r\n\r\n") != std::string::npos) {
            return true;
        }
    }
}

// Extracts and validates the HTTP request line.
// Populates the method, path, and HTTP version.
bool parse_request_line(const std::string& data,
                        std::string& method,
                        std::string& path,
                        std::string& version) {
    // Locate the end of the first HTTP line.
    std::size_t line_end = data.find("\r\n");

    if (line_end == std::string::npos) {
        return false;
    }

    // Extract only the request line.
    std::string http_request = data.substr(0, line_end);

    std::istringstream request_line_stream(http_request);

    // Extract the three required request-line fields.
    if (!(request_line_stream >> method >> path >> version)) {
        return false;
    }

    // Reject unexpected additional tokens.
    std::string extra;

    if (request_line_stream >> extra) {
        return false;
    }

    return true;
}

// Parses HTTP headers and stores them in a case-normalized map.
bool parse_headers(const std::string& data, HttpHeaders& headers) {
    // Find the beginning and end of the header section.
    std::size_t line_end = data.find("\r\n");
    std::size_t header_end = data.find("\r\n\r\n");

    if (line_end == std::string::npos ||
        header_end == std::string::npos) {
        return false;
    }

    // Skip the request line and extract the remaining header section.
    std::size_t header_start = line_end + 2;

    std::string header_data =
        data.substr(header_start, header_end - header_start);

    std::istringstream iss(header_data);

    std::string header;

    while (std::getline(iss, header)) {
        // Remove the trailing carriage return left by getline().
        if (!header.empty() && header.back() == '\r') {
            header.pop_back();
        }

        // Ignore empty lines.
        if (header.empty()) {
            continue;
        }

        // Separate the header name and value using the first colon.
        std::size_t colon_position = header.find(':');

        if (colon_position == std::string::npos ||
            colon_position == 0) {
            return false;
        }

        std::string key = header.substr(0, colon_position);
        std::string value = header.substr(colon_position + 1);

        // Remove leading whitespace from the header value.
        std::size_t start = value.find_first_not_of(" \t");

        if (start != std::string::npos) {
            value = value.substr(start);
        } else {
            value.clear();
        }

        // Normalize header names because HTTP headers are case-insensitive.
        std::transform(
            key.begin(), key.end(), key.begin(),
            [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            }
        );

        // Store the parsed header.
        headers[key] = value;

        std::cout << "Header: " << key << ": "
                  << headers[key] << std::endl;
    }

    return true;
}

bool receive_body(int client_fd,
                  std::string& data,
                  std::size_t content_length,
                  std::string& body){
    char buffer[BUFFER_SIZE];

    int counter = 0;

    std::size_t header_end = data.find("\r\n\r\n");
    if(header_end == std::string::npos){
        return false;
    }
    std::size_t body_start = header_end + 4;

    std::size_t body_received = data.size() - body_start;

    if (body_received > content_length) {
        return false;
    }

    std::size_t remaining_bytes = content_length - body_received;
    
    while (remaining_bytes > 0) {
        std::size_t bytes_to_receive = std::min(remaining_bytes, sizeof(buffer));
        ssize_t receive_result =
            recv(client_fd, buffer, bytes_to_receive, 0);

        if (receive_result == 0) {
            std::cout << "Client closed the connection." << std::endl;
            return false;
        }

        if (receive_result < 0) {
            perror("recv");
            return false;
        }

        remaining_bytes -= static_cast<std::size_t>(receive_result);

        // Append exactly the number of bytes received.
        // recv() does not automatically append a null terminator.
        data.append(buffer, static_cast<std::size_t>(receive_result));

        counter++;

        std::cout << "Received chunk " << counter
            << ": " << receive_result << " bytes"
            << std::endl;
    }

    // Extract only the request body, excluding HTTP headers.
    body = data.substr(body_start, content_length);
    return true;
}

// Determines the response status and body based on the requested route.
void handle_request(const std::string& method, const std::string& path, const std::string& request_body, std::string& status, std::string& response_body) {

    std::cout << "Method: " << method << std::endl;
    std::cout << "Path: " << path << std::endl;

    if(method == "GET"){
        if (path == "/api/version") {
            status = "200 OK";
            response_body = "Version: 3.5.2 Stable";

        } else if (path == "/") {
            status = "200 OK";
            response_body = "Welcome to the server";

        } else {
            status = "404 Not Found";
            response_body = "404 Not Found";
        }
    }else if (method=="POST")
    {
        if(path=="/api/echo"){
            status = "200 OK";
            response_body = request_body;
        } else {
            status = "404 Not Found";
            response_body = "404 Not Found";
        }
    }
    else {
        status = "405 Method Not Allowed";
        response_body = "Method not supported";
    }
}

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
            perror("send");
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

// Handles the complete lifecycle of one client connection.
void handle_client(int client_fd) {
    std::string data;

    // Receive the incoming HTTP request.
    if (!receive_headers(client_fd, data)) {
        close(client_fd);
        return;
    }

    // Extract the request line.
    std::string method;
    std::string path;
    std::string version;

    if (!parse_request_line(data, method, path, version)) {
        std::string response =
            build_response("400 Bad Request", "Invalid request line");

        send_response(client_fd, response);
        close(client_fd);
        return;
    }

    // Currently, GET and POST requests are accepted.
        if (method != "GET" && method != "POST") {
            std::string response =
                build_response("405 Method Not Allowed",
                            "Method not supported");

            send_response(client_fd, response);
            close(client_fd);
            return;
        }

    // Validate the supported HTTP versions.
    if (version != "HTTP/1.1" && version != "HTTP/1.0") {
        std::string response =
            build_response("505 HTTP Version Not Supported",
                           "HTTP version not supported");

        send_response(client_fd, response);
        close(client_fd);
        return;
    }

    // Parse all request headers.
    HttpHeaders headers;

    if (!parse_headers(data, headers)) {
        std::string response =
            build_response("400 Bad Request", "Invalid headers");

        send_response(client_fd, response);
        close(client_fd);
        return;
    }

    // receiving body
    std::size_t body_length = 0;

    auto it = headers.find("content-length");

    if (it != headers.end()) {
        try {
            std::size_t parsed_chars = 0;

            body_length = std::stoull(it->second, &parsed_chars);

            if (it->second.empty() ||
                it->second[0] == '-' ||
                parsed_chars != it->second.size()) {

                std::string response =
                    build_response("400 Bad Request", "Invalid Content-Length");

                send_response(client_fd, response);
                close(client_fd);
                return;
            }

        } catch (const std::exception&) {
            std::string response =
                build_response("400 Bad Request", "Invalid Content-Length");

            send_response(client_fd, response);
            close(client_fd);
            return;
        }
    }
    // check for POST without content-length
    if (method == "POST" && it == headers.end()) {
        std::string response =
            build_response("400 Bad Request", "Missing Content-Length");

        send_response(client_fd, response);
        close(client_fd);
        return;
    }

    // Receive the request body.
    std::string request_body;
    if (!receive_body(client_fd, data, body_length, request_body)) {
        close(client_fd);
        return;
    }

    // Determine the appropriate response for the requested route.
    std::string status;
    std::string response_body;

    handle_request(method, path, request_body, status, response_body);

    std::cout << "Response body: " << response_body << std::endl;

    // Build and send the HTTP response.
    std::string response = build_response(status, response_body);

    send_response(client_fd, response);

    // Close the client connection after responding.
    close(client_fd);
}

// Entry point: initializes the server and continuously accepts clients.
int main() {
    // Create and start the listening socket.
    int server_fd =
        create_server_socket("127.0.0.1", SERVER_PORT, LISTEN_BACKLOG);

    if (server_fd == -1) {
        return 1;
    }

    // Sequentially accept and handle incoming client connections.
    while (true) {
        int client_fd = accept_client(server_fd);
        std::cout << "===== new request ===== " << std::endl;

        if (client_fd == -1) {
            continue;
        }

        handle_client(client_fd);
    }

    // The server currently runs indefinitely, but close the listening
    // socket if the loop is eventually changed to terminate.
    close(server_fd);

    return 0;
}
