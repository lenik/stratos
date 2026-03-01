#ifndef STRATOS_WEB_RESTAPI_HPP
#define STRATOS_WEB_RESTAPI_HPP

#include "WebServer.hpp"

namespace stratos::web {

class RestApi {
public:
    static RestApi& getInstance();
    bool initialize();
    void registerRoutes();
    
private:
    RestApi() = default;
    
    // Handler methods
    Response handleHealth(const Request& req);
    Response handleStatus(const Request& req);
    Response handleListDomains(const Request& req);
    Response handleCreateDomain(const Request& req);
    Response handleGetDomain(const Request& req);
    Response handleUpdateDomain(const Request& req);
    Response handleDeleteDomain(const Request& req);
    Response handleListCertificates(const Request& req);
    Response handleCreateCertificate(const Request& req);
    Response handleListVMs(const Request& req);
    Response handleCreateVM(const Request& req);
    Response handleListModules(const Request& req);
    Response handleGetModule(const Request& req);
    Response handleModuleAction(const Request& req);
    Response methodNotAllowed();
    std::string getCurrentTimestamp();
};

} // namespace stratos::web

#endif
