/**
 * @file MakoApp.cpp
 * @brief MakoSlicer Professional - Main Application Class
 * 
 * Following PrusaSlicer/OrcaSlicer architecture for proven reliability
 * Using wxWidgets for cross-platform native performance
 * 
 * SUMMIT MISSION: Build world-class 3D slicer GUI that rivals industry leaders
 */

#include "MakoApp.hpp"
#include "MainFrame.hpp"
#include <wx/msgdlg.h>
#include <wx/stdpaths.h>

namespace mako {
namespace gui {

IMPLEMENT_APP(MakoApp)

bool MakoApp::OnInit() {
    // Application name and vendor
    SetAppName(wxT("MakoSlicer"));
    SetVendorName(wxT("MakoSlicer"));
    
    // Initialize application
    wxMessageBox(
        wxT("🚀 MakoSlicer Professional Starting...\n\nUphill Journey Begins!"), 
        wxT("MakoSlicer Professional"), 
        wxOK | wxICON_INFORMATION
    );
    
    try {
        // Create main frame
        MainFrame* frame = new MainFrame();
        frame->Show(true);
        SetTopWindow(frame);
        
        return true;
        
    } catch (const std::exception& e) {
        wxMessageBox(
            wxString::Format(wxT("Failed to initialize MakoSlicer:\n%s"), e.what()),
            wxT("Initialization Error"),
            wxOK | wxICON_ERROR
        );
        return false;
    }
}

int MakoApp::OnExit() {
    // Cleanup application resources
    return wxApp::OnExit();
}

void MakoApp::OnUnhandledException() {
    wxMessageBox(
        wxT("An unhandled exception occurred!\nPlease report this issue."),
        wxT("Critical Error"),
        wxOK | wxICON_ERROR
    );
}

} // namespace gui
} // namespace mako