#ifndef STRATOS_GUI_MODULEPANEL_HPP
#define STRATOS_GUI_MODULEPANEL_HPP

#include "ApiClient.hpp"

#include <wx/dataview.h>
#include <wx/wx.h>

namespace stratos::gui {

class ModulePanel : public wxPanel {
public:
    ModulePanel(wxWindow* parent, ApiClient* client);
    void Refresh();
    
private:
    ApiClient* apiClient;
    wxDataViewListCtrl* moduleList;
    
    void CreateUI();
    
    // Event handlers
    void OnInstall(wxCommandEvent& event);
    void OnConfigure(wxCommandEvent& event);
    void OnStart(wxCommandEvent& event);
    void OnStop(wxCommandEvent& event);
    void OnRefresh(wxCommandEvent& event);
};

} // namespace stratos::gui

#endif // STRATOS_GUI_MODULEPANEL_HPP
