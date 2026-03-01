#ifndef STRATOS_GUI_VMPANEL_HPP
#define STRATOS_GUI_VMPANEL_HPP

#include "ApiClient.hpp"

#include <wx/dataview.h>
#include <wx/wx.h>

namespace stratos::gui {

class VMPanel : public wxPanel {
public:
    VMPanel(wxWindow* parent, ApiClient* client);
    void Refresh();
    
private:
    ApiClient* apiClient;
    wxDataViewListCtrl* vmList;
    
    void CreateUI();
};

} // namespace stratos::gui

#endif // STRATOS_GUI_VMPANEL_HPP
