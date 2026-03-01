#ifndef STRATOS_GUI DASHPANEL_HPP
#define STRATOS_GUI_DASHPANEL_HPP

#include <wx/wx.h>
#include <wx/gauge.h>
#include <wx/stattext.h>
#include <wx/listctrl.h>
#include "stratos/gui/ApiClient.hpp"

namespace stratos::gui {

/**
 * @brief Dashboard panel showing system overview
 */
class DashboardPanel : public wxPanel {
public:
    DashboardPanel(wxWindow* parent, ApiClient* client);
    
    void Refresh();
    
private:
    ApiClient* apiClient;
    
    // Status cards
    wxStaticText* domainsCount;
    wxStaticText* certificatesCount;
    wxStaticText* vmsCount;
    wxStaticText* modulesCount;
    
    // Health indicators
    wxStaticBitmap* coreHealth;
    wxStaticBitmap* dbHealth;
    wxStaticBitmap* webHealth;
    
    // System resources
    wxGauge* cpuGauge;
    wxGauge* memoryGauge;
    wxGauge* diskGauge;
    
    // Recent activity list
    wxListCtrl* activityList;
    
    // Expiring soon list
    wxListCtrl* expiringList;
    
    void CreateUI();
    void UpdateStatistics();
    void UpdateHealthIndicators();
    void UpdateResourceUsage();
    void UpdateActivityList();
    void UpdateExpiringList();
};

} // namespace stratos::gui

#endif // STRATOS_GUI_DASHPANEL_HPP
