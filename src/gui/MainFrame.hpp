#ifndef STRATOS_GUI_MAINFRAME_HPP
#define STRATOS_GUI_MAINFRAME_HPP

#include "ApiClient.hpp"
#include "CertificatePanel.hpp"
#include "DashboardPanel.hpp"
#include "DomainPanel.hpp"
#include "IPPanel.hpp"
#include "ModulePanel.hpp"
#include "VMPanel.hpp"

#include <wx/aui/aui.h>
#include <wx/dataview.h>
#include <wx/gauge.h>
#include <wx/grid.h>
#include <wx/listctrl.h>
#include <wx/notebook.h>
#include <wx/ribbon/bar.h>
#include <wx/ribbon/page.h>
#include <wx/ribbon/panel.h>
#include <wx/ribbon/buttonbar.h>
#include <wx/statbmp.h>
#include <wx/timer.h>
#include <wx/treectrl.h>
#include <wx/menu.h>
#include <wx/wx.h>

namespace stratos::gui {

/**
 * @brief Main application frame
 */
class MainFrame : public wxFrame {
public:
    MainFrame(const wxString& title);
    ~MainFrame();

private:
    // UI Components
    wxRibbonBar* ribbonBar;
    wxAuiNotebook* notebook;
    wxStatusBar* statusBar;
    
    // Panels
    DashboardPanel* dashboardPanel;
    DomainPanel* domainPanel;
    VMPanel* vmPanel;
    ModulePanel* modulePanel;
    CertificatePanel* certificatePanel;
    IPPanel* ipPanel;
    
    // API Client
    std::unique_ptr<ApiClient> apiClient;
    
    // Timer for auto-refresh
    wxTimer* refreshTimer;
    
    // UI Creation methods
    void CreateRibbonBar();
    void CreateNotebook();
    void InitStatusBar();
    void UpdateStatusBar();
    
    // Event handlers
    void OnDashboard(wxCommandEvent& event);
    void OnDomains(wxCommandEvent& event);
    void OnVMs(wxCommandEvent& event);
    void OnModules(wxCommandEvent& event);
    void OnCertificates(wxCommandEvent& event);
    void OnIPs(wxCommandEvent& event);
    void OnSettings(wxCommandEvent& event);
    void OnAbout(wxCommandEvent& event);
    void OnExit(wxCommandEvent& event);
    void OnRefresh(wxCommandEvent& event);
    void OnRefreshTimer(wxTimerEvent& event);
    void OnRibbonPageChanged(wxRibbonBarEvent& event);
    
    void OnClose(wxCloseEvent& event);
    
    wxDECLARE_EVENT_TABLE();
};

} // namespace stratos::gui

#endif // STRATOS_GUI_MAINFRAME_HPP
