#include "../../src/core/Configuration.hpp"
#include "../../src/core/Logger.hpp"
#include <iostream>
#include <cassert>

using namespace stratos::core;

void testConfiguration() {
    auto& config = Configuration::getInstance();
    
    // Test with default values
    std::string value = config.getString("test", "key", "default");
    assert(value == "default");
    
    int intVal = config.getInt("test", "int_key", 42);
    assert(intVal == 42);
    
    bool boolVal = config.getBool("test", "bool_key", true);
    assert(boolVal == true);
    
    std::cout << "✓ Configuration tests passed!" << std::endl;
}

void runAllTests() {
    testConfiguration();
}

// Declare the complete test suite runner
extern void runAllTestsComplete();

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    
    std::cout << "Running Stratos Core Unit Tests..." << std::endl;
    std::cout << "=====================================" << std::endl;
    
    // Initialize logger first
    auto& logger = Logger::getInstance();
    logger.initialize("/tmp/stratos-test.log");
    
    // Run all tests
    runAllTestsComplete();
    
    logger.shutdown();
    
    std::cout << "=====================================" << std::endl;
    std::cout << "All tests completed successfully!" << std::endl;
    return 0;
}
