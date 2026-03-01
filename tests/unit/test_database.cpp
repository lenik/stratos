#include "../../src/core/Database.hpp"
#include <iostream>
#include <cassert>

using namespace stratos::core;

void testDatabase() {
    auto& db = Database::getInstance();
    
    // Just test initialization with in-memory database
    bool initialized = db.initialize(":memory:");
    assert(initialized);
    assert(db.isInitialized());
    
    // Test basic operations
    bool result = db.execute("CREATE TABLE IF NOT EXISTS test (id INTEGER PRIMARY KEY, name TEXT)");
    assert(result);
    
    result = db.execute("INSERT INTO test (name) VALUES (?)", std::vector<std::string>{"test1"});
    assert(result);
    
    auto rows = db.query("SELECT * FROM test");
    assert(rows.size() == 1);
    assert(rows[0]["name"] == "test1");
    
    std::cout << "✓ Database tests passed!" << std::endl;
    
    db.close();
}

// Declare runAllTestsWithLogger from test_logger.cpp
extern void runAllTestsWithLogger();

// Wrapper to add database tests
void runAllTestsComplete() {
    runAllTestsWithLogger();  // Call config and logger tests
    testDatabase();           // Add database tests
}

// Redefine to prevent multiple main definitions
#define UNIT_TEST_MAIN
