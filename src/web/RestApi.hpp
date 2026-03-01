#ifndef STRATOS_WEB_RESTAPI_HPP
#define STRATOS_WEB_RESTAPI_HPP

#include "stratos/web/WebServer.hpp"

namespace stratos::web {

class RestApi {
public:
    static RestApi& getInstance();
    bool initialize();
    void registerRoutes();
    
private:
    RestApi() = default;
};

} // namespace stratos::web

#endif
