# Stratos GUI Application Guide

## Overview

Stratos now includes a native **wxWidgets GUI application** for managing domains, VMs, modules, certificates, and IP addresses through a modern ribbon-based interface.

## Architecture

```
stratos-gui (wxWidgets Application)
    ├── MainFrame (Ribbon interface)
    │   ├── DashboardPanel (System overview)
    │   ├── DomainPanel (Domain management)
    │   ├── VMPanel (VM instance management)
    │   ├── ModulePanel (Module management)
    │   ├── CertificatePanel (Certificate management)
    │   └── IPPanel (IP address management)
    └── ApiClient (REST API communication)
        └── stratos-core (HTTP Server)
```

## Dependencies

### Required

- **wxWidgets 3.0+** - GUI framework
- **libcurl** - HTTP client
- **nlohmann-json** - JSON parsing
- **OpenSSL** - SSL/TLS support
- **SQLite3** - Database

### Optional

- **CivetWeb** - Embedded web server (for stratos-core)

## Installation

### Debian/Ubuntu

```bash
sudo apt-get install -y \
    libwxgtk3.0-gtk3-dev \
    libcurl4-openssl-dev \
    nlohmann-json3-dev \
    libssl-dev \
    libsqlite3-dev \
    meson \
    ninja-build
```

### Fedora/RHEL

```bash
sudo dnf install -y \
    wxGTK3-devel \
    libcurl-devel \
    nlohmann-json-devel \
    openssl-devel \
    sqlite-devel \
    meson \
    ninja-build
```

### Arch Linux

```bash
sudo pacman -S --noconfirm \
    wxgtk3 \
    curl \
    nlohmann-json \
    openssl \
    sqlite \
    meson \
    ninja
```

## Building with Meson

### Quick Build

```bash
# Configure and build
./build-meson.sh

# Or manually
meson setup builddir
meson compile -C builddir
```

### Build Options

```bash
# Debug build
./build-meson.sh --debug

# Clean build
./build-meson.sh --clean

# Build and install
./build-meson.sh --install --prefix /opt/stratos
```

### Manual Meson Commands

```bash
# Setup
meson setup builddir --buildtype=release --prefix=/opt/stratos

# Compile
meson compile -C builddir

# Install
sudo meson install -C builddir

# Run tests
meson test -C builddir
```

## Running the GUI

### From Build Directory

```bash
./builddir/stratos-gui
```

### After Installation

```bash
stratos-gui
```

### With Custom Server URL

Edit configuration or set environment variable:

```bash
export STRATOS_API_URL="http://your-server:8080"
stratos-gui
```

## Features

### Dashboard Panel

- **System Statistics**: Domains, certificates, VMs, modules count
- **Health Indicators**: Core, database, web server status
- **Resource Usage**: CPU, memory, disk gauges
- **Recent Activity**: Event log
- **Expiring Soon**: Domains and certificates expiring soon

### Domain Management Panel

- **List Domains**: View all managed domains
- **Register Domain**: Register new domains via API
- **Renew Domain**: Renew existing domains
- **Delete Domain**: Remove domains
- **Configure DNS**: Manage DNS records
- **Request Certificate**: Auto-generate SSL certificates

### VM Management Panel

- **List Instances**: View all VM instances
- **Create VM**: Provision new VMs
- **Start/Stop/Restart**: Control VM lifecycle
- **Delete VM**: Terminate instances
- **Multi-Cloud**: AWS, GCP, Aliyun support

### Module Management Panel

- **List Modules**: View installed modules
- **Install Module**: Add new modules
- **Configure**: Module configuration UI
- **Start/Stop/Restart**: Control services
- **Health Check**: Module health status

### Certificate Management Panel

- **List Certificates**: View all certificates
- **Request Certificate**: Auto-renewal via ACME
- **Renew Certificate**: Manual renewal
- **Revoke Certificate**: Revoke certificates
- **Expiration Alerts**: Visual indicators

### IP Address Management Panel

- **List IPs**: View allocated IP addresses
- **Allocate IP**: Reserve new IPs
- **Associate IP**: Link to VM instances
- **Release IP**: Free IP addresses

## Ribbon Interface

The GUI uses a modern ribbon interface with:

- **Home Tab**: Navigation to all panels
- **Actions Tab**: Common actions (refresh, settings)
- **Help Tab**: About and exit

## API Integration

The GUI communicates with `stratos-core` via REST API:

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/api/v1/health` | GET | Health check |
| `/api/v1/status` | GET | System status |
| `/api/v1/domains` | GET/POST | Domain management |
| `/api/v1/certificates` | GET/POST | Certificate management |
| `/api/v1/vms` | GET/POST | VM management |
| `/api/v1/modules` | GET | Module listing |

### Auto-Refresh

- Dashboard auto-refreshes every 30 seconds
- Manual refresh available via toolbar
- Status bar shows connection status

## Configuration

### Server Connection

Edit `~/.config/stratos/config.ini`:

```ini
[api]
url = http://localhost:8080
timeout = 30

[gui]
theme = default
language = en
auto_refresh = true
refresh_interval = 30
```

### Logging

GUI logs to `/opt/strato/var/log/stratos-gui.log`:

```bash
tail -f /opt/strato/var/log/stratos-gui.log
```

## Screenshots

### Main Window

The main window features:
- Ribbon toolbar at top
- Tabbed notebook interface
- Status bar at bottom

### Dashboard

Shows:
- Statistics cards
- Health indicators
- Resource gauges
- Activity lists

## Development

### Adding New Panels

1. Create header in `include/stratos/gui/`
2. Create implementation in `src/gui/`
3. Add to `meson.build`
4. Register in `MainFrame.cpp`

### Panel Template

```cpp
// MyPanel.hpp
class MyPanel : public wxPanel {
public:
    MyPanel(wxWindow* parent, ApiClient* client);
    void Refresh();
    
private:
    ApiClient* apiClient;
    void CreateUI();
};

// MyPanel.cpp
MyPanel::MyPanel(wxWindow* parent, ApiClient* client)
    : wxPanel(parent, wxID_ANY)
    , apiClient(client)
{
    CreateUI();
    Refresh();
}
```

### API Client Extension

Add methods to `ApiClient.hpp`:

```cpp
// New API method
std::vector<MyInfo> ListMyItems();
bool CreateMyItem(const std::string& name);
```

Implement in `ApiClient.cpp`:

```cpp
std::vector<MyInfo> ApiClient::ListMyItems() {
    auto response = Get("/api/v1/myitems");
    // Parse response
    return items;
}
```

## Troubleshooting

### GUI Won't Start

```bash
# Check wxWidgets installation
wx-config --version

# Check dependencies
ldd builddir/stratos-gui
```

### Connection Errors

```bash
# Verify stratos-core is running
curl http://localhost:8080/api/v1/health

# Check firewall
sudo ufw status
```

### Build Errors

```bash
# Clean and rebuild
rm -rf builddir
./build-meson.sh --clean

# Check Meson version
meson --version  # Should be 0.56+
```

## Comparison: GUI vs Web UI

| Feature | GUI (wxWidgets) | Web UI (CivetWeb) |
|---------|----------------|-------------------|
| Platform | Native desktop | Browser-based |
| Performance | Fast, native | Depends on browser |
| Offline Mode | Partial | No |
| Updates | Manual | Automatic |
| Look & Feel | Native | Custom |
| Deployment | Install required | No install |

## Future Enhancements

- [ ] Dark theme support
- [ ] Plugin system for panels
- [ ] Real-time WebSocket updates
- [ ] System tray integration
- [ ] Notification system
- [ ] Keyboard shortcuts
- [ ] Export/import configuration
- [ ] Multi-server management

## Resources

- [wxWidgets Documentation](https://docs.wxwidgets.org/)
- [Meson Build Manual](https://mesonbuild.com/)
- [libcurl Documentation](https://curl.se/libcurl/)
- [nlohmann/json](https://json.nlohmann.me/)

## Support

- Issues: GitHub Issues
- Documentation: See `docs/` directory
- Community: Discord/Slack

---

**Version**: 1.0.0  
**Last Updated**: 2026-03-01
