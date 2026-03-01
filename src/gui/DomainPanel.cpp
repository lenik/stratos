#include "stratos/gui/DomainPanel.hpp"
#include <wx/sizer.h>
#include <wx/msgdlg.h>
#include <wx/textdlg.h>

namespace stratos::gui {

DomainPanel::DomainPanel(wxWindow* parent, ApiClient* client)
    : wxPanel(parent, wxID_ANY)
    , apiClient(client)
    , domainList(nullptr)
    , toolBar(nullptr)
{
    CreateUI();
    Refresh();
}

void DomainPanel::CreateUI() {
    wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);
    
    // Title
    wxStaticText* title = new wxStaticText(this, wxID_ANY, "Domain Management");
    title->SetFont(wxFont(18, wxFONTFAMILY_DEFAULT, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
    mainSizer->Add(title, 0, wxALL | wxEXPAND, 10);
    
    // Toolbar
    toolBar = CreateToolBar(wxTB_HORIZONTAL | wxTB_FLAT | wxTB_NODIVIDER);
    toolBar->AddTool(2001, "Register", wxArtProvider::GetBitmap(wxART_PLUS, wxART_BUTTON), "Register new domain");
    toolBar->AddTool(2002, "Renew", wxArtProvider::GetBitmap(wxART_REDO, wxART_BUTTON), "Renew selected domain");
    toolBar->AddTool(2003, "Delete", wxArtProvider::GetBitmap(wxART_DELETE, wxART_BUTTON), "Delete selected domain");
    toolBar->AddSeparator();
    toolBar->AddTool(2004, "DNS", wxArtProvider::GetBitmap(wxART_NETWORK, wxART_BUTTON), "Configure DNS");
    toolBar->AddTool(2005, "Certificate", wxArtProvider::GetBitmap(wxART_CERTIFICATE, wxART_BUTTON), "Request certificate");
    toolBar->AddSeparator();
    toolBar->AddTool(2006, "Refresh", wxArtProvider::GetBitmap(wxART_REDO, wxART_BUTTON), "Refresh list");
    toolBar->Realize();
    
    // Domain list
    domainList = new wxDataViewListCtrl(this, wxID_ANY);
    domainList->AppendTextColumn("Domain", wxDATAVIEW_CELL_INERT, 200, wxALIGN_LEFT);
    domainList->AppendTextColumn("Registrar", wxDATAVIEW_CELL_INERT, 120, wxALIGN_LEFT);
    domainList->AppendTextColumn("Registration Date", wxDATAVIEW_CELL_INERT, 100, wxALIGN_LEFT);
    domainList->AppendTextColumn("Expiration Date", wxDATAVIEW_CELL_INERT, 100, wxALIGN_LEFT);
    domainList->AppendTextColumn("Status", wxDATAVIEW_CELL_INERT, 80, wxALIGN_LEFT);
    domainList->AppendTextColumn("Auto Renew", wxDATAVIEW_CELL_INERT, 80, wxALIGN_LEFT);
    
    mainSizer->Add(domainList, 1, wxALL | wxEXPAND, 10);
    
    SetSizer(mainSizer);
}

void DomainPanel::Refresh() {
    LoadDomains();
}

void DomainPanel::LoadDomains() {
    domainList->DeleteAllItems();
    
    try {
        auto domains = apiClient->ListDomains();
        
        for (const auto& domain : domains) {
            wxVector<wxVariant> data;
            data.push_back(wxVariant(domain.name));
            data.push_back(wxVariant(domain.registrar));
            data.push_back(wxVariant(domain.registrationDate));
            data.push_back(wxVariant(domain.expirationDate));
            data.push_back(wxVariant(domain.status));
            data.push_back(wxVariant(domain.autoRenew ? "Yes" : "No"));
            domainList->PrependItem(data);
        }
    } catch (const std::exception& e) {
        wxMessageBox(wxString::Format("Error loading domains: %s", e.what()),
                    "Error", wxOK | wxICON_ERROR);
    }
}

void DomainPanel::OnRegisterDomain(wxCommandEvent& event) {
    wxString domainName = wxGetTextFromUser("Enter domain name:", "Register Domain");
    if (domainName.IsEmpty()) {
        return;
    }
    
    wxString registrar = wxGetTextFromUser("Enter registrar (e.g., namecheap):", "Registrar", "namecheap");
    if (registrar.IsEmpty()) {
        return;
    }
    
    try {
        if (apiClient->RegisterDomain(domainName.ToStdString(), registrar.ToStdString())) {
            wxMessageBox("Domain registered successfully", "Success", wxOK | wxICON_INFORMATION);
            Refresh();
        } else {
            wxMessageBox("Failed to register domain", "Error", wxOK | wxICON_ERROR);
        }
    } catch (const std::exception& e) {
        wxMessageBox(wxString::Format("Error: %s", e.what()), "Error", wxOK | wxICON_ERROR);
    }
}

void DomainPanel::OnRenewDomain(wxCommandEvent& event) {
    // TODO: Implement domain renewal
    wxMessageBox("Domain renewal will be implemented", "Info", wxOK | wxICON_INFORMATION);
}

void DomainPanel::OnDeleteDomain(wxCommandEvent& event) {
    // TODO: Implement domain deletion
    wxMessageBox("Domain deletion will be implemented", "Info", wxOK | wxICON_INFORMATION);
}

void DomainPanel::OnConfigureDNS(wxCommandEvent& event) {
    // TODO: Implement DNS configuration
    wxMessageBox("DNS configuration will be implemented", "Info", wxOK | wxICON_INFORMATION);
}

void DomainPanel::OnRequestCert(wxCommandEvent& event) {
    // TODO: Implement certificate request
    wxMessageBox("Certificate request will be implemented", "Info", wxOK | wxICON_INFORMATION);
}

void DomainPanel::OnRefresh(wxCommandEvent& event) {
    Refresh();
}

} // namespace stratos::gui
