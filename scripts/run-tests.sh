#!/bin/bash
# Stratos Module Test Runner
# Runs all module tests in Docker sandbox

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"
TEST_DIR="$PROJECT_ROOT/tests"
RESULTS_DIR="$PROJECT_ROOT/test-results"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo "======================================"
echo "Stratos Module Test Runner"
echo "======================================"

# Create results directory
mkdir -p "$RESULTS_DIR"

# Parse arguments
MODULE_PATH=""
VERBOSE=""
KEEP_CONTAINER=""

while [[ $# -gt 0 ]]; do
    case $1 in
        --module)
            MODULE_PATH="$2"
            shift 2
            ;;
        --verbose)
            VERBOSE="-v"
            shift
            ;;
        --keep-container)
            KEEP_CONTAINER="--keep-container"
            shift
            ;;
        *)
            echo "Unknown option: $1"
            exit 1
            ;;
    esac
done

# Start test environment
echo -e "${YELLOW}Starting test environment...${NC}"

if command -v docker-compose &> /dev/null; then
    COMPOSE_CMD="docker-compose"
else
    COMPOSE_CMD="docker compose"
fi

cd "$PROJECT_ROOT/docker"
$COMPOSE_CMD -f docker-compose.test.yml up -d

# Wait for services to be ready
echo -e "${YELLOW}Waiting for services to be ready...${NC}"
sleep 10

# Check if stratos-sandbox is healthy
MAX_ATTEMPTS=30
ATTEMPT=0

while [ $ATTEMPT -lt $MAX_ATTEMPTS ]; do
    if curl -s http://localhost:8080/api/v1/health > /dev/null 2>&1; then
        echo -e "${GREEN}Stratos sandbox is ready${NC}"
        break
    fi
    
    ATTEMPT=$((ATTEMPT + 1))
    sleep 2
done

if [ $ATTEMPT -eq $MAX_ATTEMPTS ]; then
    echo -e "${RED}Failed to start stratos sandbox${NC}"
    exit 1
fi

# Run tests
echo -e "${YELLOW}Running tests...${NC}"

cd "$TEST_DIR"

if [ -n "$MODULE_PATH" ]; then
    echo "Testing module: $MODULE_PATH"
    python3 test_framework.py --module "$MODULE_PATH" $VERBOSE
    TEST_EXIT_CODE=$?
else
    echo "Running all tests..."
    python3 -m pytest $VERBOSE --cov=. --cov-report=html --cov-report=xml \
        --html="$RESULTS_DIR/report.html" \
        --junitxml="$RESULTS_DIR/junit.xml" \
        test_*.py
    TEST_EXIT_CODE=$?
fi

# Generate summary
echo ""
echo "======================================"
echo "Test Summary"
echo "======================================"

if [ $TEST_EXIT_CODE -eq 0 ]; then
    echo -e "${GREEN}✓ All tests passed${NC}"
else
    echo -e "${RED}✗ Some tests failed${NC}"
fi

echo ""
echo "Test results saved to: $RESULTS_DIR"
echo "  - HTML Report: $RESULTS_DIR/report.html"
echo "  - JUnit XML: $RESULTS_DIR/junit.xml"
echo "  - Coverage: $RESULTS_DIR/htmlcov/index.html"

# Cleanup
if [ -z "$KEEP_CONTAINER" ]; then
    echo ""
    echo -e "${YELLOW}Cleaning up test environment...${NC}"
    cd "$PROJECT_ROOT/docker"
    $COMPOSE_CMD -f docker-compose.test.yml down
fi

exit $TEST_EXIT_CODE
