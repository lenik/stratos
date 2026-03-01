project('stratos', 'cpp', 'c',
  version: '1.0.0',
  default_options: [
    'cpp_std=c++17',
    'warning_level=3',
    'werror=false'
  ],
  license: 'MIT'
)

# Dependencies
cc = meson.get_compiler('c')
cpp = meson.get_compiler('cpp')

# Required dependencies
openssl_dep = dependency('openssl', required: true)
sqlite3_dep = dependency('sqlite3', required: true)
libcurl_dep = dependency('libcurl', required: true)

# Optional nlohmann_json (use submodule if not found)
json_dep = dependency('nlohmann_json', required: false)
if not json_dep.found()
  # Try to find header-only nlohmann_json
  json_inc = include_directories('/usr/include/nlohmann')
  json_dep = declare_dependency(include_directories: json_inc)
endif

civetweb_dep = dependency('civetweb-cpp', required: false)
civetweb_base_dep = dependency('civetweb', required: false)

# Fallback for CivetWeb if not found as system dependency
if not civetweb_dep.found()
  civetweb_proj = subproject('civetweb')
  civetweb_dep = civetweb_proj.get_variable('civetweb_dep')
  civetweb_base_dep = civetweb_dep
endif

# wxWidgets dependency - MANDATORY - use wx-config
wx_config = find_program('wx-config', required: true)

# Get wxWidgets flags
result_cxx = run_command(wx_config, '--cxxflags', 'core,adv,base,ribbon,aui', check: true)
result_libs = run_command(wx_config, '--libs', 'core,adv,base,ribbon,aui', check: true)

# Parse cxxflags for include dirs
wx_cxxflags = result_cxx.stdout().split()
wx_include_dirs = []
foreach flag : wx_cxxflags
  if flag.startswith('-I')
    wx_include_dirs += flag.substring(2)
  endif
endforeach
wx_inc = include_directories(wx_include_dirs)

# Parse libs to get library names
wx_libs_str = result_libs.stdout().split()
wx_lib_names = []
foreach lib : wx_libs_str
  if lib.startswith('-l')
    wx_lib_names += lib.substring(2)
  endif
endforeach

# Get library link arguments directly
wx_link_args = result_libs.stdout().split()

# Create wx_dep with compile and link arguments
wx_dep = declare_dependency(
  include_directories: wx_inc,
  compile_args: wx_cxxflags,
  link_args: wx_link_args
)
build_gui = true
message('wxWidgets found via wx-config')

# Include directories
inc = include_directories('src')

# Core library
stratos_core = static_library('stratos_core',
  [
    'src/core/Configuration.cpp',
    'src/core/Logger.cpp',
    'src/core/Database.cpp',
    'src/core/EventManager.cpp',
    'src/core/ServiceManager.cpp',
    'src/core/ProcessManager.cpp',
    'src/security/AuthManager.cpp',
    'src/security/CertificateManager.cpp',
    'src/utils/Utils.cpp',
  ],
  include_directories: inc,
  dependencies: [openssl_dep, sqlite3_dep, libcurl_dep, json_dep],
  install: false
)

# Domain management library
stratos_domain = static_library('stratos_domain',
  [
    'src/domain/DomainManager.cpp',
    'src/domain/DomainRegistrar.cpp',
    'src/domain/registrars/NamecheapAdapter.cpp',
    'src/domain/registrars/GoDaddyAdapter.cpp',
    'src/domain/DNSManager.cpp',
    'src/domain/CertificateManager.cpp',
    'src/domain/ExpirationMonitor.cpp',
  ],
  include_directories: inc,
  link_with: stratos_core,
  dependencies: [libcurl_dep, openssl_dep],
  install: false
)

# VM management library
stratos_vm = static_library('stratos_vm',
  [
    'src/vm/VMManager.cpp',
    'src/vm/CloudProvider.cpp',
    'src/vm/CloudProviderFactory.cpp',
    'src/vm/providers/AWSProvider.cpp',
    'src/vm/providers/GCPProvider.cpp',
    'src/vm/providers/AliyunProvider.cpp',
    'src/vm/VMState.cpp',
  ],
  include_directories: inc,
  link_with: stratos_core,
  dependencies: [libcurl_dep],
  install: false
)

# IP management library
stratos_ip = static_library('stratos_ip',
  [
    'src/ip/IPManager.cpp',
    'src/ip/IPPool.cpp',
  ],
  include_directories: inc,
  link_with: [stratos_core, stratos_vm],
  install: false
)

# Module system library
stratos_module = static_library('stratos_module',
  [
    'src/module/ModuleManager.cpp',
    'src/module/ModuleInterface.cpp',
    'src/module/ModuleRegistry.cpp',
    'src/module/ScriptRunner.cpp',
  ],
  include_directories: inc,
  link_with: stratos_core,
  dependencies: [libcurl_dep],
  install: false
)

# Web server library  
stratos_web = static_library('stratos_web',
  [
    'src/web/WebServer.cpp',
    'src/web/RestApi.cpp',
    'src/web/WebSocket.cpp',
  ],
  include_directories: inc,
  link_with: [stratos_core, stratos_vm, stratos_module, stratos_domain, stratos_ip],
  dependencies: [civetweb_dep, civetweb_base_dep],
  install: false
)

# Main executable (headless server)
executable('stratos-core',
  ['src/main.cpp'],
  link_with: [
    stratos_core,
    stratos_web,
    stratos_domain,
    stratos_vm,
    stratos_ip,
    stratos_module
  ],
  include_directories: inc,
  install: true,
  install_dir: get_option('prefix') / 'bin'
)

# CLI executable
executable('stratos-cli',
  [
    'src/cli/main.cpp',
    'src/cli/CLI.cpp',
    'src/cli/commands/VersionCommand.cpp',
    'src/cli/commands/StatusCommand.cpp',
    'src/cli/commands/ConfigCommand.cpp',
    'src/cli/commands/BackupCommand.cpp',
    'src/cli/commands/DomainCommand.cpp',
    'src/cli/commands/CertificateCommand.cpp',
    'src/cli/commands/VMCommand.cpp',
    'src/cli/commands/IPCommand.cpp',
    'src/cli/commands/ModuleCommand.cpp',
    'src/cli/commands/HealthCommand.cpp',
  ],
  link_with: stratos_core,
  include_directories: inc,
  dependencies: [libcurl_dep],
  install: true,
  install_dir: get_option('prefix') / 'bin'
)

# GUI Application (wxWidgets) - MANDATORY
executable('stratos-gui',
  [
    'src/gui/main.cpp',
    'src/gui/StratosApp.cpp',
    'src/gui/MainFrame.cpp',
    'src/gui/DashboardPanel.cpp',
    'src/gui/DomainPanel.cpp',
    'src/gui/VMPanel.cpp',
    'src/gui/ModulePanel.cpp',
    'src/gui/CertificatePanel.cpp',
    'src/gui/IPPanel.cpp',
    'src/gui/ApiClient.cpp',
  ],
  link_with: [
    stratos_core,
    stratos_web,
    stratos_domain,
    stratos_vm,
    stratos_ip,
    stratos_module
  ],
  include_directories: inc,
  dependencies: [wx_dep, libcurl_dep],
  install: true,
  install_dir: get_option('prefix') / 'bin'
)
message('GUI Application: Enabled (REQUIRED)')

# Module packages - installed as directories with manifest and scripts
# Nginx module package
install_data('modules/nginx/manifest.json',
  install_dir: get_option('prefix') / 'share/stratos/modules/nginx'
)
install_data('modules/nginx/scripts/install.sh',
  install_dir: get_option('prefix') / 'share/stratos/modules/nginx/scripts'
)
install_data('modules/nginx/scripts/uninstall.sh',
  install_dir: get_option('prefix') / 'share/stratos/modules/nginx/scripts'
)
install_data('modules/nginx/scripts/start.sh',
  install_dir: get_option('prefix') / 'share/stratos/modules/nginx/scripts'
)
install_data('modules/nginx/scripts/stop.sh',
  install_dir: get_option('prefix') / 'share/stratos/modules/nginx/scripts'
)
install_data('modules/nginx/scripts/restart.sh',
  install_dir: get_option('prefix') / 'share/stratos/modules/nginx/scripts'
)
install_data('modules/nginx/scripts/reload.sh',
  install_dir: get_option('prefix') / 'share/stratos/modules/nginx/scripts'
)
install_data('modules/nginx/scripts/health-check.sh',
  install_dir: get_option('prefix') / 'share/stratos/modules/nginx/scripts'
)
install_data('modules/nginx/scripts/backup.sh',
  install_dir: get_option('prefix') / 'share/stratos/modules/nginx/scripts'
)
install_data('modules/nginx/scripts/restore.sh',
  install_dir: get_option('prefix') / 'share/stratos/modules/nginx/scripts'
)

# Apache module package
install_data('modules/apache/manifest.json',
  install_dir: get_option('prefix') / 'share/stratos/modules/apache'
)
install_data('modules/apache/scripts/install.sh',
  install_dir: get_option('prefix') / 'share/stratos/modules/apache/scripts'
)

# PostgreSQL module package
install_data('modules/postgresql/manifest.json',
  install_dir: get_option('prefix') / 'share/stratos/modules/postgresql'
)
install_data('modules/postgresql/scripts/install.sh',
  install_dir: get_option('prefix') / 'share/stratos/modules/postgresql/scripts'
)

# Tests
test_dep = [stratos_core, stratos_web, stratos_domain]

# Unit tests
test_core = executable('test-core',
  ['tests/unit/test_configuration.cpp',
   'tests/unit/test_logger.cpp',
   'tests/unit/test_database.cpp'],
  link_with: stratos_core,
  include_directories: inc,
  dependencies: [openssl_dep, sqlite3_dep, libcurl_dep, json_dep]
)

test('Core Unit Tests', test_core)

# Integration tests
test_api = executable('test-api',
  ['tests/integration/test_rest_api.cpp'],
  link_with: [stratos_core, stratos_web],
  include_directories: inc,
  dependencies: [civetweb_dep, openssl_dep]
)

test('API Integration Tests', test_api)

# Install configuration files
install_data('config/stratos.conf.example',
  install_dir: get_option('prefix') / 'etc/stratos'
)

# Install systemd service
install_data('deployments/systemd/stratos.service',
  install_dir: '/etc/systemd/system'
)

# Summary
summary({
  'Prefix': get_option('prefix'),
  'Bindir': get_option('prefix') / 'bin',
  'Libdir': get_option('prefix') / 'lib',
  'wxWidgets version': wx_dep.version(),
  'OpenSSL': openssl_dep.version(),
  'SQLite3': sqlite3_dep.version(),
  'libcurl': libcurl_dep.version(),
}, section: 'Stratos')
