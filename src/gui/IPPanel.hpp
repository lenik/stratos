#ifndef STRATOS_GUI_IPPANEL_HPP
#define STRATOS_GUI_IPPANEL_HPP

#include "ApiClient.hpp"

#include <wx/dataview.h>
#include <wx/wx.h>

namespace stratos::gui {

class IPPanel : public wxPanel {
public:
    IPPanel(wxWindow* parent, ApiClient* client);
    void Refresh();
    
private:
    ApiClient* apiClient;
    wxDataViewListCtrl* ipList;
    
    void CreateUI();
};

} // namespace stratos::gui

#endif // STRATOS_GUI_IPPANEL_HPP
