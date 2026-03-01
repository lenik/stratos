#include "stratos/gui/StratosApp.hpp"
#include "stratos/gui/MainFrame.hpp"
#include "stratos/core/Logger.hpp"

namespace stratos::gui {

wxIMPLEMENT_APP(StratosApp);

bool StratosApp::OnInit() {
    if (!wxApp::OnInit()) {
        return false;
    }
    
    // Initialize logger
    Logger::getInstance().initialize("/opt/strato/var/log/stratos-gui.log", LogLevel::INFO);
    
    LOG_INFO("GUI", "Starting Stratos GUI");
    
    // Create and show main frame
    frame = new MainFrame("Stratos - Server Management Platform");
    frame->Show(true);
    
    return true;
}

int StratosApp::OnExit() {
    LOG_INFO("GUI", "Exiting Stratos GUI");
    Logger::getInstance().shutdown();
    return wxApp::OnExit();
}

void StratosApp::OnFatalException() {
    LOG_CRITICAL("GUI", "Fatal exception occurred");
}

} // namespace stratos::gui
