#ifndef STRATOS_GUI_IPPANEL_HPP
#define STRATOS_GUI_IPPANEL_HPP

#include <wx/wx.h>
#include <wx/dataview.h>
#include "stratos/gui/ApiClient.hpp"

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
