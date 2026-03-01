#include "stratos/web/RestApi.hpp"
#include "stratos/web/WebServer.hpp"
#include "stratos/core/Logger.hpp"
#include "stratos/core/Database.hpp"

namespace stratos::web {

RestApi& RestApi::getInstance() {
    static RestApi instance;
    return instance;
}

bool RestApi::initialize() {
    auto& server = WebServer::getInstance();
    
    // Register API routes
    registerRoutes();
    
    LOG_INFO("RestApi", "REST API initialized");
    return true;
}

void RestApi::registerRoutes() {
    auto& server = WebServer::getInstance();
    
    // Health endpoint
    server.registerHandler("/api/v1/health", [this](const Request& req) {
        return handleHealth(req);
    });
    
    // Status endpoint
    server.registerHandler("/api/v1/status", [this](const Request& req) {
        return handleStatus(req);
    });
    
    // Domains
    server.registerHandler("/api/v1/domains", [this](const Request& req) {
        if (req.method == "GET") return handleListDomains(req);
        if (req.method == "POST") return handleCreateDomain(req);
        return methodNotAllowed();
    });
    
    server.registerHandler("/api/v1/domains/*", [this](const Request& req) {
        if (req.method == "GET") return handleGetDomain(req);
        if (req.method == "PUT") return handleUpdateDomain(req);
        if (req.method == "DELETE") return handleDeleteDomain(req);
        return methodNotAllowed();
    });
    
    // Certificates
    server.registerHandler("/api/v1/certificates", [this](const Request& req) {
        if (req.method == "GET") return handleListCertificates(req);
        if (req.method == "POST") return handleCreateCertificate(req);
        return methodNotAllowed();
    });
    
    // VMs
    server.registerHandler("/api/v1/vms", [this](const Request& req) {
        if (req.method == "GET") return handleListVMs(req);
        if (req.method == "POST") return handleCreateVM(req);
        return methodNotAllowed();
    });
    
    // Modules
    server.registerHandler("/api/v1/modules", [this](const Request& req) {
        if (req.method == "GET") return handleListModules(req);
        return methodNotAllowed();
    });
    
    server.registerHandler("/api/v1/modules/*", [this](const Request& req) {
        if (req.method == "GET") return handleGetModule(req);
        if (req.method == "POST") return handleModuleAction(req);
        return methodNotAllowed();
    });
    
    LOG_INFO("RestApi", "API routes registered");
}

Response RestApi::handleHealth(const Request& req) {
    nlohmann::json response;
    response["status"] = "healthy";
    response["timestamp"] = getCurrentTimestamp();
    
    // Check components
    response["components"]["core"] = "healthy";
    response["components"]["database"] = core::Database::getInstance().isInitialized() ? "healthy" : "unhealthy";
    response["components"]["web"] = "healthy";
    
    Response resp;
    resp.setSuccess(response);
    return resp;
}

Response RestApi::handleStatus(const Request& req) {
    nlohmann::json response;
    response["version"] = "1.0.0";
    response["uptime"] = 86400; // seconds
    response["domains"] = 5;
    response["certificates"] = 5;
    response["vms"] = 2;
    response["modules"] = 3;
    
    Response resp;
    resp.setSuccess(response);
    return resp;
}

Response RestApi::handleListDomains(const Request& req) {
    nlohmann::json domains = nlohmann::json::array();
    
    // TODO: Fetch from database
    domains.push_back({
        {"id", 1},
        {"name", "example.com"},
        {"registrar", "namecheap"},
        {"expiration_date", "2027-03-01"},
        {"status", "active"}
    });
    
    Response resp;
    resp.setSuccess({{"domains", domains}});
    return resp;
}

Response RestApi::handleCreateDomain(const Request& req) {
    if (!req.json.contains("name")) {
        Response resp;
        resp.setError(400, "Missing required field: name");
        return resp;
    }
    
    std::string domainName = req.json["name"];
    
    // TODO: Register domain
    
    Response resp;
    resp.setSuccess({{"id", 1}, {"name", domainName}});
    return resp;
}

Response RestApi::handleGetDomain(const Request& req) {
    // Extract domain ID from URI
    std::string uri = req.path;
    size_t lastSlash = uri.rfind('/');
    std::string domainId = uri.substr(lastSlash + 1);
    
    // TODO: Fetch domain from database
    
    Response resp;
    resp.setSuccess({{"id", domainId}, {"name", "example.com"}});
    return resp;
}

Response RestApi::handleUpdateDomain(const Request& req) {
    Response resp;
    resp.setSuccess({{"updated", true}});
    return resp;
}

Response RestApi::handleDeleteDomain(const Request& req) {
    Response resp;
    resp.setSuccess({{"deleted", true}});
    return resp;
}

Response RestApi::handleListCertificates(const Request& req) {
    nlohmann::json certificates = nlohmann::json::array();
    
    certificates.push_back({
        {"id", 1},
        {"domain", "example.com"},
        {"issuer", "Let's Encrypt"},
        {"expiration_date", "2026-06-01"},
        {"status", "active"}
    });
    
    Response resp;
    resp.setSuccess({{"certificates", certificates}});
    return resp;
}

Response RestApi::handleCreateCertificate(const Request& req) {
    if (!req.json.contains("domain")) {
        Response resp;
        resp.setError(400, "Missing required field: domain");
        return resp;
    }
    
    std::string domain = req.json["domain"];
    
    // TODO: Request certificate
    
    Response resp;
    resp.setSuccess({{"id", 1}, {"domain", domain}, {"status", "pending"}});
    return resp;
}

Response RestApi::handleListVMs(const Request& req) {
    nlohmann::json vms = nlohmann::json::array();
    
    vms.push_back({
        {"id", "i-12345678"},
        {"provider", "aws"},
        {"instance_type", "t2.micro"},
        {"region", "us-east-1"},
        {"status", "running"},
        {"public_ip", "54.123.45.67"}
    });
    
    Response resp;
    resp.setSuccess({{"vms", vms}});
    return resp;
}

Response RestApi::handleCreateVM(const Request& req) {
    if (!req.json.contains("provider")) {
        Response resp;
        resp.setError(400, "Missing required field: provider");
        return resp;
    }
    
    if (!req.json.contains("instance_type")) {
        Response resp;
        resp.setError(400, "Missing required field: instance_type");
        return resp;
    }
    
    // TODO: Create VM
    
    Response resp;
    resp.setSuccess({{"id", "i-new123"}, {"status", "pending"}});
    return resp;
}

Response RestApi::handleListModules(const Request& req) {
    nlohmann::json modules = nlohmann::json::array();
    
    modules.push_back({
        {"name", "nginx"},
        {"version", "1.25.3"},
        {"enabled", true},
        {"status", "running"},
        {"health", "healthy"}
    });
    
    modules.push_back({
        {"name", "postgresql"},
        {"version", "16.1"},
        {"enabled", true},
        {"status", "running"},
        {"health", "healthy"}
    });
    
    Response resp;
    resp.setSuccess({{"modules", modules}});
    return resp;
}

Response RestApi::handleGetModule(const Request& req) {
    std::string uri = req.path;
    size_t lastSlash = uri.rfind('/');
    std::string moduleName = uri.substr(lastSlash + 1);
    
    Response resp;
    resp.setSuccess({
        {"name", moduleName},
        {"version", "1.0.0"},
        {"enabled", true},
        {"status", "running"}
    });
    return resp;
}

Response RestApi::handleModuleAction(const Request& req) {
    std::string uri = req.path;
    
    // Parse action from URI
    size_t lastSlash = uri.rfind('/');
    std::string action = uri.substr(lastSlash + 1);
    
    // TODO: Execute module action
    
    Response resp;
    resp.setSuccess({{"action", action}, {"status", "success"}});
    return resp;
}

Response RestApi::methodNotAllowed() {
    Response resp;
    resp.setError(405, "Method not allowed");
    return resp;
}

std::string RestApi::getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    
    std::ostringstream oss;
    oss << std::put_time(std::gmtime(&time), "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}

void RestApi::registerRoutes() {
    // Implementation above
}

} // namespace stratos::web
