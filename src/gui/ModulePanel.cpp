#include "stratos/gui/ModulePanel.hpp"
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/button.h>
#include <wx/msgdlg.h>

namespace stratos::gui {

ModulePanel::ModulePanel(wxWindow* parent, ApiClient* client)
    : wxPanel(parent, wxID_ANY)
    , apiClient(client)
    , moduleList(nullptr)
{
    CreateUI();
    Refresh();
}

void ModulePanel::CreateUI() {
    wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);
    
    // Title
    wxStaticText* title = new wxStaticText(this, wxID_ANY, "Module Management");
    title->SetFont(wxFont(18, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
    mainSizer->Add(title, 0, wxALL | wxEXPAND, 10);
    
    // Module list
    moduleList = new wxDataViewListCtrl(this, wxID_ANY);
    moduleList->AppendTextColumn("Module", wxDATAVIEW_CELL_INERT, 150, wxALIGN_LEFT);
    moduleList->AppendTextColumn("Version", wxDATAVIEW_CELL_INERT, 100, wxALIGN_LEFT);
    moduleList->AppendTextColumn("Status", wxDATAVIEW_CELL_INERT, 100, wxALIGN_LEFT);
    moduleList->AppendTextColumn("Health", wxDATAVIEW_CELL_INERT, 100, wxALIGN_LEFT);
    moduleList->AppendTextColumn("Enabled", wxDATAVIEW_CELL_INERT, 80, wxALIGN_LEFT);
    
    // Action buttons
    wxBoxSizer* buttonSizer = new wxBoxSizer(wxHORIZONTAL);
    
    wxButton* installBtn = new wxButton(this, wxID_ANY, "Install Module");
    installBtn->Bind(wxEVT_BUTTON, &ModulePanel::OnInstall, this);
    buttonSizer->Add(installBtn, 0, wxALL, 5);
    
    wxButton* configureBtn = new wxButton(this, wxID_ANY, "Configure");
    configureBtn->Bind(wxEVT_BUTTON, &ModulePanel::OnConfigure, this);
    buttonSizer->Add(configureBtn, 0, wxALL, 5);
    
    wxButton* startBtn = new wxButton(this, wxID_ANY, "Start");
    startBtn->Bind(wxEVT_BUTTON, &ModulePanel::OnStart, this);
    buttonSizer->Add(startBtn, 0, wxALL, 5);
    
    wxButton* stopBtn = new wxButton(this, wxID_ANY, "Stop");
    stopBtn->Bind(wxEVT_BUTTON, &ModulePanel::OnStop, this);
    buttonSizer->Add(stopBtn, 0, wxALL, 5);
    
    wxButton* refreshBtn = new wxButton(this, wxID_ANY, "Refresh");
    refreshBtn->Bind(wxEVT_BUTTON, &ModulePanel::OnRefresh, this);
    buttonSizer->Add(refreshBtn, 0, wxALL, 5);
    
    mainSizer->Add(moduleList, 1, wxALL | wxEXPAND, 10);
    mainSizer->Add(buttonSizer, 0, wxALL, 5);
    
    SetSizer(mainSizer);
}

void ModulePanel::Refresh() {
    moduleList->DeleteAllItems();
    
    try {
        auto modules = apiClient->ListModules();
        
        for (const auto& module : modules) {
            wxVector<wxVariant> data;
            data.push_back(wxVariant(module.name));
            data.push_back(wxVariant(module.version));
            data.push_back(wxVariant(module.status));
            data.push_back(wxVariant(module.health));
            data.push_back(wxVariant(module.enabled ? "Yes" : "No"));
            moduleList->PrependItem(data);
        }
    } catch (const std::exception& e) {
        wxMessageBox(wxString::Format("Error loading modules: %s", e.what()),
                    "Error", wxOK | wxICON_ERROR);
    }
}

void ModulePanel::OnInstall(wxCommandEvent& event) {
    // TODO: Show module installation dialog
    wxMessageBox("Module installation dialog will be implemented", "Info", wxOK | wxICON_INFORMATION);
}

void ModulePanel::OnConfigure(wxCommandEvent& event) {
    // TODO: Show module configuration dialog
    wxMessageBox("Module configuration will be implemented", "Info", wxOK | wxICON_INFORMATION);
}

void ModulePanel::OnStart(wxCommandEvent& event) {
    // TODO: Implement module start
    wxMessageBox("Module start will be implemented", "Info", wxOK | wxICON_INFORMATION);
}

void ModulePanel::OnStop(wxCommandEvent& event) {
    // TODO: Implement module stop
    wxMessageBox("Module stop will be implemented", "Info", wxOK | wxICON_INFORMATION);
}

void ModulePanel::OnRefresh(wxCommandEvent& event) {
    Refresh();
}

} // namespace stratos::gui
