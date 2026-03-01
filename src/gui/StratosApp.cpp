#include "StratosApp.hpp"

#include "MainFrame.hpp"

#include "../core/Logger.hpp"

#include <wx/stackwalk.h>

using namespace stratos::core;

namespace stratos::gui {

// Custom assertion handler that prints backtrace to stderr instead of showing dialog
void AssertHandler(const wxString& file, int line, const wxString& func, 
                   const wxString& cond, const wxString& msg) 
{
    // Print the basic error to stderr
    fprintf(stderr, "\n=== ASSERTION FAILED ===\n");
    fprintf(stderr, "Message: %s\n", (const char*)msg.mb_str());
    fprintf(stderr, "File: %s\n", (const char*)file.mb_str());
    fprintf(stderr, "Line: %d\n", line);
    fprintf(stderr, "Function: %s\n", (const char*)func.mb_str());
    fprintf(stderr, "Condition: %s\n", (const char*)cond.mb_str());
    
    // Generate and print backtrace using wxStackWalker
    fprintf(stderr, "\nBacktrace:\n");
    class MyStackWalker : public wxStackWalker {
    public:
        void OnStackFrame(const wxStackFrame& frame) override {
            const wxString name = frame.GetName();
            const wxString filename = frame.GetFileName();
            const int lineNum = frame.GetLine();
            
            if (!filename.empty() && lineNum > 0) {
                fprintf(stderr, "  [%zu] %s at %s:%d\n", 
                        frame.GetLevel(), 
                        (const char*)name.mb_str(),
                        (const char*)filename.mb_str(), 
                        lineNum);
            } else {
                fprintf(stderr, "  [%zu] %s\n", 
                        frame.GetLevel(), 
                        (const char*)name.mb_str());
            }
        }
    } walker;
    walker.Walk();
    
    fprintf(stderr, "========================\n\n");
    fflush(stderr);
    
    // Log to file as well
    LOG_ERROR("GUI", wxString::Format("Assertion failed: %s in %s:%d", 
                                       cond, file, line).ToStdString());
}

wxIMPLEMENT_APP(StratosApp);

bool StratosApp::OnInit() {
    if (!wxApp::OnInit()) {
        return false;
    }
    
    // Set custom assertion handler - prints backtrace to stderr instead of dialog
    wxSetAssertHandler(AssertHandler);
    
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
