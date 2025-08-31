/**
 * @file MakoApp.hpp
 * @brief MakoSlicer Professional - Main Application Class
 */

#pragma once

#include <wx/wx.h>
#include <memory>

namespace mako {
namespace gui {

/**
 * @brief Main application class for MakoSlicer Professional
 * 
 * Following wxWidgets application architecture pattern used by
 * PrusaSlicer and OrcaSlicer for proven reliability.
 */
class MakoApp : public wxApp {
public:
    /**
     * @brief Initialize application
     * @return true if initialization successful
     */
    bool OnInit() override;
    
    /**
     * @brief Cleanup on application exit
     * @return Exit code
     */
    int OnExit() override;
    
    /**
     * @brief Handle unhandled exceptions
     */
    void OnUnhandledException() override;

private:
    // Application state and configuration will be added here
};

} // namespace gui
} // namespace mako