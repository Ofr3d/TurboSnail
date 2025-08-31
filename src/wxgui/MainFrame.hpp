/**
 * @file MainFrame.hpp
 * @brief MakoSlicer Professional - Main Application Window
 * 
 * Following PrusaSlicer MainFrame architecture:
 * - Menu bar with File, Edit, View, Tools, Help
 * - Toolbar with common actions  
 * - Central plater for 3D workspace
 * - Side panels for parameters and controls
 * - Status bar with progress and information
 */

#pragma once

#include <wx/wx.h>
#include <wx/splitter.h>
#include <wx/aui/aui.h>
#include <memory>

// Forward declarations
namespace mako {
namespace core {
    class MakoSlicer;
}
}

namespace mako {
namespace gui {

class Plater;
class ParametersPanel;

/**
 * @brief Main application window
 * 
 * Professional 3D slicer interface with:
 * - 3D model viewer and manipulation
 * - Parameter controls and validation  
 * - Print preview and analysis
 * - Progress tracking and status
 */
class MainFrame : public wxFrame {
public:
    /**
     * @brief Constructor
     * @param parent Parent window (usually nullptr for main frame)
     */
    explicit MainFrame(wxWindow* parent = nullptr);
    
    /**
     * @brief Destructor
     */
    virtual ~MainFrame();

private:
    // UI Layout Methods
    void CreateMenuBar();
    void CreateToolBar(); 
    void CreateStatusBar();
    void CreateLayout();
    void ApplyModernStyling();
    
    // Event Handlers
    void OnNew(wxCommandEvent& event);
    void OnOpen(wxCommandEvent& event);
    void OnSave(wxCommandEvent& event);
    void OnExit(wxCommandEvent& event);
    void OnAbout(wxCommandEvent& event);
    void OnSlice(wxCommandEvent& event);
    void OnPreferences(wxCommandEvent& event);
    
    // File Operations
    void LoadSTLFile(const wxString& filepath);
    void SaveProject(const wxString& filepath);
    
    // UI Components
    wxMenuBar* m_menuBar;
    wxToolBar* m_toolBar;
    wxStatusBar* m_statusBar;
    wxAuiManager m_auiManager;
    
    // Main Panels
    Plater* m_plater;                    // 3D workspace
    ParametersPanel* m_parametersPanel;  // Settings panel
    
    // Core Integration
    std::unique_ptr<mako::core::MakoSlicer> m_slicer;
    
    // Window IDs for events
    enum {
        ID_NEW = wxID_HIGHEST + 1,
        ID_SLICE,
        ID_PREFERENCES
    };
    
    DECLARE_EVENT_TABLE()
};

} // namespace gui
} // namespace mako