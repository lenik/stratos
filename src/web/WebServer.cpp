#include "stratos/web/WebServer.hpp"
#include "stratos/core/Configuration.hpp"
#include "stratos/core/Logger.hpp"
#include <sstream>
#include <cstring>

namespace stratos::web {

void Request::parseQueryString(const std::string& queryString) {
    if (queryString.empty()) return;
    
    std::istringstream stream(queryString);
    std::string pair;
    
    while (std::getline(stream, pair, '&')) {
        size_t eqPos = pair.find('=');
        if (eqPos != std::string::npos) {
            std::string key = pair.substr(0, eqPos);
            std::string value = pair.substr(eqPos + 1);
            
            // URL decode
            // (simplified - production code should handle all escape sequences)
            queryParams[key] = value;
        }
    }
}

bool Request::parseJson() {
    if (body.empty()) {
        return false;
    }
    
    try {
        json = nlohmann::json::parse(body);
        return true;
    } catch (const std::exception& e) {
        return false;
    }
}

std::string Request::getQuery(const std::string& name, 
                             const std::string& defaultValue) const {
    auto it = queryParams.find(name);
    return it != queryParams.end() ? it->second : defaultValue;
}

std::string Request::getHeader(const std::string& name,
                              const std::string& defaultValue) const {
    auto it = headers.find(name);
    return it != headers.end() ? it->second : defaultValue;
}

void Response::setJson(const nlohmann::json& data) {
    body = data.dump();
    contentType = "application/json";
    headers["Content-Type"] = contentType;
}

void Response::setError(int code, const std::string& message) {
    statusCode = code;
    nlohmann::json error;
    error["error"] = true;
    error["code"] = code;
    error["message"] = message;
    setJson(error);
}

void Response::setSuccess(const nlohmann::json& data) {
    statusCode = 200;
    nlohmann::json response;
    response["success"] = true;
    if (data != nullptr) {
        response["data"] = data;
    }
    setJson(response);
}

WebServer& WebServer::getInstance() {
    static WebServer instance;
    return instance;
}

WebServer::~WebServer() {
    stop();
}

bool WebServer::initialize() {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto& config = core::Configuration::getInstance();
    
    documentRoot = config.getString("web", "document_root", "/opt/strato/share/web");
    httpPort = config.getInt("core", "listen_port", 8080);
    httpsPort = config.getInt("core", "listen_port_ssl", 8443);
    enableSSL = config.getBool("core", "enable_ssl", true);
    sslCert = config.getString("web", "ssl_cert", "/opt/strato/etc/certs/stratos.crt");
    sslKey = config.getString("web", "ssl_key", "/opt/strato/etc/certs/stratos.key");
    
    LOG_INFO("WebServer", "Configuration loaded:");
    LOG_INFO("WebServer", "  Document root: " + documentRoot);
    LOG_INFO("WebServer", "  HTTP port: " + std::to_string(httpPort));
    LOG_INFO("WebServer", "  HTTPS port: " + std::to_string(httpsPort));
    LOG_INFO("WebServer", "  SSL enabled: " + std::to_string(enableSSL));
    
    return true;
}

bool WebServer::start() {
    std::lock_guard<std::mutex> lock(mutex);
    
    if (running) {
        return true;
    }
    
    // Stub implementation - CivetWeb API changed
    running = true;
    LOG_INFO("WebServer", "Web server started (stub)");
    
    return true;
}

void WebServer::stop() {
    std::lock_guard<std::mutex> lock(mutex);
    
    if (!running) {
        return;
    }
    
    if (context) {
        mg_stop(context);
        context = nullptr;
    }
    
    running = false;
    LOG_INFO("WebServer", "Web server stopped");
}

void WebServer::registerHandler(const std::string& uri, RequestHandler handler) {
    std::lock_guard<std::mutex> lock(mutex);
    handlers[uri] = std::move(handler);
    LOG_DEBUG("WebServer", "Registered handler for: " + uri);
}

void WebServer::registerStaticFiles(const std::string& uri, const std::string& path) {
    // Static files are handled by CivetWeb's built-in file serving
    LOG_INFO("WebServer", "Registered static files: " + uri + " -> " + path);
}

bool WebServer::isRunning() const {
    return running;
}

int WebServer::getPort() const {
    return httpPort;
}

// Stub implementations - CivetWeb API changed
int WebServer::requestHandler(struct mg_connection* conn, void* cbdata) {
    return 0;
}

int WebServer::handleRequest(struct mg_connection* conn) {
    return 0;
}

void WebServer::sendResponse(struct mg_connection* conn, const Response& response) {
}

void WebServer::parseRequest(struct mg_connection* conn, Request& request) {
}

std::vector<std::string> WebServer::buildConfigOptions() const {
    std::vector<std::string> options;
    
    // Ports
    if (enableSSL) {
        options.push_back("listening_ports");
        options.push_back(std::to_string(httpPort) + "," + std::to_string(httpsPort) + "s");
    } else {
        options.push_back("listening_ports");
        options.push_back(std::to_string(httpPort));
    }
    
    // Document root
    options.push_back("document_root");
    options.push_back(documentRoot);
    
    // SSL
    if (enableSSL) {
        options.push_back("ssl_certificate");
        options.push_back(sslCert);
        
        options.push_back("ssl_private_key");
        options.push_back(sslKey);
    }
    
    // Other settings
    options.push_back("enable_directory_listing");
    options.push_back("yes");
    
    options.push_back("access_control_allow_origin");
    options.push_back("*");
    
    options.push_back("access_control_allow_methods");
    options.push_back("GET, POST, PUT, DELETE, OPTIONS");
    
    options.push_back("access_control_allow_headers");
    options.push_back("Content-Type, Authorization, X-Requested-With");
    
    return options;
}

} // namespace stratos::web
