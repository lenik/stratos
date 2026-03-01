#include "MainFrame.hpp"

#include "../core/Logger.hpp"

#include <wx/icon.h>

namespace stratos::gui {

MainFrame::MainFrame(const wxString& title)
    : wxFrame(nullptr, wxID_ANY, title, wxDefaultPosition, wxSize(1200, 800))
    , ribbonBar(nullptr)
    , notebook(nullptr)
    , statusBar(nullptr)
    , dashboardPanel(nullptr)
    , domainPanel(nullptr)
    , vmPanel(nullptr)
    , modulePanel(nullptr)
    , certificatePanel(nullptr)
    , ipPanel(nullptr)
    , apiClient(std::make_unique<ApiClient>())
    , refreshTimer(new wxTimer(this, 1))
{
    // Set icon
    // TODO: Set application icon
    
    // Create UI
    CreateRibbonBar();
    CreateNotebook();
    InitStatusBar();
    
    // Bind events
    Bind(wxEVT_MENU, &MainFrame::OnRefresh, this, wxID_REFRESH);
    Bind(wxEVT_MENU, &MainFrame::OnSettings, this, wxID_PREFERENCES);
    Bind(wxEVT_MENU, &MainFrame::OnAbout, this, wxID_ABOUT);
    Bind(wxEVT_MENU, &MainFrame::OnExit, this, wxID_EXIT);
    
    // Start auto-refresh timer (30 seconds)
    refreshTimer->Start(30000);
    
    // Show the frame
    Centre();
    Show(true);
    
    LOG_INFO("GUI", "Main frame created");
}

MainFrame::~MainFrame() {
    refreshTimer->Stop();
    LOG_INFO("GUI", "Main frame destroyed");
}

void MainFrame::CreateRibbonBar() {
    ribbonBar = new wxRibbonBar(this, wxID_ANY);
    
    // Create placeholder bitmaps (16x16 pixels)
    wxBitmap placeholderBitmap(16, 16);
    wxMemoryDC dc(placeholderBitmap);
    dc.SetBackground(wxBrush(wxColour(200, 200, 200)));
    dc.Clear();
    
    // Home page
    wxRibbonPage* homePage = new wxRibbonPage(ribbonBar, wxID_ANY);
    
    wxRibbonButtonBar* navButtons = new wxRibbonButtonBar(homePage, wxID_ANY);
    navButtons->AddButton(1001, "Dashboard", placeholderBitmap);
    navButtons->AddButton(1002, "Domains", placeholderBitmap);
    navButtons->AddButton(1003, "VMs", placeholderBitmap);
    navButtons->AddButton(1004, "Modules", placeholderBitmap);
    navButtons->AddButton(1005, "Certificates", placeholderBitmap);
    navButtons->AddButton(1006, "IP Addresses", placeholderBitmap);
    
    wxRibbonButtonBar* actionButtons = new wxRibbonButtonBar(homePage, wxID_ANY);
    actionButtons->AddButton(wxID_REFRESH, "Refresh", placeholderBitmap);
    actionButtons->AddButton(wxID_PREFERENCES, "Settings", placeholderBitmap);
    
    // Help page
    wxRibbonPage* helpPage = new wxRibbonPage(ribbonBar, wxID_ANY);
    wxRibbonButtonBar* helpButtons = new wxRibbonButtonBar(helpPage, wxID_ANY);
    helpButtons->AddButton(wxID_ABOUT, "About", placeholderBitmap);
    helpButtons->AddButton(wxID_EXIT, "Exit", placeholderBitmap);
    
    ribbonBar->Realize();
}

void MainFrame::CreateNotebook() {
    notebook = new wxAuiNotebook(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                  wxAUI_NB_DEFAULT_STYLE | wxAUI_NB_TAB_EXTERNAL_MOVE);
    
    // Create panels
    dashboardPanel = new DashboardPanel(notebook, apiClient.get());
    domainPanel = new DomainPanel(notebook, apiClient.get());
    vmPanel = new VMPanel(notebook, apiClient.get());
    modulePanel = new ModulePanel(notebook, apiClient.get());
    certificatePanel = new CertificatePanel(notebook, apiClient.get());
    ipPanel = new IPPanel(notebook, apiClient.get());
    
    // Add pages
    notebook->AddPage(dashboardPanel, "Dashboard", true);
    notebook->AddPage(domainPanel, "Domains", false);
    notebook->AddPage(vmPanel, "VM Instances", false);
    notebook->AddPage(modulePanel, "Modules", false);
    notebook->AddPage(certificatePanel, "Certificates", false);
    notebook->AddPage(ipPanel, "IP Addresses", false);
}

void MainFrame::InitStatusBar() {
    statusBar = CreateStatusBar(3);
    
    int widths[] = {-1, 200, 150};
    SetStatusWidths(3, widths);
    
    UpdateStatusBar();
}

void MainFrame::UpdateStatusBar() {
    SetStatusText("Connected to: " + apiClient->GetServerUrl(), 0);
    SetStatusText("Status: Online", 1);
    SetStatusText(wxDateTime::Now().Format("%Y-%m-%d %H:%M:%S"), 2);
}

void MainFrame::OnDashboard(wxCommandEvent& event) {
    notebook->SetSelection(0);
}

void MainFrame::OnDomains(wxCommandEvent& event) {
    notebook->SetSelection(1);
}

void MainFrame::OnVMs(wxCommandEvent& event) {
    notebook->SetSelection(2);
}

void MainFrame::OnModules(wxCommandEvent& event) {
    notebook->SetSelection(3);
}

void MainFrame::OnCertificates(wxCommandEvent& event) {
    notebook->SetSelection(4);
}

void MainFrame::OnIPs(wxCommandEvent& event) {
    notebook->SetSelection(5);
}

void MainFrame::OnSettings(wxCommandEvent& event) {
    // TODO: Open settings dialog
    wxMessageBox("Settings dialog will be implemented", "Settings", wxOK | wxICON_INFORMATION);
}

void MainFrame::OnAbout(wxCommandEvent& event) {
    wxMessageBox("Stratos Server Management Platform\nVersion 1.0.0\n\n(C) 2026 Stratos Team", 
                 "About Stratos", wxOK | wxICON_INFORMATION);
}

void MainFrame::OnExit(wxCommandEvent& event) {
    Close(true);
}

void MainFrame::OnRefresh(wxCommandEvent& event) {
    // Refresh current panel
    int selection = notebook->GetSelection();
    switch (selection) {
        case 0: dashboardPanel->Refresh(); break;
        case 1: domainPanel->Refresh(); break;
        case 2: vmPanel->Refresh(); break;
        case 3: modulePanel->Refresh(); break;
        case 4: certificatePanel->Refresh(); break;
        case 5: ipPanel->Refresh(); break;
    }
    
    UpdateStatusBar();
}

void MainFrame::OnRibbonPageChanged(wxRibbonBarEvent& event) {
    // Refresh when page changes
    OnRefresh(event);
}

void MainFrame::OnRefreshTimer(wxTimerEvent& event) {
    UpdateStatusBar();
    
    // Auto-refresh dashboard
    if (notebook->GetSelection() == 0) {
        dashboardPanel->Refresh();
    }
}

void MainFrame::OnClose(wxCloseEvent& event) {
    LOG_INFO("GUI", "Application closing");
    
    if (event.CanVeto()) {
        int result = wxMessageBox("Are you sure you want to exit?", "Confirm Exit",
                                  wxYES_NO | wxNO_DEFAULT | wxICON_QUESTION);
        if (result == wxNO) {
            event.Veto();
            return;
        }
    }
    
    refreshTimer->Stop();
    Destroy();
}

// Event table
wxBEGIN_EVENT_TABLE(MainFrame, wxFrame)
    // Ribbon bar page changed events
    EVT_RIBBONBAR_PAGE_CHANGED(wxID_ANY, MainFrame::OnRibbonPageChanged)
    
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
