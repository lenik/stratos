#ifndef STRATOS_GUI_DOMAINPANEL_HPP
#define STRATOS_GUI_DOMAINPANEL_HPP

#include "ApiClient.hpp"

#include <wx/dataview.h>
#include <wx/toolbar.h>
#include <wx/wx.h>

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
};

} // namespace stratos::gui

#endif // STRATOS_GUI_DOMAINPANEL_HPP
