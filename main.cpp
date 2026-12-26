#include <algorithm>
#include <arpa/inet.h>
#include <cctype>
#include <cstdio>
#include <iostream>
#include <netinet/in.h>
#include <sstream>
#include <string>
#include <sys/socket.h>
#include <unistd.h>
#include <unordered_map>

using namespace std;

int main() {
  // 1. Create socket
  cout << "Creating socket..." << endl;
  int server_fd =
      socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

  if (server_fd < 0) {
    perror("socket creation failed");
    return -1;
  }

  // 2. Configure server address
  sockaddr_in server_address{};
  server_address.sin_family = AF_INET;
  server_address.sin_port = htons(3000);

  int ip_conversion_result =
      inet_pton(AF_INET, "127.0.0.1", &server_address.sin_addr);
  if (ip_conversion_result == 0) {
    cout << "Invalid IP address. Stopping the server..." << endl;
    close(server_fd);
    return -1;
  } else if (ip_conversion_result < 0) {
    perror("inet_pton");
    cout << "Stopping the server..." << endl;
    close(server_fd);
    return -1;
  }

  // 3. Bind socket
  int bind_result =
      bind(server_fd, reinterpret_cast<const sockaddr *>(&server_address),
           sizeof(server_address));

  if (bind_result == -1) {
    perror("bind");
    cout << "Closing server..." << endl;
    close(server_fd);
    return -1;
  }

  cout << "Socket bound to: "
       << inet_ntoa(server_address.sin_addr) << ":"
       << ntohs(server_address.sin_port) << endl;

  // 4. Start listening
  int listen_result = listen(server_fd, 1);

  if (listen_result == -1) {
    perror("listen");
    close(server_fd);
    return -1;
  }

  cout << "Server listening on: " << inet_ntoa(server_address.sin_addr)
       << ":" << ntohs(server_address.sin_port) << endl;

  // 5. Accept client
  sockaddr_in client_address{};
  socklen_t client_address_length = sizeof(client_address);

  while(true){
    int client_fd = accept(server_fd, reinterpret_cast<sockaddr *>(&client_address), &client_address_length);

    if (client_fd == -1) {
      perror("accept");
      close(server_fd);
      return -1;
    }

    cout << "Client connected\n"
        << "  IP:   " << inet_ntoa(client_address.sin_addr) << "\n"
        << "  Port: " << ntohs(client_address.sin_port) << endl;

    // 6. Receive HTTP request
    char buffer[1025];
    ssize_t receive_result = 1;

    string data;

    int counter = 0;

    while (receive_result > 0) {
      receive_result = recv(client_fd, buffer, 1024, 0);

      if (receive_result == 0) {
        cout << "Client closed the connection." << endl;
        break;
      } else if (receive_result < 0) {
        perror("recv");
        close(client_fd);
        break;
      } else {
        counter++;
        buffer[receive_result] = '\0';
        data.append(buffer, receive_result);

        if (data.find("\r\n\r\n") != string::npos) {
          break;
        }
        cout << "Received chunk " << counter << ":\n" << buffer << endl;
      }
    }

    // 7. Parse HTTP request
    string http_request;

    istringstream iss(data);
    string method, path, version;
    getline(iss, http_request);
    istringstream request_line_stream(http_request);

    request_line_stream >> method >> path >> version;
    string header;
    unordered_map<string, string> headers;
    while (getline(iss, header)) {
      if (header == "\r" || header.empty()) {
        cout << "End of headers." << endl;
        break;
      }
      string key, value;
      istringstream header_stream(header);

      getline(header_stream, key, ':');
      getline(header_stream, value);

      // Remove leading whitespace
      size_t start = value.find_first_not_of(" \t");
      if (start != string::npos) {
        value = value.substr(start);
      }

      // Remove trailing \r
      if (!value.empty() && value.back() == '\r') {
        value.pop_back();
      }

      transform(key.begin(), key.end(), key.begin(),
                [](unsigned char c) { return tolower(c); });
      headers[key] = value;
      cout << "Header: " << key << ": " << headers[key] << endl;
    }

    string body, status;

    // 8. Route request
    cout << "Path: " << path << endl;
    if (!path.empty() && path == "/api/version") {
      status = "200 ok";
      body = "Version: 3.5.2 Stable";
    } else if (!path.empty() && path == "/") {
      status = "200 ok";
      body = "Welcome to the server";
    } else {
      status = "404 Not found";
      body = "404 Not found";
    }
    cout << "sent: " << body << endl; 

    //response template
      string response = 
          "HTTP/1.1 " + status + "\r\n"
          "Content-Type: text/plain\r\n"
          "Content-Length: " + to_string(body.size()) + "\r\n"
          "Connection: close\r\n\r\n" + body;
      
    // send response
    int sent_bytes=0;
    while (sent_bytes != response.size())
    {
      int send_result = send(client_fd, response.data()+sent_bytes, response.size() - sent_bytes, 0);
      if(send_result == -1){
        perror("Error sending message");
        break;
      }
      
      cout << "sent Bytes: " << send_result << endl;
      sent_bytes += send_result;
    }

    cout << "\nComplete response sent:\n" << response << endl;
  }
}
