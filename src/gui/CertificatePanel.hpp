#ifndef STRATOS_GUI_CERTIFICATEPANEL_HPP
#define STRATOS_GUI_CERTIFICATEPANEL_HPP

#include "ApiClient.hpp"

#include <wx/dataview.h>
#include <wx/wx.h>

namespace stratos::gui {

class CertificatePanel : public wxPanel {
public:
    CertificatePanel(wxWindow* parent, ApiClient* client);
    void Refresh();
    
private:
    ApiClient* apiClient;
    wxDataViewListCtrl* certList;
    
    void CreateUI();
};

} // namespace stratos::gui

#endif // STRATOS_GUI_CERTIFICATEPANEL_HPP
