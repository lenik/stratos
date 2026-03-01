#ifndef STRATOS_GUI_DOMAINPANEL_HPP
#define STRATOS_GUI_DOMAINPANEL_HPP

#include <wx/wx.h>
#include <wx/dataview.h>
#include <wx/toolbar.h>
#include "stratos/gui/ApiClient.hpp"

namespace stratos::gui {

/**
 * @brief Domain management panel
 */
class DomainPanel : public wxPanel {
public:
    DomainPanel(wxWindow* parent, ApiClient* client);
    
    void Refresh();
    
private:
    ApiClient* apiClient;
    wxDataViewListCtrl* domainList;
    wxToolBar* toolBar;
    
    void CreateUI();
    void LoadDomains();
    
    // Event handlers
    void OnRegisterDomain(wxCommandEvent& event);
    void OnRenewDomain(wxCommandEvent& event);
    void OnDeleteDomain(wxCommandEvent& event);
    void OnConfigureDNS(wxCommandEvent& event);
    void OnRequestCert(wxCommandEvent& event);
    void OnRefresh(wxCommandEvent& event);
    
    wxDECLARE_EVENT_TABLE();
};

wxBEGIN_EVENT_TABLE(DomainPanel, wxPanel)
    EVT_MENU(2001, DomainPanel::OnRegisterDomain)
    EVT_MENU(2002, DomainPanel::OnRenewDomain)
    EVT_MENU(2003, DomainPanel::OnDeleteDomain)
    EVT_MENU(2004, DomainPanel::OnConfigureDNS)
    EVT_MENU(2005, DomainPanel::OnRequestCert)
    EVT_MENU(2006, DomainPanel::OnRefresh)
wxEND_EVENT_TABLE()

} // namespace stratos::gui

#endif // STRATOS_GUI_DOMAINPANEL_HPP
