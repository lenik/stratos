#include "stratos/gui/IPPanel.hpp"
#include <wx/sizer.h>
#include <wx/stattext.h>

namespace stratos::gui {

IPPanel::IPPanel(wxWindow* parent, ApiClient* client)
    : wxPanel(parent, wxID_ANY)
    , apiClient(client)
    , ipList(nullptr)
{
    CreateUI();
    Refresh();
}

void IPPanel::CreateUI() {
    wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);
    
    wxStaticText* title = new wxStaticText(this, wxID_ANY, "IP Address Management");
    title->SetFont(wxFont(18, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
    mainSizer->Add(title, 0, wxALL | wxEXPAND, 10);
    
    ipList = new wxDataViewListCtrl(this, wxID_ANY);
    ipList->AppendTextColumn("IP Address", wxDATAVIEW_CELL_INERT, 150, wxALIGN_LEFT);
    ipList->AppendTextColumn("Provider", wxDATAVIEW_CELL_INERT, 100, wxALIGN_LEFT);
    ipList->AppendTextColumn("Allocation ID", wxDATAVIEW_CELL_INERT, 150, wxALIGN_LEFT);
    ipList->AppendTextColumn("Associated", wxDATAVIEW_CELL_INERT, 150, wxALIGN_LEFT);
    ipList->AppendTextColumn("Region", wxDATAVIEW_CELL_INERT, 100, wxALIGN_LEFT);
    ipList->AppendTextColumn("Status", wxDATAVIEW_CELL_INERT, 100, wxALIGN_LEFT);
    
    mainSizer->Add(ipList, 1, wxALL | wxEXPAND, 10);
    SetSizer(mainSizer);
}

void IPPanel::Refresh() {
    ipList->DeleteAllItems();
    
    try {
        auto ips = apiClient->ListIPs();
        for (const auto& ip : ips) {
            wxVector<wxVariant> data;
            data.push_back(wxVariant(ip.ipAddress));
            data.push_back(wxVariant(ip.provider));
            data.push_back(wxVariant(ip.allocationId));
            data.push_back(wxVariant(ip.associatedInstance));
            data.push_back(wxVariant(ip.region));
            data.push_back(wxVariant(ip.status));
            ipList->PrependItem(data);
        }
    } catch (...) {}
}

} // namespace stratos::gui
