#include "stratos/gui/MainFrame.hpp"
#include "stratos/core/Logger.hpp"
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
    CreateStatusBar();
    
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
    
    // Home page
    wxRibbonPage* homePage = new wxRibbonPage(ribbonBar, wxID_ANY);
    
    wxRibbonButtonBar* navButtons = new wxRibbonButtonBar(homePage, wxID_ANY);
    navButtons->AddButton(1001, "Dashboard", wxArtProvider::GetBitmap(wxART_HELP, wxART_BUTTON));
    navButtons->AddButton(1002, "Domains", wxArtProvider::GetBitmap(wxART_LIST, wxART_BUTTON));
    navButtons->AddButton(1003, "VMs", wxArtProvider::GetBitmap(wxART_EXECUTABLE_FILE, wxART_BUTTON));
    navButtons->AddButton(1004, "Modules", wxArtProvider::GetBitmap(wxART_ADD_BOOKMARK, wxART_BUTTON));
    navButtons->AddButton(1005, "Certificates", wxArtProvider::GetBitmap(wxART_CERTIFICATE, wxART_BUTTON));
    navButtons->AddButton(1006, "IP Addresses", wxArtProvider::GetBitmap(wxART_NETWORK, wxART_BUTTON));
    
    wxRibbonButtonBar* actionButtons = new wxRibbonButtonBar(homePage, wxID_ANY);
    actionButtons->AddButton(wxID_REFRESH, "Refresh", wxArtProvider::GetBitmap(wxART_REDO, wxART_BUTTON));
    actionButtons->AddButton(wxID_PREFERENCES, "Settings", wxArtProvider::GetBitmap(wxART_TICK_MARK, wxART_BUTTON));
    
    // Help page
    wxRibbonPage* helpPage = new wxRibbonPage(ribbonBar, wxID_ANY);
    wxRibbonButtonBar* helpButtons = new wxRibbonButtonBar(helpPage, wxID_ANY);
    helpButtons->AddButton(wxID_ABOUT, "About", wxArtProvider::GetBitmap(wxART_HELP, wxART_BUTTON));
    helpButtons->AddButton(wxID_EXIT, "Exit", wxArtProvider::GetBitmap(wxART_QUIT, wxART_BUTTON));
    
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

void MainFrame::CreateStatusBar() {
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
    wxAboutDialogInfo info;
    info.SetName("Stratos");
    info.SetVersion("1.0.0");
    info.SetDescription("Server Management Platform");
    info.SetCopyright("(C) 2026 Stratos Team");
    
    wxAboutBox(info);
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

} // namespace stratos::gui
