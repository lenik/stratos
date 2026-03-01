#!/usr/bin/env python3
"""
Stratos Module Test Framework
Base test classes and utilities for module testing
"""

import os
import sys
import time
import json
import logging
import unittest
import subprocess
import docker
import requests
from typing import Dict, List, Optional, Any
from pathlib import Path

# Configure logging
logging.basicConfig(
    level=logging.INFO,
    format='%(asctime)s - %(name)s - %(levelname)s - %(message)s'
)
logger = logging.getLogger('stratos.tests')


class StratosTestCase(unittest.TestCase):
    """Base test case for Stratos module tests"""
    
    SANDBOX_IMAGE = 'strato-sandbox:bullseye'
    STRATO_CORE_PATH = '/opt/strato/build/stratos-core'
    STRATO_CLI_PATH = '/opt/strato/build/stratos-cli'
    
    @classmethod
    def setUpClass(cls):
        """Set up test fixtures"""
        cls.docker_client = docker.from_env()
        cls.sandbox_container = None
        cls.test_results = []
        
    @classmethod
    def tearDownClass(cls):
        """Clean up test fixtures"""
        if cls.sandbox_container:
            cls.sandbox_container.stop()
            cls.sandbox_container.remove()
    
    def start_sandbox(self, module_path: Optional[str] = None):
        """Start sandbox container with optional module"""
        volumes = []
        if module_path:
            volumes.append(f'{module_path}:/opt/strato/modules/test-module')
        
        self.sandbox_container = self.docker_client.containers.run(
            self.SANDBOX_IMAGE,
            detach=True,
            volumes=volumes,
            ports={'8080/tcp': 8080},
            environment={
                'STRATO_ENV': 'test',
                'STRATO_LOG_LEVEL': 'debug'
            }
        )
        
        # Wait for container to be ready
        self.wait_for_health()
    
    def wait_for_health(self, timeout: int = 30):
        """Wait for stratos-core to be healthy"""
        start_time = time.time()
        while time.time() - start_time < timeout:
            try:
                resp = requests.get('http://localhost:8080/api/v1/health', timeout=2)
                if resp.status_code == 200:
                    logger.info("Stratos core is healthy")
                    return
            except:
                pass
            time.sleep(1)
        
        raise TimeoutError("Stratos core failed to become healthy")
    
    def run_cli_command(self, command: str) -> Dict[str, Any]:
        """Run stratos-cli command"""
        if not self.sandbox_container:
            raise RuntimeError("Sandbox not started")
        
        result = self.sandbox_container.exec_run(
            f'{self.STRATO_CLI_PATH} {command}',
            demux=True
        )
        
        stdout = result.output[0].decode() if result.output[0] else ''
        stderr = result.output[1].decode() if result.output[1] else ''
        
        return {
            'exit_code': result.exit_code,
            'stdout': stdout,
            'stderr': stderr
        }
    
    def api_request(self, method: str, endpoint: str, data: Optional[Dict] = None) -> Dict:
        """Make API request to stratos-core"""
        url = f'http://localhost:8080/api/v1/{endpoint}'
        
        try:
            if method.upper() == 'GET':
                resp = requests.get(url, timeout=5)
            elif method.upper() == 'POST':
                resp = requests.post(url, json=data, timeout=5)
            elif method.upper() == 'PUT':
                resp = requests.put(url, json=data, timeout=5)
            elif method.upper() == 'DELETE':
                resp = requests.delete(url, timeout=5)
            else:
                raise ValueError(f"Unsupported method: {method}")
            
            return {
                'status_code': resp.status_code,
                'data': resp.json() if resp.content else {}
            }
        except Exception as e:
            return {
                'status_code': 0,
                'error': str(e)
            }
    
    def install_module(self, module_path: str) -> bool:
        """Install a module in the sandbox"""
        result = self.run_cli_command(f'module install {module_path}')
        return result['exit_code'] == 0
    
    def start_module(self, module_name: str) -> bool:
        """Start a module"""
        result = self.run_cli_command(f'module start {module_name}')
        return result['exit_code'] == 0
    
    def check_module_health(self, module_name: str) -> Dict:
        """Check module health"""
        return self.api_request('GET', f'modules/{module_name}/health')


class ModuleIntegrationTest(StratosTestCase):
    """Base class for module integration tests"""
    
    MODULE_NAME = 'test-module'
    MODULE_PATH = None
    
    def test_module_installation(self):
        """Test module installation"""
        if self.MODULE_PATH:
            success = self.install_module(self.MODULE_PATH)
            self.assertTrue(success, "Module installation failed")
    
    def test_module_start(self):
        """Test module start"""
        success = self.start_module(self.MODULE_NAME)
        self.assertTrue(success, "Module start failed")
    
    def test_module_health(self):
        """Test module health check"""
        health = self.check_module_health(self.MODULE_NAME)
        self.assertEqual(health.get('status_code'), 200)
        self.assertTrue(health.get('data', {}).get('healthy', False))


class MockService:
    """Base class for mock services"""
    
    def __init__(self, name: str, port: int):
        self.name = name
        self.port = port
        self.process = None
    
    def start(self):
        """Start mock service"""
        raise NotImplementedError
    
    def stop(self):
        """Stop mock service"""
        if self.process:
            self.process.terminate()
            self.process.wait()
    
    def is_running(self) -> bool:
        """Check if service is running"""
        try:
            resp = requests.get(f'http://localhost:{self.port}/health', timeout=2)
            return resp.status_code == 200
        except:
            return False


class MockDNSServer(MockService):
    """Mock DNS server for testing"""
    
    def __init__(self):
        super().__init__('mock-dns', 5353)
        self.records = {}
    
    def start(self):
        """Start mock DNS server"""
        # Use dnsmasq or custom Python DNS server
        pass
    
    def add_record(self, name: str, type: str, value: str, ttl: int = 300):
        """Add DNS record"""
        self.records[name] = {
            'type': type,
            'value': value,
            'ttl': ttl
        }


class MockCAServer(MockService):
    """Mock Certificate Authority server"""
    
    def __init__(self):
        super().__init__('mock-ca', 4000)
        self.certificates = {}
    
    def start(self):
        """Start mock CA server (using Pebble or custom)"""
        pass
    
    def issue_certificate(self, domain: str) -> Dict:
        """Issue test certificate"""
        return {
            'domain': domain,
            'status': 'issued',
            'cert_path': f'/tmp/certs/{domain}.crt',
            'key_path': f'/tmp/certs/{domain}.key'
        }


def run_tests(module_path: Optional[str] = None):
    """Run all tests for a module"""
    loader = unittest.TestLoader()
    suite = loader.discover('tests', pattern='test_*.py')
    
    runner = unittest.TextTestRunner(verbosity=2)
    result = runner.run(suite)
    
    # Generate report
    report = {
        'tests_run': result.testsRun,
        'failures': len(result.failures),
        'errors': len(result.errors),
        'success': result.wasSuccessful()
    }
    
    # Save report
    with open('test-results/report.json', 'w') as f:
        json.dump(report, f, indent=2)
    
    return result.wasSuccessful()


if __name__ == '__main__':
    import argparse
    
    parser = argparse.ArgumentParser(description='Stratos Module Test Runner')
    parser.add_argument('--module', help='Path to module to test')
    parser.add_argument('--verbose', '-v', action='store_true', help='Verbose output')
    
    args = parser.parse_args()
    
    if args.verbose:
        logger.setLevel(logging.DEBUG)
    
    success = run_tests(args.module)
    sys.exit(0 if success else 1)
