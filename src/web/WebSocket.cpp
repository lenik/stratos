#include "stratos/web/WebSocket.hpp"
#include "stratos/core/Logger.hpp"

namespace stratos::web {

WebSocket::WebSocket() {
}

WebSocket::~WebSocket() {
}

bool WebSocket::connect(const std::string& url) {
    LOG_INFO("WebSocket", "Connecting to: " + url);
    return true;
}

void WebSocket::disconnect() {
    LOG_INFO("WebSocket", "Disconnecting");
}

bool WebSocket::send(const std::string& message) {
    LOG_DEBUG("WebSocket", "Sending: " + message);
    return true;
}

std::string WebSocket::receive() {
    return "";
}

bool WebSocket::isConnected() const {
    return false;
}

} // namespace stratos::web
