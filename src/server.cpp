#include "http_server/server.hpp"

#include "http_server/config.hpp"
#include "http_server/http/request.hpp"
#include "http_server/http/response.hpp"

#include <exception>
#include <iostream>
#include <string>
#include <unistd.h>

namespace http_server::server {

// Internal helper function.
// Determines the response status and body based on the requested route.
namespace {

void handle_request(const std::string& method,
                    const std::string& path,
                    const std::string& request_body,
                    std::string& status,
                    std::string& response_body) {

    std::cout << "Method: " << method << std::endl;
    std::cout << "Path: " << path << std::endl;

    if (method == "GET") {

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

    } else if (method == "POST") {

        if (path == "/api/echo") {
            status = "200 OK";
            response_body = request_body;

        } else {
            status = "404 Not Found";
            response_body = "404 Not Found";
        }

    } else {
        status = "405 Method Not Allowed";
        response_body = "Method not supported";
    }
}

} // End of unnamed namespace


// Handles the complete lifecycle of one client connection.
void handle_client(int client_fd) {

    std::string data;

    // Receive the incoming HTTP request.
    if (!http::receive_headers(client_fd, data)) {
        close(client_fd);
        return;
    }

    // Extract the request line.
    std::string method;
    std::string path;
    std::string version;

    if (!http::parse_request_line(data, method, path, version)) {

        std::string response =
            http::build_response("400 Bad Request", "Invalid request line");

        http::send_response(client_fd, response);
        close(client_fd);
        return;
    }

    // Currently, GET and POST requests are accepted.
    if (method != "GET" && method != "POST") {

        std::string response =
            http::build_response("405 Method Not Allowed",
                                 "Method not supported");

        http::send_response(client_fd, response);
        close(client_fd);
        return;
    }

    // Validate the supported HTTP versions.
    if (version != "HTTP/1.1" && version != "HTTP/1.0") {

        std::string response =
            http::build_response("505 HTTP Version Not Supported",
                                 "HTTP version not supported");

        http::send_response(client_fd, response);
        close(client_fd);
        return;
    }

    // Parse all request headers.
    http::HttpHeaders headers;

    if (!http::parse_headers(data, headers)) {

        std::string response =
            http::build_response("400 Bad Request", "Invalid headers");

        http::send_response(client_fd, response);
        close(client_fd);
        return;
    }

    // Extract the Content-Length header.
    std::size_t body_length = 0;

    auto content_length_it = headers.find("content-length");

    if (content_length_it != headers.end()) { // here if find doesn't find content-length in header(unordered_map) then content_length_it returns headers.end()

        try {
            std::size_t parsed_chars = 0;

            body_length = std::stoull(content_length_it->second, &parsed_chars);

            if (content_length_it->second.empty() ||
                content_length_it->second[0] == '-' ||
                parsed_chars != content_length_it->second.size()) {

                std::string response =
                    http::build_response("400 Bad Request",
                                         "Invalid Content-Length");

                http::send_response(client_fd, response);
                close(client_fd);
                return;
            }

        } catch (const std::exception&) {

            std::string response =
                http::build_response("400 Bad Request",
                                     "Invalid Content-Length");

            http::send_response(client_fd, response);
            close(client_fd);
            return;
        }
    }

    // Reject POST requests without Content-Length.
    if (method == "POST" && content_length_it == headers.end()) {

        std::string response =
            http::build_response("400 Bad Request",
                                 "Missing Content-Length");

        http::send_response(client_fd, response);
        close(client_fd);
        return;
    }

    if(body_length > config::MAX_REQUEST_BODY_SIZE){
        std::string response =
            http::build_response("413 Content Too Large",
                                 "Request body exceeds server limit of 1 MiB");
        http::send_response(client_fd, response);
        close(client_fd);
        return;
    }

    // Receive the request body.
    std::string request_body;

    if (!http::receive_body(client_fd, data, body_length, request_body)) {
        close(client_fd);
        return;
    }

    // Determine the appropriate response for the requested route.
    std::string status;
    std::string response_body;

    handle_request(method, path, request_body, status, response_body);

    std::cout << "Response body: " << response_body << std::endl;

    // Build and send the HTTP response.
    std::string response =
        http::build_response(status, response_body);

    http::send_response(client_fd, response);

    // Close the client connection after responding.
    close(client_fd);
}

}