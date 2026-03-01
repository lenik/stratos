#include "RestApi.hpp"

#include "WebServer.hpp"

#include "../core/Database.hpp"
#include "../core/Logger.hpp"
#include "../vm/VMManager.hpp"
#include "../ip/IPManager.hpp"
#include "../module/ModuleManager.hpp"
#include "../domain/DomainManager.hpp"
#include "../security/CertificateManager.hpp"

#include <nlohmann/json.hpp>

namespace stratos::web {

using namespace vm;
using namespace ip;
using namespace module;
using namespace domain;
using namespace security;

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
    (void)req;
    nlohmann::json vms = nlohmann::json::array();
    
    auto& vmManager = VMManager::getInstance();
    auto vmList = vmManager.listVMs();
    
    for (const auto& vmConfig : vmList) {
        auto vmInfo = vmManager.getVMInfo(vmConfig.id);
        nlohmann::json vmJson = {
            {"id", vmConfig.id},
            {"name", vmConfig.name},
            {"provider", vmConfig.provider},
            {"instance_type", vmConfig.instanceType},
            {"region", vmConfig.region},
            {"status", vmInfo ? vmStateToString(vmInfo->state) : "unknown"},
            {"cpu_count", vmConfig.cpuCount},
            {"memory_gb", vmConfig.memoryGB}
        };
        
        if (vmInfo) {
            vmJson["public_ip"] = vmInfo->publicIp;
            vmJson["private_ip"] = vmInfo->privateIp;
            vmJson["cpu_usage"] = vmInfo->cpuUsage;
            vmJson["memory_usage"] = vmInfo->memoryUsage;
        }
        
        vms.push_back(vmJson);
    }
    
    Response resp;
    resp.setSuccess({{"vms", vms}, {"total", vms.size()}});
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
    
    try {
        VMConfig config;
        config.name = req.json.value("name", "vm-" + utils::generateId(8));
        config.description = req.json.value("description", "");
        config.provider = req.json["provider"];
        config.region = req.json.value("region", "us-east-1");
        config.instanceType = req.json["instance_type"];
        config.cpuCount = req.json.value("cpu_count", 1);
        config.memoryGB = req.json.value("memory_gb", 1);
        config.diskGB = req.json.value("disk_gb", 10);
        
        auto& vmManager = VMManager::getInstance();
        std::string vmId = vmManager.createVM(config);
        
        if (vmId.empty()) {
            Response resp;
            resp.setError(500, "Failed to create VM");
            return resp;
        }
        
        // Start the VM
        vmManager.startVM(vmId);
        
        Response resp;
        resp.setSuccess({
            {"id", vmId},
            {"name", config.name},
            {"status", "pending"},
            {"message", "VM creation initiated"}
        });
        return resp;
        
    } catch (const std::exception& e) {
        Response resp;
        resp.setError(500, std::string("VM creation failed: ") + e.what());
        return resp;
    }
}

Response RestApi::handleListModules(const Request& req) {
    (void)req;
    nlohmann::json modules = nlohmann::json::array();
    
    auto& moduleManager = ModuleManager::getInstance();
    auto moduleList = moduleManager.listModules();
    
    for (const auto& mod : moduleList) {
        nlohmann::json modJson = {
            {"name", mod.name},
            {"version", mod.version},
            {"path", mod.path},
            {"state", mod.state == ModuleState::RUNNING ? "running" : 
                       mod.state == ModuleState::STOPPED ? "stopped" :
                       mod.state == ModuleState::INSTALLED ? "installed" : "unknown"},
            {"enabled", mod.state != ModuleState::UNINSTALLED}
        };
        
        // Get health status if running
        if (mod.state == ModuleState::RUNNING) {
            auto health = moduleManager.checkModuleHealth(mod.name);
            modJson["health"] = health.healthy ? "healthy" : "unhealthy";
            modJson["health_message"] = health.message;
        }
        
        modules.push_back(modJson);
    }
    
    Response resp;
    resp.setSuccess({{"modules", modules}, {"total", modules.size()}});
    return resp;
}

Response RestApi::handleGetModule(const Request& req) {
    (void)req;
    std::string uri = req.path;
    size_t lastSlash = uri.rfind('/');
    std::string moduleName = uri.substr(lastSlash + 1);
    
    auto& moduleManager = ModuleManager::getInstance();
    auto modOpt = moduleManager.getModule(moduleName);
    
    if (!modOpt.has_value()) {
        Response resp;
        resp.setError(404, "Module not found: " + moduleName);
        return resp;
    }
    
    const auto& mod = modOpt.value();
    nlohmann::json modJson = {
        {"name", mod.name},
        {"version", mod.version},
        {"path", mod.path},
        {"state", mod.state == ModuleState::RUNNING ? "running" : 
                   mod.state == ModuleState::STOPPED ? "stopped" :
                   mod.state == ModuleState::INSTALLED ? "installed" : "unknown"},
        {"enabled", mod.state != ModuleState::UNINSTALLED},
        {"config", mod.config}
    };
    
    if (mod.state == ModuleState::RUNNING) {
        auto health = moduleManager.checkModuleHealth(mod.name);
        modJson["health"] = health.healthy ? "healthy" : "unhealthy";
        modJson["health_message"] = health.message;
        
        auto metrics = moduleManager.getModuleMetrics(mod.name);
        modJson["metrics"] = {
            {"uptime_seconds", metrics.uptimeSeconds},
            {"cpu_usage", metrics.cpuUsage},
            {"memory_usage", metrics.memoryUsage}
        };
    }
    
    Response resp;
    resp.setSuccess(modJson);
    return resp;
}

Response RestApi::handleModuleAction(const Request& req) {
    std::string uri = req.path;
    
    // Parse module name and action from URI
    // Expected format: /api/v1/modules/:name/:action
    std::vector<std::string> parts;
    std::string part;
    std::istringstream iss(uri);
    while (std::getline(iss, part, '/')) {
        if (!part.empty()) parts.push_back(part);
    }
    
    if (parts.size() < 3) {
        Response resp;
        resp.setError(400, "Invalid module action URL");
        return resp;
    }
    
    std::string moduleName = parts[parts.size() - 2];
    std::string action = parts.back();
    
    auto& moduleManager = ModuleManager::getInstance();
    
    try {
        bool success = false;
        std::string message;
        
        if (action == "start") {
            success = moduleManager.startModule(moduleName);
            message = "Module started";
        } else if (action == "stop") {
            success = moduleManager.stopModule(moduleName);
            message = "Module stopped";
        } else if (action == "restart") {
            success = moduleManager.restartModule(moduleName);
            message = "Module restarted";
        } else if (action == "reload") {
            success = moduleManager.reloadModule(moduleName);
            message = "Module reloaded";
        } else if (action == "enable") {
            // Enable is same as load + start
            success = moduleManager.loadModule(moduleName) && moduleManager.startModule(moduleName);
            message = "Module enabled";
        } else if (action == "disable") {
            success = moduleManager.stopModule(moduleName, true) && moduleManager.unloadModule(moduleName, true);
            message = "Module disabled";
        } else if (action == "health") {
            auto health = moduleManager.checkModuleHealth(moduleName);
            Response resp;
            resp.setSuccess({
                {"module", moduleName},
                {"healthy", health.healthy},
                {"status", health.status},
                {"message", health.message},
                {"consecutive_failures", health.consecutiveFailures}
            });
            return resp;
        } else if (action == "metrics") {
            auto metrics = moduleManager.getModuleMetrics(moduleName);
            Response resp;
            resp.setSuccess({
                {"module", moduleName},
                {"uptime_seconds", metrics.uptimeSeconds},
                {"cpu_usage", metrics.cpuUsage},
                {"memory_usage", metrics.memoryUsage}
            });
            return resp;
        } else if (action == "backup") {
            std::string path = req.json.value("path", "");
            if (path.empty()) {
                path = "/opt/strato/backups/" + moduleName + "-" + getCurrentTimestamp() + ".tar.gz";
            }
            success = moduleManager.backupModule(moduleName, path);
            message = "Backup created: " + path;
        } else {
            Response resp;
            resp.setError(400, "Unknown action: " + action);
            return resp;
        }
        
        if (!success) {
            Response resp;
            resp.setError(500, "Action failed: " + action);
            return resp;
        }
        
        Response resp;
        resp.setSuccess({
            {"module", moduleName},
            {"action", action},
            {"status", "success"},
            {"message", message}
        });
        return resp;
        
    } catch (const std::exception& e) {
        Response resp;
        resp.setError(500, std::string("Action failed: ") + e.what());
        return resp;
    }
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

} // namespace stratos::web
