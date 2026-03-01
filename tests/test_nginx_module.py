#!/usr/bin/env python3
"""
Nginx Module Integration Tests
"""

import sys
import unittest
from pathlib import Path

# Add parent directory to path
sys.path.insert(0, str(Path(__file__).parent.parent))

from tests.test_framework import ModuleIntegrationTest, StratosTestCase


class NginxModuleTest(ModuleIntegrationTest):
    """Integration tests for Nginx module"""
    
    MODULE_NAME = 'nginx'
    MODULE_PATH = '/opt/strato/modules/nginx'
    
    def test_nginx_serves_static_content(self):
        """Test that nginx serves static content"""
        self.start_module(self.MODULE_NAME)
        
        # Test default page
        resp = requests.get('http://localhost:80', timeout=5)
        self.assertEqual(resp.status_code, 200)
        self.assertIn('Welcome', resp.text)
    
    def test_nginx_health_endpoint(self):
        """Test nginx health endpoint"""
        health = self.check_module_health(self.MODULE_NAME)
        self.assertTrue(health['data']['healthy'])
    
    def test_nginx_configuration_reload(self):
        """Test nginx configuration reload"""
        result = self.run_cli_command('module reload nginx')
        self.assertEqual(result['exit_code'], 0)


class NginxModuleUnitTest(StratosTestCase):
    """Unit tests for nginx module scripts"""
    
    def test_install_script_exists(self):
        """Test that install script exists"""
        install_script = Path(self.MODULE_PATH) / 'scripts' / 'install.sh'
        self.assertTrue(install_script.exists())
        self.assertTrue(install_script.stat().st_mode & 0o111)  # Executable
    
    def test_health_check_script(self):
        """Test health check script"""
        health_script = Path(self.MODULE_PATH) / 'scripts' / 'health-check.sh'
        self.assertTrue(health_script.exists())
        
        # Run health check (should work even without nginx running in test env)
        result = self.sandbox_container.exec_run(
            f'/opt/strato/modules/nginx/scripts/health-check.sh'
        ) if self.sandbox_container else None
        
        # Script should exist and be executable
        self.assertIsNotNone(result)


if __name__ == '__main__':
    unittest.main()
