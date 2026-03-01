# Stratos Module Testing Specification

## 1. Overview

This specification defines the testing framework and requirements for Stratos modules. All modules must pass comprehensive testing in a Docker sandbox environment before deployment to production systems.

## 2. Testing Architecture

### 2.1 Test Environment

```mermaid
graph TB
    subgraph Host [Stratos Host]
        A[Test Runner]
        B[Test Orchestrator]
    end
    
    subgraph Docker [Docker Sandbox]
        C[strato-sandbox:bullseye]
        D[Module Under Test]
        E[Test Fixtures]
        F[Mock Services]
    end
    
    subgraph External [External Mocks]
        G[Mock DNS Server]
        H[Mock CA Server]
        I[Mock Cloud APIs]
    end
    
    A --> B
    B --> C
    C --> D
    C --> E
    C --> F
    F --> G
    F --> H
    F --> I
```

### 2.2 Docker Sandbox Image

```dockerfile
# strato-sandbox:bullseye
FROM debian:bullseye-slim

# Install base dependencies
RUN apt-get update && apt-get install -y \
    bash \
    curl \
    wget \
    jq \
    openssl \
    ca-certificates \
    gnupg \
    lsb-release \
    python3 \
    python3-pip \
    && rm -rf /var/lib/apt/lists/*

# Install testing tools
RUN pip3 install pytest pytest-json-report requests-mock

# Create strato user
RUN useradd -m -s /bin/bash strato
USER strato
WORKDIR /home/strato

# Expose test ports
EXPOSE 8080-8090  # HTTP test ports
EXPOSE 8440-8450  # HTTPS test ports
EXPOSE 5353       # DNS test port
EXPOSE 3306-3310  # Database test ports
EXPOSE 5432-5436  # PostgreSQL test ports

# Health check
HEALTHCHECK --interval=30s --timeout=10s --start-period=5s --retries=3 \
    CMD bash -c "echo 'Sandbox healthy'"

ENTRYPOINT ["/entrypoint.sh"]
```

### 2.3 Test Directory Structure

```
modules/
└── nginx/
    └── tests/
        ├── Dockerfile.sandbox          # Sandbox-specific overrides
        ├── docker-compose.yml          # Test orchestration
        ├── run-tests.sh                # Test runner script
        ├── fixtures/                   # Test data and configurations
        │   ├── configs/
        │   ├── certificates/
        │   ├── webroot/
        │   └── expected/
        ├── unit/                       # Unit tests
        │   ├── test_config.py
        │   ├── test_handler.py
        │   └── test_utils.py
        ├── integration/                # Integration tests
        │   ├── test_http_server.py
        │   ├── test_ssl.py
        │   ├── test_reverse_proxy.py
        │   └── test_load_balancer.py
        ├── e2e/                        # End-to-end tests
        │   ├── test_deployment.py
        │   ├── test_lifecycle.py
        │   └── test_backup_restore.py
        └── reports/                    # Test reports (generated)
            ├── junit.xml
            ├── coverage.html
            └── results.json
```

## 3. Test Framework

### 3.1 Test Base Class

```python
# tests/base.py
import pytest
import docker
import requests
import time
from typing import Dict, Any, Optional
from dataclasses import dataclass

@dataclass
class TestContext:
    container: docker.models.containers.Container
    module_name: str
    module_version: str
    config: Dict[str, Any]
    base_url: str
    admin_token: str

class StratoModuleTest:
    """Base class for all Stratos module tests"""
    
    module_name: str = ""
    module_version: str = ""
    sandbox_image: str = "strato-sandbox:bullseye"
    
    @pytest.fixture(scope="class")
    def test_context(self) -> TestContext:
        """Set up test environment"""
        client = docker.from_env()
        
        # Start sandbox container
        container = client.containers.run(
            self.sandbox_image,
            detach=True,
            remove=True,
            ports={
                '8080/tcp': None,  # Dynamic port mapping
                '8443/tcp': None,
            },
            environment={
                'MODULE_NAME': self.module_name,
                'MODULE_VERSION': self.module_version,
                'TEST_MODE': 'true',
            },
            volumes={
                self.get_module_path(): {
                    'bind': '/module',
                    'mode': 'ro'
                },
                self.get_fixtures_path(): {
                    'bind': '/fixtures',
                    'mode': 'ro'
                }
            }
        )
        
        # Wait for container to be ready
        time.sleep(5)
        
        # Get mapped ports
        base_url = f"http://localhost:{container.ports['8080/tcp'][0]['HostPort']}"
        
        ctx = TestContext(
            container=container,
            module_name=self.module_name,
            module_version=self.module_version,
            config=self.get_default_config(),
            base_url=base_url,
            admin_token=self.get_admin_token()
        )
        
        yield ctx
        
        # Cleanup
        container.stop(timeout=5)
    
    def get_module_path(self) -> str:
        """Get path to module directory"""
        raise NotImplementedError()
    
    def get_fixtures_path(self) -> str:
        """Get path to test fixtures"""
        return os.path.join(
            os.path.dirname(__file__),
            'fixtures'
        )
    
    def get_default_config(self) -> Dict[str, Any]:
        """Get default module configuration"""
        return {}
    
    def get_admin_token(self) -> str:
        """Get admin authentication token"""
        return "test-token"
```

### 3.2 Test Utilities

```python
# tests/utils.py
import subprocess
import json
import time
from typing import Dict, Any, Optional
import requests

class ModuleTestUtils:
    """Utility functions for module testing"""
    
    @staticmethod
    def run_script(container, script_name: str, 
                   args: list = None) -> Dict[str, Any]:
        """Run module script in container"""
        cmd = [f"/module/scripts/{script_name}"]
        if args:
            cmd.extend(args)
        
        exit_code, output = container.exec_run(cmd, demux=True)
        
        stdout = output[0].decode('utf-8') if output[0] else ""
        stderr = output[1].decode('utf-8') if output[1] else ""
        
        try:
            result = json.loads(stdout)
        except json.JSONDecodeError:
            result = {"raw_output": stdout}
        
        return {
            "exit_code": exit_code,
            "result": result,
            "stderr": stderr
        }
    
    @staticmethod
    def wait_for_health(container, timeout: int = 60, 
                       interval: int = 2) -> bool:
        """Wait for module to become healthy"""
        start_time = time.time()
        
        while time.time() - start_time < timeout:
            result = ModuleTestUtils.run_script(
                container, 
                'health-check.sh'
            )
            
            if result["exit_code"] == 0:
                return True
            
            time.sleep(interval)
        
        return False
    
    @staticmethod
    def check_port_open(host: str, port: int, 
                       timeout: int = 5) -> bool:
        """Check if TCP port is open"""
        import socket
        
        try:
            sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            sock.settimeout(timeout)
            result = sock.connect_ex((host, port))
            sock.close()
            return result == 0
        except:
            return False
    
    @staticmethod
    def assert_http_response(url: str, expected_status: int = 200,
                            method: str = "GET", 
                            headers: Dict = None,
                            data: Any = None) -> requests.Response:
        """Make HTTP request and assert status code"""
        response = requests.request(
            method=method,
            url=url,
            headers=headers,
            json=data if isinstance(data, dict) else None,
            data=data if isinstance(data, str) else None,
            verify=False  # For self-signed certs in tests
        )
        
        assert response.status_code == expected_status, \
            f"Expected status {expected_status}, got {response.status_code}"
        
        return response
```

## 4. Unit Tests

### 4.1 Configuration Tests

```python
# tests/unit/test_config.py
import pytest
import json
from pathlib import Path

class TestNginxConfiguration:
    """Test nginx configuration validation"""
    
    def test_valid_config(self, test_context):
        """Test that valid configuration is accepted"""
        config = {
            "worker_processes": "auto",
            "worker_connections": 1024,
            "keepalive_timeout": 65,
            "gzip": True
        }
        
        result = ModuleTestUtils.run_script(
            test_context.container,
            "validate-config.sh",
            [json.dumps(config)]
        )
        
        assert result["exit_code"] == 0
        assert result["result"]["valid"] is True
    
    def test_invalid_worker_processes(self, test_context):
        """Test that invalid worker_processes is rejected"""
        config = {
            "worker_processes": -1,  # Invalid
            "worker_connections": 1024
        }
        
        result = ModuleTestUtils.run_script(
            test_context.container,
            "validate-config.sh",
            [json.dumps(config)]
        )
        
        assert result["exit_code"] != 0
        assert "worker_processes" in result["result"]["error"]
    
    def test_schema_validation(self, test_context):
        """Test configuration against JSON schema"""
        schema = Path("/module/config/schema.json").read_text()
        schema_dict = json.loads(schema)
        
        # Test valid config
        valid_config = {
            "worker_processes": 4,
            "worker_connections": 2048
        }
        
        from jsonschema import validate
        validate(instance=valid_config, schema=schema_dict)
        
        # Test invalid config
        invalid_config = {
            "worker_processes": "invalid"  # Should be integer or "auto"
        }
        
        from jsonschema import ValidationError
        with pytest.raises(ValidationError):
            validate(instance=invalid_config, schema=schema_dict)
```

### 4.2 Script Tests

```python
# tests/unit/test_scripts.py
import pytest
import os

class TestModuleScripts:
    """Test module scripts exist and are executable"""
    
    def test_all_scripts_exist(self, test_context):
        """Verify all required scripts exist"""
        required_scripts = [
            "install.sh",
            "uninstall.sh",
            "deploy.sh",
            "reload.sh",
            "restart.sh",
            "start.sh",
            "stop.sh",
            "pause.sh",
            "resume.sh",
            "health-check.sh",
            "backup.sh",
            "restore.sh",
            "web-access.sh",
            "firewall.sh",
            "metrics.sh"
        ]
        
        scripts_dir = Path("/module/scripts")
        
        for script in required_scripts:
            script_path = scripts_dir / script
            assert script_path.exists(), f"Script {script} not found"
            assert os.access(script_path, os.X_OK), \
                f"Script {script} is not executable"
    
    def test_install_script_syntax(self, test_context):
        """Test install.sh has valid bash syntax"""
        result = test_context.container.exec_run(
            "bash -n /module/scripts/install.sh"
        )
        assert result.exit_code == 0, \
            f"Syntax error in install.sh: {result.output}"
    
    def test_scripts_use_strict_mode(self, test_context):
        """Verify scripts use strict mode"""
        scripts_dir = Path("/module/scripts")
        
        for script in scripts_dir.glob("*.sh"):
            content = script.read_text()
            assert "set -e" in content, \
                f"Script {script.name} missing 'set -e'"
            assert "set -u" in content, \
                f"Script {script.name} missing 'set -u'"
```

## 5. Integration Tests

### 5.1 HTTP Server Tests

```python
# tests/integration/test_http_server.py
import pytest
import requests
from tests.base import StratoModuleTest
from tests.utils import ModuleTestUtils

class TestNginxHTTPServer(StratoModuleTest):
    """Integration tests for nginx HTTP server"""
    
    module_name = "nginx"
    module_version = "1.25.3"
    
    def get_default_config(self):
        return {
            "worker_processes": 1,
            "worker_connections": 1024,
            "listen_port": 8080,
            "document_root": "/fixtures/webroot"
        }
    
    def test_server_starts(self, test_context):
        """Test that nginx starts successfully"""
        # Run start script
        result = ModuleTestUtils.run_script(
            test_context.container,
            "start.sh"
        )
        
        assert result["exit_code"] == 0, \
            f"Start failed: {result['stderr']}"
        
        # Wait for health check
        assert ModuleTestUtils.wait_for_health(
            test_context.container,
            timeout=30
        )
    
    def test_serve_static_content(self, test_context):
        """Test serving static files"""
        # Start server
        ModuleTestUtils.run_script(test_context.container, "start.sh")
        ModuleTestUtils.wait_for_health(test_context.container)
        
        # Test index.html
        response = ModuleTestUtils.assert_http_response(
            f"{test_context.base_url}/index.html",
            expected_status=200
        )
        
        assert "Welcome" in response.text
    
    def test_404_handling(self, test_context):
        """Test 404 error handling"""
        ModuleTestUtils.run_script(test_context.container, "start.sh")
        ModuleTestUtils.wait_for_health(test_context.container)
        
        response = ModuleTestUtils.assert_http_response(
            f"{test_context.base_url}/nonexistent.html",
            expected_status=404
        )
        
        assert "404" in response.text
    
    def test_gzip_compression(self, test_context):
        """Test gzip compression"""
        ModuleTestUtils.run_script(test_context.container, "start.sh")
        ModuleTestUtils.wait_for_health(test_context.container)
        
        response = requests.get(
            f"{test_context.base_url}/large-file.txt",
            headers={"Accept-Encoding": "gzip"}
        )
        
        assert response.status_code == 200
        assert "gzip" in response.headers.get("Content-Encoding", "")
    
    def test_keepalive_connections(self, test_context):
        """Test keep-alive connections"""
        ModuleTestUtils.run_script(test_context.container, "start.sh")
        ModuleTestUtils.wait_for_health(test_context.container)
        
        session = requests.Session()
        
        # Make multiple requests on same connection
        for i in range(5):
            response = session.get(f"{test_context.base_url}/index.html")
            assert response.status_code == 200
        
        session.close()
```

### 5.2 SSL/TLS Tests

```python
# tests/integration/test_ssl.py
import pytest
import ssl
import socket
from tests.base import StratoModuleTest
from tests.utils import ModuleTestUtils

class TestNginxSSL(StratoModuleTest):
    """Integration tests for SSL/TLS"""
    
    module_name = "nginx"
    
    def get_default_config(self):
        return {
            "worker_processes": 1,
            "ssl_enabled": True,
            "ssl_certificate": "/fixtures/certificates/test.crt",
            "ssl_certificate_key": "/fixtures/certificates/test.key",
            "ssl_protocols": ["TLSv1.2", "TLSv1.3"],
            "listen_port_https": 8443
        }
    
    def test_ssl_handshake(self, test_context):
        """Test SSL handshake succeeds"""
        ModuleTestUtils.run_script(test_context.container, "start.sh")
        ModuleTestUtils.wait_for_health(test_context.container)
        
        # Get HTTPS port
        https_port = test_context.container.ports['8443/tcp'][0]['HostPort']
        https_url = f"https://localhost:{https_port}"
        
        # Test SSL handshake
        context = ssl.create_default_context()
        context.check_hostname = False
        context.verify_mode = ssl.CERT_NONE
        
        conn = socket.create_connection(("localhost", int(https_port)))
        with context.wrap_socket(conn, server_hostname="localhost") as ssock:
            assert ssock.version() in ["TLSv1.2", "TLSv1.3"]
    
    def test_tls_1_2_supported(self, test_context):
        """Test TLS 1.2 is supported"""
        ModuleTestUtils.run_script(test_context.container, "start.sh")
        ModuleTestUtils.wait_for_health(test_context.container)
        
        https_port = test_context.container.ports['8443/tcp'][0]['HostPort']
        
        context = ssl.SSLContext(ssl.PROTOCOL_TLS_CLIENT)
        context.check_hostname = False
        context.verify_mode = ssl.CERT_NONE
        context.maximum_version = ssl.TLSVersion.TLSv1_2
        
        conn = socket.create_connection(("localhost", int(https_port)))
        with context.wrap_socket(conn, server_hostname="localhost") as ssock:
            assert ssock.version() == "TLSv1.2"
    
    def test_tls_1_3_supported(self, test_context):
        """Test TLS 1.3 is supported"""
        ModuleTestUtils.run_script(test_context.container, "start.sh")
        ModuleTestUtils.wait_for_health(test_context.container)
        
        https_port = test_context.container.ports['8443/tcp'][0]['HostPort']
        
        context = ssl.SSLContext(ssl.PROTOCOL_TLS_CLIENT)
        context.check_hostname = False
        context.verify_mode = ssl.CERT_NONE
        context.minimum_version = ssl.TLSVersion.TLSv1_3
        
        conn = socket.create_connection(("localhost", int(https_port)))
        with context.wrap_socket(conn, server_hostname="localhost") as ssock:
            assert ssock.version() == "TLSv1.3"
    
    def test_http_to_https_redirect(self, test_context):
        """Test HTTP to HTTPS redirect"""
        # Configure redirect
        config = test_context.config.copy()
        config["redirect_http_to_https"] = True
        
        ModuleTestUtils.run_script(
            test_context.container,
            "deploy.sh",
            [json.dumps(config)]
        )
        
        # Test redirect
        http_port = test_context.container.ports['8080/tcp'][0]['HostPort']
        
        response = requests.get(
            f"http://localhost:{http_port}/",
            allow_redirects=False
        )
        
        assert response.status_code == 301
        assert response.headers["Location"].startswith("https://")
```

### 5.3 Reverse Proxy Tests

```python
# tests/integration/test_reverse_proxy.py
import pytest
from tests.base import StratoModuleTest
from tests.utils import ModuleTestUtils

class TestNginxReverseProxy(StratoModuleTest):
    """Integration tests for reverse proxy functionality"""
    
    module_name = "nginx"
    
    def get_default_config(self):
        return {
            "worker_processes": 1,
            "reverse_proxy": {
                "enabled": True,
                "backend_url": "http://backend:8000",
                "proxy_timeout": 30,
                "proxy_connect_timeout": 10
            }
        }
    
    def test_proxy_request(self, test_context):
        """Test reverse proxy forwards requests"""
        # Start backend service mock
        test_context.container.exec_run(
            "python3 -m http.server 8000 &",
            detach=True
        )
        
        # Deploy nginx with proxy config
        ModuleTestUtils.run_script(
            test_context.container,
            "deploy.sh",
            [json.dumps(test_context.config)]
        )
        
        ModuleTestUtils.wait_for_health(test_context.container)
        
        # Test proxy
        response = ModuleTestUtils.assert_http_response(
            f"{test_context.base_url}/api/test",
            expected_status=200
        )
        
        assert "Backend Response" in response.text
    
    def test_proxy_headers(self, test_context):
        """Test proxy headers are set correctly"""
        # Start backend that echoes headers
        test_context.container.exec_run(
            "python3 /fixtures/backend_echo_headers.py 8000 &",
            detach=True
        )
        
        ModuleTestUtils.run_script(
            test_context.container,
            "deploy.sh",
            [json.dumps(test_context.config)]
        )
        
        ModuleTestUtils.wait_for_health(test_context.container)
        
        response = requests.get(f"{test_context.base_url}/headers")
        headers = response.json()
        
        assert "X-Real-IP" in headers
        assert "X-Forwarded-For" in headers
        assert "X-Forwarded-Proto" in headers
```

## 6. End-to-End Tests

### 6.1 Deployment Tests

```python
# tests/e2e/test_deployment.py
import pytest
import time
from tests.base import StratoModuleTest
from tests.utils import ModuleTestUtils

class TestNginxDeployment(StratoModuleTest):
    """End-to-end deployment tests"""
    
    module_name = "nginx"
    
    def test_full_deployment_lifecycle(self, test_context):
        """Test complete deployment lifecycle"""
        ctx = test_context
        
        # 1. Install
        result = ModuleTestUtils.run_script(ctx.container, "install.sh")
        assert result["exit_code"] == 0
        time.sleep(2)
        
        # 2. Configure
        config = {
            "worker_processes": 1,
            "listen_port": 8080,
            "document_root": "/fixtures/webroot"
        }
        result = ModuleTestUtils.run_script(
            ctx.container,
            "deploy.sh",
            [json.dumps(config)]
        )
        assert result["exit_code"] == 0
        time.sleep(2)
        
        # 3. Start
        result = ModuleTestUtils.run_script(ctx.container, "start.sh")
        assert result["exit_code"] == 0
        assert ModuleTestUtils.wait_for_health(ctx.container, timeout=30)
        
        # 4. Verify running
        response = ModuleTestUtils.assert_http_response(
            f"{ctx.base_url}/index.html"
        )
        assert response.status_code == 200
        
        # 5. Reload
        result = ModuleTestUtils.run_script(ctx.container, "reload.sh")
        assert result["exit_code"] == 0
        time.sleep(2)
        
        # 6. Stop
        result = ModuleTestUtils.run_script(ctx.container, "stop.sh")
        assert result["exit_code"] == 0
        time.sleep(2)
        
        # 7. Verify stopped
        assert not ModuleTestUtils.check_port_open("localhost", 8080)
        
        # 8. Start again
        result = ModuleTestUtils.run_script(ctx.container, "start.sh")
        assert result["exit_code"] == 0
        assert ModuleTestUtils.wait_for_health(ctx.container, timeout=30)
        
        # 9. Pause
        result = ModuleTestUtils.run_script(ctx.container, "pause.sh")
        assert result["exit_code"] == 0
        
        # 10. Resume
        result = ModuleTestUtils.run_script(ctx.container, "resume.sh")
        assert result["exit_code"] == 0
        assert ModuleTestUtils.wait_for_health(ctx.container, timeout=30)
        
        # 11. Uninstall
        result = ModuleTestUtils.run_script(ctx.container, "uninstall.sh")
        assert result["exit_code"] == 0
    
    def test_deploy_with_domain_and_ssl(self, test_context):
        """Test deployment with domain and SSL certificate"""
        ctx = test_context
        
        # Mock domain DNS setup
        test_context.container.exec_run(
            "echo '127.0.0.1 test.example.com' >> /etc/hosts"
        )
        
        # Deploy with SSL
        config = {
            "domain": "test.example.com",
            "webroot": "/fixtures/webroot",
            "ssl_enabled": True,
            "ssl_certificate": "/fixtures/certificates/test.crt",
            "ssl_certificate_key": "/fixtures/certificates/test.key"
        }
        
        result = ModuleTestUtils.run_script(
            ctx.container,
            "deploy.sh",
            [json.dumps(config)]
        )
        assert result["exit_code"] == 0
        
        assert ModuleTestUtils.wait_for_health(ctx.container, timeout=30)
        
        # Test HTTPS
        https_port = ctx.container.ports['8443/tcp'][0]['HostPort']
        response = ModuleTestUtils.assert_http_response(
            f"https://localhost:{https_port}/",
            expected_status=200
        )
        assert "Welcome" in response.text
```

### 6.2 Backup & Restore Tests

```python
# tests/e2e/test_backup_restore.py
import pytest
import os
from pathlib import Path
from tests.base import StratoModuleTest
from tests.utils import ModuleTestUtils

class TestBackupRestore(StratoModuleTest):
    """Backup and restore tests"""
    
    module_name = "nginx"
    
    def test_backup_and_restore(self, test_context):
        """Test backup and restore functionality"""
        ctx = test_context
        
        # 1. Deploy module
        ModuleTestUtils.run_script(ctx.container, "install.sh")
        ModuleTestUtils.run_script(
            ctx.container,
            "deploy.sh",
            [json.dumps(ctx.config)]
        )
        ModuleTestUtils.run_script(ctx.container, "start.sh")
        ModuleTestUtils.wait_for_health(ctx.container)
        
        # 2. Create some data
        test_content = "Test backup data"
        ctx.container.exec_run(
            f"echo '{test_content}' > /var/www/test.txt"
        )
        
        # 3. Create backup
        backup_dir = "/tmp/backups"
        ctx.container.exec_run(f"mkdir -p {backup_dir}")
        
        result = ModuleTestUtils.run_script(
            ctx.container,
            "backup.sh",
            [backup_dir]
        )
        assert result["exit_code"] == 0
        
        backup_file = result["result"]["backup_file"]
        assert os.path.exists(backup_file)
        
        # 4. Modify data
        ctx.container.exec_run(
            "echo 'Modified data' > /var/www/test.txt"
        )
        
        # 5. Stop module
        ModuleTestUtils.run_script(ctx.container, "stop.sh")
        
        # 6. Restore from backup
        result = ModuleTestUtils.run_script(
            ctx.container,
            "restore.sh",
            [backup_file]
        )
        assert result["exit_code"] == 0
        
        # 7. Start module
        ModuleTestUtils.run_script(ctx.container, "start.sh")
        ModuleTestUtils.wait_for_health(ctx.container)
        
        # 8. Verify restored data
        exit_code, output = ctx.container.exec_run(
            "cat /var/www/test.txt"
        )
        assert test_content in output.decode('utf-8')
```

### 6.3 Health Check Tests

```python
# tests/e2e/test_health_check.py
import pytest
from tests.base import StratoModuleTest
from tests.utils import ModuleTestUtils

class TestHealthChecks(StratoModuleTest):
    """Health check tests"""
    
    module_name = "nginx"
    
    def test_health_check_running(self, test_context):
        """Test health check when running"""
        ModuleTestUtils.run_script(test_context.container, "start.sh")
        ModuleTestUtils.wait_for_health(test_context.container)
        
        result = ModuleTestUtils.run_script(
            test_context.container,
            "health-check.sh"
        )
        
        assert result["exit_code"] == 0
        assert result["result"]["healthy"] is True
        assert "uptime" in result["result"]
        assert "connections" in result["result"]
    
    def test_health_check_stopped(self, test_context):
        """Test health check when stopped"""
        ModuleTestUtils.run_script(test_context.container, "stop.sh")
        
        result = ModuleTestUtils.run_script(
            test_context.container,
            "health-check.sh"
        )
        
        assert result["exit_code"] != 0
        assert result["result"]["healthy"] is False
    
    def test_health_check_failure_detection(self, test_context):
        """Test that health check detects failures"""
        ModuleTestUtils.run_script(test_context.container, "start.sh")
        ModuleTestUtils.wait_for_health(test_context.container)
        
        # Simulate failure by removing config
        test_context.container.exec_run(
            "rm -f /etc/nginx/nginx.conf"
        )
        
        result = ModuleTestUtils.run_script(
            test_context.container,
            "health-check.sh"
        )
        
        assert result["exit_code"] != 0
        assert result["result"]["healthy"] is False
        assert "error" in result["result"]
```

## 7. Test Execution

### 7.1 Test Runner Script

```bash
#!/bin/bash
# tests/run-tests.sh

set -e

MODULE_NAME="${1:-nginx}"
TEST_TYPE="${2:-all}"  # unit, integration, e2e, all
REPORT_DIR="reports"

echo "Running tests for module: $MODULE_NAME"
echo "Test type: $TEST_TYPE"

# Build sandbox image
docker build -t strato-sandbox:bullseye ../..

# Run tests
pytest \
    --junitxml="$REPORT_DIR/junit.xml" \
    --html="$REPORT_DIR/report.html" \
    --json-report \
    --json-report-file="$REPORT_DIR/results.json" \
    --cov=../../scripts \
    --cov-report=html:"$REPORT_DIR/coverage" \
    "tests/$TEST_TYPE" \
    || exit 1

# Generate summary
python generate_summary.py "$REPORT_DIR"

echo "Tests completed. Reports in $REPORT_DIR"
```

### 7.2 Docker Compose for Testing

```yaml
# tests/docker-compose.yml
version: '3.8'

services:
  test-runner:
    build:
      context: .
      dockerfile: Dockerfile.test
    volumes:
      - .:/tests
      - ../:/module
      - ./reports:/reports
    environment:
      - MODULE_NAME=nginx
      - PYTEST_ARGS=--verbose
    depends_on:
      - mock-dns
      - mock-ca
  
  mock-dns:
    image: strato-mock-dns:latest
    ports:
      - "5353:53"
  
  mock-ca:
    image: strato-mock-ca:latest
    ports:
      - "8440:443"
  
  mock-backend:
    image: strato-mock-backend:latest
    ports:
      - "8000:8000"
```

### 7.3 CI/CD Integration

```yaml
# .github/workflows/module-tests.yml
name: Module Tests

on:
  push:
    paths:
      - 'modules/**'
  pull_request:
    paths:
      - 'modules/**'

jobs:
  test:
    runs-on: ubuntu-latest
    
    strategy:
      matrix:
        module: [nginx, apache, postgresql, mysql, bind, powerdns]
    
    steps:
      - uses: actions/checkout@v3
      
      - name: Set up Docker
        uses: docker/setup-buildx-action@v2
      
      - name: Build sandbox image
        run: |
          docker build -t strato-sandbox:bullseye .
      
      - name: Run module tests
        run: |
          cd modules/${{ matrix.module }}/tests
          ./run-tests.sh
      
      - name: Upload test reports
        uses: actions/upload-artifact@v3
        if: always()
        with:
          name: test-reports-${{ matrix.module }}
          path: modules/${{ matrix.module }}/tests/reports/
```

## 8. Test Coverage Requirements

| Test Type | Minimum Coverage |
|-----------|-----------------|
| Unit Tests | 80% |
| Integration Tests | 70% |
| E2E Tests | Critical paths only |

### 8.1 Coverage Report Example

```
Name                           Stmts   Miss  Cover
--------------------------------------------------
scripts/install.sh                45      3    93%
scripts/uninstall.sh              32      2    94%
scripts/deploy.sh                 78      5    94%
scripts/health-check.sh           56      4    93%
scripts/backup.sh                 67      8    88%
scripts/restore.sh                71      6    92%
scripts/firewall.sh               43      3    93%
--------------------------------------------------
TOTAL                            392     31    92%
```

## 9. Test Data Management

### 9.1 Test Fixtures

```python
# tests/fixtures/__init__.py
import os
from pathlib import Path

FIXTURES_DIR = Path(__file__).parent

def get_fixture_path(name: str) -> Path:
    """Get path to fixture file"""
    return FIXTURES_DIR / name

def load_fixture(name: str) -> str:
    """Load fixture file content"""
    return (FIXTURES_DIR / name).read_text()

# Example fixtures
SSL_CERTIFICATE = load_fixture('certificates/test.crt')
SSL_KEY = load_fixture('certificates/test.key')
NGINX_CONFIG = load_fixture('configs/nginx.conf')
```

### 9.2 Mock Services

```python
# tests/fixtures/mock_ca_server.py
from http.server import HTTPServer, BaseHTTPRequestHandler
import json

class MockCAHandler(BaseHTTPRequestHandler):
    """Mock Certificate Authority for testing"""
    
    def do_POST(self):
        if self.path == '/acme/new-order':
            self.send_response(201)
            self.send_header('Content-Type', 'application/json')
            self.end_headers()
            
            response = {
                "status": "pending",
                "finalize": "https://mock-ca/acme/finalize/123",
                "authorizations": ["https://mock-ca/acme/authz/123"]
            }
            
            self.wfile.write(json.dumps(response).encode())
        
        elif self.path.startswith('/acme/challenge/'):
            self.send_response(200)
            self.send_header('Content-Type', 'application/json')
            self.end_headers()
            
            response = {
                "status": "valid",
                "type": "http-01"
            }
            
            self.wfile.write(json.dumps(response).encode())

if __name__ == '__main__':
    server = HTTPServer(('localhost', 8440), MockCAHandler)
    server.serve_forever()
```

## 10. Test Reporting

### 10.1 Test Report Structure

```json
{
  "module": "nginx",
  "version": "1.25.3",
  "test_date": "2025-03-01T10:30:00Z",
  "total_tests": 45,
  "passed": 43,
  "failed": 2,
  "skipped": 0,
  "coverage": {
    "overall": 92.5,
    "unit": 95.2,
    "integration": 90.1,
    "e2e": 88.7
  },
  "duration_seconds": 342,
  "tests": [
    {
      "name": "test_server_starts",
      "status": "passed",
      "duration": 5.2,
      "output": ""
    },
    {
      "name": "test_ssl_handshake",
      "status": "failed",
      "duration": 3.1,
      "error": "AssertionError: Expected TLSv1.3"
    }
  ],
  "recommendations": [
    "Fix SSL handshake test failure",
    "Improve E2E test coverage"
  ]
}
```

## 11. Continuous Testing

All modules must pass automated testing before:
- Merging to main branch
- Release builds
- Production deployment

Test gates:
1. Unit tests must pass (100% required)
2. Integration tests must pass (≥95% required)
3. Code coverage ≥80%
4. No critical security issues
5. All scripts pass syntax validation
