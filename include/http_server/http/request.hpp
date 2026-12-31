#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>

namespace http_server::http {

// Stores HTTP header names and their corresponding values.
using HttpHeaders = std::unordered_map<std::string, std::string>;

// Receives incoming bytes until the HTTP header terminator is found.
bool receive_headers(int client_fd, std::string& data);

// Extracts the method, path, and HTTP version from the request line.
bool parse_request_line(const std::string& data,
                        std::string& method,
                        std::string& path,
                        std::string& version);

// Parses HTTP headers and stores them in a case-normalized map.
bool parse_headers(const std::string& data, HttpHeaders& headers);

// Receives the request body based on the specified Content-Length.
bool receive_body(int client_fd,
                  std::string& data,
                  std::size_t content_length,
                  std::string& body);

}