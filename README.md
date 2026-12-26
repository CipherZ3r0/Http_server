# C++ HTTP Server

A simple HTTP server built from scratch in C++ using Linux socket programming.

Currently supports:
- IPv4 TCP sockets
- Accepting a client connection
- Receiving and parsing HTTP request lines and headers
- Basic routing (`/` and `/api/version`)
- Sending HTTP responses
- Handling partial sends

## Requirements

- Linux
- C++20 compiler (GCC)
- CMake

## Build

Configure the project:

```bash
cmake -S . -B build
```

Compile:

```bash
cmake --build build
```

## Run

```bash
./build/http_server
```

The server listens on:

```text
127.0.0.1:3000
```

## Testing

### Option 1: Using Netcat

Open another terminal:

```bash
nc -C 127.0.0.1 3000
```

Manually enter an HTTP request:

```http
GET /api/version HTTP/1.1
Host: localhost:3000
User-Agent: MyTestClient
Accept: */*
```

Press **Enter twice** after the last header to terminate the headers.

### Option 2: Using printf and Netcat

Test the version endpoint:

```bash
printf 'GET /api/version HTTP/1.1\r\nHost: localhost:3000\r\nUser-Agent: MyTestClient\r\nAccept: */*\r\n\r\n' | nc 127.0.0.1 3000
```

Test the root endpoint:

```bash
printf 'GET / HTTP/1.1\r\nHost: localhost:3000\r\n\r\n' | nc 127.0.0.1 3000
```

Test a non-existent endpoint:

```bash
printf 'GET /something HTTP/1.1\r\nHost: localhost:3000\r\n\r\n' | nc 127.0.0.1 3000
```

## Current Endpoints

| Method | Path | Response |
|---|---|---|
| GET | `/` | Welcome to the server |
| GET | `/api/version` | Version: 3.5.2 Stable |
| GET | Any other path | 404 Not Found |

## Clean Build

Remove generated build files:

```bash
rm -rf build
```

Configure and build again:

```bash
cmake -S . -B build
cmake --build build
```

## Project Status

This project is a learning exercise in C++ networking and socket programming. More features and improvements will be added as development progresses.