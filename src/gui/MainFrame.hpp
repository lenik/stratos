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
#include <wx/ribbon/art.h>
#include <wx/ribbon/ribbon.h>
#include <wx/statbmp.h>
#include <wx/timer.h>
#include <wx/treectrl.h>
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
    
    void OnClose(wxCloseEvent& event);
    
    // UI Helpers
    void CreateRibbonBar();
    void CreateNotebook();
    void CreateStatusBar();
    void UpdateStatusBar();
    
    wxDECLARE_EVENT_TABLE();
};

// Event table
wxBEGIN_EVENT_TABLE(MainFrame, wxFrame)
    // Ribbon events
    EVT_RIBBONBAR_PAGE_CHANGED(wxID_ANY, MainFrame::OnRefresh)
    
    // Menu events
    EVT_MENU(wxID_EXIT, MainFrame::OnExit)
    EVT_MENU(wxID_ABOUT, MainFrame::OnAbout)
    EVT_MENU(wxID_PREFERENCES, MainFrame::OnSettings)
    EVT_MENU(wxID_REFRESH, MainFrame::OnRefresh)
    
    // Navigation events
    EVT_MENU(1001, MainFrame::OnDashboard)
    EVT_MENU(1002, MainFrame::OnDomains)
    EVT_MENU(1003, MainFrame::OnVMs)
    EVT_MENU(1004, MainFrame::OnModules)
    EVT_MENU(1005, MainFrame::OnCertificates)
    EVT_MENU(1006, MainFrame::OnIPs)
    
    // Close event
    EVT_CLOSE(MainFrame::OnClose)
    
    // Timer event
    EVT_TIMER(1, MainFrame::OnRefreshTimer)
wxEND_EVENT_TABLE()

} // namespace stratos::gui

#endif // STRATOS_GUI_MAINFRAME_HPP
