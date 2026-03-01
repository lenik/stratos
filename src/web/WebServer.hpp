#ifndef STRATOS_WEB_WEBSERVER_HPP
#define STRATOS_WEB_WEBSERVER_HPP

#include <nlohmann/json.hpp>

#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>

#include <civetweb.h>

namespace stratos::web {

/**
 * @brief HTTP request structure
 */
struct Request {
    std::string method;
    std::string uri;
    std::string path;
    std::map<std::string, std::string> queryParams;
    std::map<std::string, std::string> headers;
    std::string body;
    nlohmann::json json;
    
    // Authentication
    std::string userId;
    std::vector<std::string> roles;
    
    /**
     * @brief Parse query string
     * @param queryString Query string to parse
     */
    void parseQueryString(const std::string& queryString);
    
    /**
     * @brief Parse JSON body
     * @return true if successful
     */
    bool parseJson();
    
    /**
     * @brief Get query parameter
     * @param name Parameter name
     * @param defaultValue Default value
     * @return Parameter value
     */
    std::string getQuery(const std::string& name, 
                        const std::string& defaultValue = "") const;
    
    /**
     * @brief Get header value
     * @param name Header name
     * @param defaultValue Default value
     * @return Header value
     */
    std::string getHeader(const std::string& name,
                         const std::string& defaultValue = "") const;
};

/**
 * @brief HTTP response structure
 */
struct Response {
    int statusCode = 200;
    std::map<std::string, std::string> headers;
    std::string body;
    std::string contentType = "application/json";
    
    /**
     * @brief Set JSON body
     * @param data JSON data
     */
    void setJson(const nlohmann::json& data);
    
    /**
     * @brief Set error response
     * @param code HTTP status code
     * @param message Error message
     */
    void setError(int code, const std::string& message);
    
    /**
     * @brief Set success response
     * @param data Response data
     */
    void setSuccess(const nlohmann::json& data = nullptr);
};

/**
 * @brief Request handler function type
 */
using RequestHandler = std::function<Response(const Request&)>;

/**
 * @brief Embedded web server using CivetWeb
 */
class WebServer {
public:
    /**
     * @brief Get the singleton instance
     * @return WebServer instance
     */
    static WebServer& getInstance();
    
    /**
     * @brief Initialize web server
     * @return true if successful
     */
    bool initialize();
    
    /**
     * @brief Start web server
     * @return true if successful
     */
    bool start();
    
    /**
     * @brief Stop web server
     */
    void stop();
    
    /**
     * @brief Register a request handler
     * @param uri URI pattern
     * @param handler Request handler function
     */
    void registerHandler(const std::string& uri, RequestHandler handler);
    
    /**
     * @brief Register a static file directory
     * @param uri URI prefix
     * @param path File system path
     */
    void registerStaticFiles(const std::string& uri, const std::string& path);
    
    /**
     * @brief Check if server is running
     * @return true if running
     */
    bool isRunning() const;
    
    /**
     * @brief Get server port
     * @return Server port
     */
    int getPort() const;
    
private:
    WebServer() = default;
    ~WebServer();
    
    // Non-copyable
    WebServer(const WebServer&) = delete;
    WebServer& operator=(const WebServer&) = delete;
    
    struct mg_context* context = nullptr;
    bool running = false;
    mutable std::mutex mutex;
    
    std::map<std::string, RequestHandler> handlers;
    std::string documentRoot;
    int httpPort;
    int httpsPort;
    bool enableSSL;
    std::string sslCert;
    std::string sslKey;
    
    /**
     * @brief CivetWeb request handler callback
     * @param conn CivetWeb connection
     * @param cbdata Callback data
     * @return 1 if handled, 0 if not
     */
    static int requestHandler(struct mg_connection* conn, void* cbdata);
    
    /**
     * @brief Handle incoming request
     * @param conn CivetWeb connection
     * @return 1 if handled, 0 if not
     */
    int handleRequest(struct mg_connection* conn);
    
    /**
     * @brief Send response
     * @param conn CivetWeb connection
     * @param response Response to send
     */
    void sendResponse(struct mg_connection* conn, const Response& response);
    
    /**
     * @brief Parse request from CivetWeb connection
     * @param conn CivetWeb connection
     * @param request Request to populate
     */
    void parseRequest(struct mg_connection* conn, Request& request);
    
    /**
     * @brief Build configuration options
     * @return Vector of configuration strings
     */
    std::vector<std::string> buildConfigOptions() const;
};

} // namespace stratos::web

#endif // STRATOS_WEB_WEBSERVER_HPP
