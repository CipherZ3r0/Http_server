#pragma once

#include <cstddef>
#include <cstdint>

namespace http_server::config {

// Server configuration
inline constexpr std::uint16_t SERVER_PORT = 3000;
inline constexpr int LISTEN_BACKLOG = 10;
inline constexpr std::size_t BUFFER_SIZE = 1024;
inline constexpr std::size_t MAX_REQUEST_BODY_SIZE = 1024 * 1024;

}