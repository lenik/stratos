#ifndef STRATOS_GUI_STRATOSAPP_HPP
#define STRATOS_GUI_STRATOSAPP_HPP

#include <wx/wx.h>

namespace stratos::gui {

class MainFrame;

/**
 * @brief Main application class
 */
class StratosApp : public wxApp {
public:
    bool OnInit() override;
    int OnExit() override;
    void OnFatalException() override;
    
private:
    MainFrame* frame = nullptr;
};

} // namespace stratos::gui

#endif // STRATOS_GUI_STRATOSAPP_HPP
