#include "stratos/gui/VMPanel.hpp"
#include <wx/sizer.h>
#include <wx/stattext.h>

namespace stratos::gui {

VMPanel::VMPanel(wxWindow* parent, ApiClient* client)
    : wxPanel(parent, wxID_ANY)
    , apiClient(client)
    , vmList(nullptr)
{
    CreateUI();
    Refresh();
}

void VMPanel::CreateUI() {
    wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);
    
    wxStaticText* title = new wxStaticText(this, wxID_ANY, "VM Instance Management");
    title->SetFont(wxFont(18, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
    mainSizer->Add(title, 0, wxALL | wxEXPAND, 10);
    
    vmList = new wxDataViewListCtrl(this, wxID_ANY);
    vmList->AppendTextColumn("Instance ID", wxDATAVIEW_CELL_INERT, 120, wxALIGN_LEFT);
    vmList->AppendTextColumn("Provider", wxDATAVIEW_CELL_INERT, 100, wxALIGN_LEFT);
    vmList->AppendTextColumn("Type", wxDATAVIEW_CELL_INERT, 100, wxALIGN_LEFT);
    vmList->AppendTextColumn("Region", wxDATAVIEW_CELL_INERT, 100, wxALIGN_LEFT);
    vmList->AppendTextColumn("Status", wxDATAVIEW_CELL_INERT, 100, wxALIGN_LEFT);
    vmList->AppendTextColumn("Public IP", wxDATAVIEW_CELL_INERT, 120, wxALIGN_LEFT);
    
    mainSizer->Add(vmList, 1, wxALL | wxEXPAND, 10);
    SetSizer(mainSizer);
}

void VMPanel::Refresh() {
    vmList->DeleteAllItems();
    
    try {
        auto vms = apiClient->ListVMs();
        for (const auto& vm : vms) {
            wxVector<wxVariant> data;
            data.push_back(wxVariant(vm.id));
            data.push_back(wxVariant(vm.provider));
            data.push_back(wxVariant(vm.instanceType));
            data.push_back(wxVariant(vm.region));
            data.push_back(wxVariant(vm.status));
            data.push_back(wxVariant(vm.publicIp));
            vmList->PrependItem(data);
        }
    } catch (...) {}
}

} // namespace stratos::gui
