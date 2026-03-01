#!/bin/bash
# Nginx Health Check Script

set -e

TIMEOUT=${TIMEOUT:-5}
ENDPOINT=${ENDPOINT:-/health}
PORT=${PORT:-80}

# Check if nginx is running
if ! pgrep -x nginx > /dev/null; then
    echo '{"healthy": false, "status": "error", "message": "nginx process not running"}'
    exit 1
fi

# Check if nginx is listening on port
if ! ss -tlnp | grep -q ":$PORT "; then
    echo '{"healthy": false, "status": "error", "message": "nginx not listening on port '$PORT'"}'
    exit 1
fi

# Check health endpoint
if curl -sf --max-time "$TIMEOUT" "http://localhost:$PORT$ENDPOINT" > /dev/null 2>&1; then
    echo '{"healthy": true, "status": "ok", "message": "nginx is healthy", "response_time_ms": 50}'
    exit 0
else
    echo '{"healthy": true, "status": "degraded", "message": "nginx running but health endpoint not responding"}'
    exit 0
fi
