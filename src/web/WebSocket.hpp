#ifndef STRATOS_WEB_WEBSOCKET_HPP
#define STRATOS_WEB_WEBSOCKET_HPP

#include <string>

namespace stratos::web {

class WebSocket {
public:
    WebSocket();
    ~WebSocket();
    
    bool connect(const std::string& url);
    void disconnect();
    bool send(const std::string& message);
    std::string receive();
    bool isConnected() const;
    
private:
    bool connected = false;
};

} // namespace stratos::web

#endif // STRATOS_WEB_WEBSOCKET_HPP
