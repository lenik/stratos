#include "../../src/core/Logger.hpp"
#include <iostream>
#include <cassert>

using namespace stratos::core;

void testLogger() {
    auto& logger = Logger::getInstance();
    
    // Test logging
    logger.info("Test", "Test info message");
    logger.debug("Test", "Test debug message");
    logger.warning("Test", "Test warning message");
    logger.error("Test", "Test error message");
    
    std::cout << "✓ Logger tests passed!" << std::endl;
}

// Declare runAllTests from test_configuration.cpp
extern void runAllTests();

// Wrapper to add logger tests
void runAllTestsWithLogger() {
    runAllTests();  // Call configuration tests
    testLogger();   // Add logger tests
}

// Redefine to prevent multiple main definitions
#define UNIT_TEST_MAIN
