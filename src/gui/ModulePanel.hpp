#ifndef STRATOS_GUI_MODULEPANEL_HPP
#define STRATOS_GUI_MODULEPANEL_HPP

#include <wx/wx.h>
#include <wx/dataview.h>
#include "stratos/gui/ApiClient.hpp"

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
    
    wxDECLARE_EVENT_TABLE();
};

wxBEGIN_EVENT_TABLE(ModulePanel, wxPanel)
    EVT_BUTTON(wxID_ANY, ModulePanel::OnInstall)
wxEND_EVENT_TABLE()

} // namespace stratos::gui

#endif // STRATOS_GUI_MODULEPANEL_HPP
