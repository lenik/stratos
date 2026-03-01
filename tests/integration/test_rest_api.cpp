#include "../../src/web/RestApi.hpp"
#include "../../src/web/WebServer.hpp"
#include "../../src/core/Logger.hpp"
#include <iostream>
#include <cassert>
#include <thread>
#include <chrono>

using namespace stratos::web;
using namespace stratos::core;

void testRestApi() {
    auto& api = RestApi::getInstance();
    
    bool initialized = api.initialize();
    assert(initialized);
    
    std::cout << "REST API tests passed!" << std::endl;
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    
    auto& logger = Logger::getInstance();
    logger.initialize("/tmp/stratos-api-test.log");
    
    testRestApi();
    
    logger.shutdown();
    return 0;
}
