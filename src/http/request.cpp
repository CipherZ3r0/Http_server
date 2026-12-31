#include "http_server/http/request.hpp"
#include "http_server/config.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <iostream>
#include <sstream>
#include <sys/socket.h>

namespace http_server::http {

// Receives incoming bytes and accumulates them into the request string.
// Currently, this reads until the HTTP header terminator is received.
bool receive_headers(int client_fd, std::string& data) {
    char buffer[config::BUFFER_SIZE];

    int counter = 0;

    while (true) {
        ssize_t receive_result =
            recv(client_fd, buffer, sizeof(buffer), 0);

        if (receive_result == 0) {
            std::cout << "Client closed the connection." << std::endl;
            return false;
        }

        if (receive_result < 0) {
            std::perror("recv");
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

// Receives the request body based on the specified Content-Length.
bool receive_body(int client_fd,
                  std::string& data,
                  std::size_t content_length,
                  std::string& body) {

    char buffer[config::BUFFER_SIZE];

    int counter = 0;

    std::size_t header_end = data.find("\r\n\r\n");

    if (header_end == std::string::npos) {
        return false;
    }

    std::size_t body_start = header_end + 4;

    // Check how many body bytes were already received with the headers.
    std::size_t body_received = data.size() - body_start;

    if (body_received > content_length) {
        return false;
    }

    std::size_t remaining_bytes = content_length - body_received;

    while (remaining_bytes > 0) {

        std::size_t bytes_to_receive =
            std::min(remaining_bytes, sizeof(buffer));

        ssize_t receive_result =
            recv(client_fd, buffer, bytes_to_receive, 0);

        if (receive_result == 0) {
            std::cout << "Client closed the connection." << std::endl;
            return false;
        }

        if (receive_result < 0) {
            std::perror("recv");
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

}