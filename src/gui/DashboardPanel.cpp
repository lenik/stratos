#include "stratos/gui/DashboardPanel.hpp"
#include <wx/sizer.h>
#include <wx/statbmp.h>
#include <wx/stockitem.h>

namespace stratos::gui {

DashboardPanel::DashboardPanel(wxWindow* parent, ApiClient* client)
    : wxPanel(parent, wxID_ANY)
    , apiClient(client)
    , domainsCount(nullptr)
    , certificatesCount(nullptr)
    , vmsCount(nullptr)
    , modulesCount(nullptr)
    , coreHealth(nullptr)
    , dbHealth(nullptr)
    , webHealth(nullptr)
    , cpuGauge(nullptr)
    , memoryGauge(nullptr)
    , diskGauge(nullptr)
    , activityList(nullptr)
    , expiringList(nullptr)
{
    CreateUI();
    Refresh();
}

void DashboardPanel::CreateUI() {
    wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);
    
    // Title
    wxStaticText* title = new wxStaticText(this, wxID_ANY, "Dashboard");
    title->SetFont(wxFont(18, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
    mainSizer->Add(title, 0, wxALL | wxEXPAND, 10);
    
    // Statistics cards
    wxBoxSizer* statsSizer = new wxBoxSizer(wxHORIZONTAL);
    
    // Domains card
    wxStaticBox* domainsBox = new wxStaticBox(this, wxID_ANY, "Domains");
    wxStaticBoxSizer* domainsSizer = new wxStaticBoxSizer(domainsBox, wxVERTICAL);
    domainsCount = new wxStaticText(domainsBox, wxID_ANY, "0");
    domainsCount->SetFont(wxFont(24, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
    domainsSizer->Add(domainsCount, 1, wxALL | wxALIGN_CENTER, 10);
    statsSizer->Add(domainsSizer, 1, wxALL | wxEXPAND, 5);
    
    // Certificates card
    wxStaticBox* certsBox = new wxStaticBox(this, wxID_ANY, "Certificates");
    wxStaticBoxSizer* certsSizer = new wxStaticBoxSizer(certsBox, wxVERTICAL);
    certificatesCount = new wxStaticText(certsBox, wxID_ANY, "0");
    certificatesCount->SetFont(wxFont(24, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
    certsSizer->Add(certificatesCount, 1, wxALL | wxALIGN_CENTER, 10);
    statsSizer->Add(certsSizer, 1, wxALL | wxEXPAND, 5);
    
    // VMs card
    wxStaticBox* vmsBox = new wxStaticBox(this, wxID_ANY, "VM Instances");
    wxStaticBoxSizer* vmsSizer = new wxStaticBoxSizer(vmsBox, wxVERTICAL);
    vmsCount = new wxStaticText(vmsBox, wxID_ANY, "0");
    vmsCount->SetFont(wxFont(24, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
    vmsSizer->Add(vmsCount, 1, wxALL | wxALIGN_CENTER, 10);
    statsSizer->Add(vmsSizer, 1, wxALL | wxEXPAND, 5);
    
    // Modules card
    wxStaticBox* modulesBox = new wxStaticBox(this, wxID_ANY, "Modules");
    wxStaticBoxSizer* modulesSizer = new wxStaticBoxSizer(modulesBox, wxVERTICAL);
    modulesCount = new wxStaticText(modulesBox, wxID_ANY, "0");
    modulesCount->SetFont(wxFont(24, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
    modulesSizer->Add(modulesCount, 1, wxALL | wxALIGN_CENTER, 10);
    statsSizer->Add(modulesSizer, 1, wxALL | wxEXPAND, 5);
    
    mainSizer->Add(statsSizer, 0, wxALL | wxEXPAND, 10);
    
    // Health indicators
    wxStaticBox* healthBox = new wxStaticBox(this, wxID_ANY, "System Health");
    wxStaticBoxSizer* healthSizer = new wxStaticBoxSizer(healthBox, wxHORIZONTAL);
    
    coreHealth = new wxStaticBitmap(healthBox, wxID_ANY,
                                    wxArtProvider::GetBitmap(wxART_TICK_MARK, wxART_BUTTON));
    healthSizer->Add(new wxStaticText(healthBox, wxID_ANY, "Core: "), 0, wxALL, 5);
    healthSizer->Add(coreHealth, 0, wxALL, 5);
    
    dbHealth = new wxStaticBitmap(healthBox, wxID_ANY,
                                  wxArtProvider::GetBitmap(wxART_TICK_MARK, wxART_BUTTON));
    healthSizer->Add(new wxStaticText(healthBox, wxID_ANY, "  Database: "), 0, wxALL, 5);
    healthSizer->Add(dbHealth, 0, wxALL, 5);
    
    webHealth = new wxStaticBitmap(healthBox, wxID_ANY,
                                   wxArtProvider::GetBitmap(wxART_TICK_MARK, wxART_BUTTON));
    healthSizer->Add(new wxStaticText(healthBox, wxID_ANY, "  Web: "), 0, wxALL, 5);
    healthSizer->Add(webHealth, 0, wxALL, 5);
    
    mainSizer->Add(healthSizer, 0, wxALL | wxEXPAND, 10);
    
    // Resource usage
    wxStaticBox* resourceBox = new wxStaticBox(this, wxID_ANY, "Resource Usage");
    wxStaticBoxSizer* resourceSizer = new wxStaticBoxSizer(resourceBox, wxVERTICAL);
    
    wxBoxSizer* cpuSizer = new wxBoxSizer(wxHORIZONTAL);
    cpuSizer->Add(new wxStaticText(resourceBox, wxID_ANY, "CPU: "), 0, wxALL | wxALIGN_CENTER, 5);
    cpuGauge = new wxGauge(resourceBox, wxID_ANY, 100);
    cpuSizer->Add(cpuGauge, 1, wxALL | wxEXPAND, 5);
    resourceSizer->Add(cpuSizer, 0, wxEXPAND);
    
    wxBoxSizer* memSizer = new wxBoxSizer(wxHORIZONTAL);
    memSizer->Add(new wxStaticText(resourceBox, wxID_ANY, "Memory: "), 0, wxALL | wxALIGN_CENTER, 5);
    memoryGauge = new wxGauge(resourceBox, wxID_ANY, 100);
    memSizer->Add(memoryGauge, 1, wxALL | wxEXPAND, 5);
    resourceSizer->Add(memSizer, 0, wxEXPAND);
    
    wxBoxSizer* diskSizer = new wxBoxSizer(wxHORIZONTAL);
    diskSizer->Add(new wxStaticText(resourceBox, wxID_ANY, "Disk: "), 0, wxALL | wxALIGN_CENTER, 5);
    diskGauge = new wxGauge(resourceBox, wxID_ANY, 100);
    diskSizer->Add(diskGauge, 1, wxALL | wxEXPAND, 5);
    resourceSizer->Add(diskSizer, 0, wxEXPAND);
    
    mainSizer->Add(resourceSizer, 0, wxALL | wxEXPAND, 10);
    
    // Activity and expiring lists (side by side)
    wxBoxSizer* listsSizer = new wxBoxSizer(wxHORIZONTAL);
    
    // Recent activity
    wxStaticBox* activityBox = new wxStaticBox(this, wxID_ANY, "Recent Activity");
    wxStaticBoxSizer* activityBoxSizer = new wxStaticBoxSizer(activityBox, wxVERTICAL);
    activityList = new wxListCtrl(activityBox, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                  wxLC_REPORT | wxLC_SINGLE_SEL);
    activityList->InsertColumn(0, "Time", wxLIST_FORMAT_LEFT, 150);
    activityList->InsertColumn(1, "Event", wxLIST_FORMAT_LEFT, 300);
    activityList->InsertColumn(2, "Status", wxLIST_FORMAT_LEFT, 100);
    activityBoxSizer->Add(activityList, 1, wxEXPAND);
    listsSizer->Add(activityBoxSizer, 1, wxALL | wxEXPAND, 5);
    
    // Expiring soon
    wxStaticBox* expiringBox = new wxStaticBox(this, wxID_ANY, "Expiring Soon");
    wxStaticBoxSizer* expiringBoxSizer = new wxStaticBoxSizer(expiringBox, wxVERTICAL);
    expiringList = new wxListCtrl(expiringBox, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                  wxLC_REPORT | wxLC_SINGLE_SEL);
    expiringList->InsertColumn(0, "Name", wxLIST_FORMAT_LEFT, 200);
    expiringList->InsertColumn(1, "Type", wxLIST_FORMAT_LEFT, 100);
    expiringList->InsertColumn(2, "Expires", wxLIST_FORMAT_LEFT, 120);
    expiringBoxSizer->Add(expiringList, 1, wxEXPAND);
    listsSizer->Add(expiringBoxSizer, 1, wxALL | wxEXPAND, 5);
    
    mainSizer->Add(listsSizer, 1, wxALL | wxEXPAND, 10);
    
    SetSizer(mainSizer);
}

void DashboardPanel::Refresh() {
    UpdateStatistics();
    UpdateHealthIndicators();
    UpdateResourceUsage();
    UpdateActivityList();
    UpdateExpiringList();
}

void DashboardPanel::UpdateStatistics() {
    try {
        auto status = apiClient->GetStatus();
        
        if (status.contains("domains")) {
            domainsCount->SetLabel(wxString::Format("%d", status["domains"].get<int>()));
        }
        if (status.contains("certificates")) {
            certificatesCount->SetLabel(wxString::Format("%d", status["certificates"].get<int>()));
        }
        if (status.contains("vms")) {
            vmsCount->SetLabel(wxString::Format("%d", status["vms"].get<int>()));
        }
        if (status.contains("modules")) {
            modulesCount->SetLabel(wxString::Format("%d", status["modules"].get<int>()));
        }
    } catch (const std::exception& e) {
        // Handle error
    }
}

void DashboardPanel::UpdateHealthIndicators() {
    try {
        auto health = apiClient->GetHealth();
        
        // Update health indicators based on response
        // TODO: Implement actual health check logic
    } catch (const std::exception& e) {
        // Handle error
    }
}

void DashboardPanel::UpdateResourceUsage() {
    // TODO: Get actual resource usage from API
    cpuGauge->SetValue(25);
    memoryGauge->SetValue(45);
    diskGauge->SetValue(60);
}

void DashboardPanel::UpdateActivityList() {
    activityList->DeleteAllItems();
    
    // TODO: Get recent activity from API
    // Add sample data
    long itemId = activityList->InsertItem(0, wxDateTime::Now().Format("%Y-%m-%d %H:%M:%S"));
    activityList->SetItem(itemId, 1, "System started");
    activityList->SetItem(itemId, 2, "Success");
}

void DashboardPanel::UpdateExpiringList() {
    expiringList->DeleteAllItems();
    
    // TODO: Get expiring domains/certificates from API
}

} // namespace stratos::gui
