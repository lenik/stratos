#include "stratos/gui/CertificatePanel.hpp"
#include <wx/sizer.h>
#include <wx/stattext.h>

namespace stratos::gui {

CertificatePanel::CertificatePanel(wxWindow* parent, ApiClient* client)
    : wxPanel(parent, wxID_ANY)
    , apiClient(client)
    , certList(nullptr)
{
    CreateUI();
    Refresh();
}

void CertificatePanel::CreateUI() {
    wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);
    
    wxStaticText* title = new wxStaticText(this, wxID_ANY, "Certificate Management");
    title->SetFont(wxFont(18, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
    mainSizer->Add(title, 0, wxALL | wxEXPAND, 10);
    
    certList = new wxDataViewListCtrl(this, wxID_ANY);
    certList->AppendTextColumn("Domain", wxDATAVIEW_CELL_INERT, 200, wxALIGN_LEFT);
    certList->AppendTextColumn("Issuer", wxDATAVIEW_CELL_INERT, 150, wxALIGN_LEFT);
    certList->AppendTextColumn("Issued", wxDATAVIEW_CELL_INERT, 100, wxALIGN_LEFT);
    certList->AppendTextColumn("Expires", wxDATAVIEW_CELL_INERT, 100, wxALIGN_LEFT);
    certList->AppendTextColumn("Status", wxDATAVIEW_CELL_INERT, 100, wxALIGN_LEFT);
    
    mainSizer->Add(certList, 1, wxALL | wxEXPAND, 10);
    SetSizer(mainSizer);
}

void CertificatePanel::Refresh() {
    certList->DeleteAllItems();
    
    try {
        auto certs = apiClient->ListCertificates();
        for (const auto& cert : certs) {
            wxVector<wxVariant> data;
            data.push_back(wxVariant(cert.domain));
            data.push_back(wxVariant(cert.issuer));
            data.push_back(wxVariant(cert.issuedDate));
            data.push_back(wxVariant(cert.expirationDate));
            data.push_back(wxVariant(cert.status));
            certList->PrependItem(data);
        }
    } catch (...) {}
}

} // namespace stratos::gui
