/**
 * @file MainFrame.cpp
 * @brief MakoSlicer Professional - Main Application Window Implementation
 */

#include "MainFrame.hpp"
#include "Plater.hpp"
#include "ParametersPanel.hpp"
#include "../core/mako_slicer.hpp"
#include <wx/filedlg.h>
#include <wx/msgdlg.h>
#include <wx/aboutdlg.h>

namespace mako {
namespace gui {

// Event table
wxBEGIN_EVENT_TABLE(MainFrame, wxFrame)
    EVT_MENU(wxID_NEW, MainFrame::OnNew)
    EVT_MENU(wxID_OPEN, MainFrame::OnOpen)
    EVT_MENU(wxID_SAVE, MainFrame::OnSave)
    EVT_MENU(wxID_EXIT, MainFrame::OnExit)
    EVT_MENU(wxID_ABOUT, MainFrame::OnAbout)
    EVT_MENU(ID_SLICE, MainFrame::OnSlice)
    EVT_MENU(ID_PREFERENCES, MainFrame::OnPreferences)
wxEND_EVENT_TABLE()

MainFrame::MainFrame(wxWindow* parent)
    : wxFrame(parent, wxID_ANY, wxT("MakoSlicer Professional v2.0"), 
              wxDefaultPosition, wxSize(1600, 1000))
    , m_menuBar(nullptr)
    , m_toolBar(nullptr) 
    , m_statusBar(nullptr)
    , m_plater(nullptr)
    , m_parametersPanel(nullptr)
{
    // Initialize core slicer
    try {
        m_slicer = std::make_unique<mako::core::MakoSlicer>();
    } catch (const std::exception& e) {
        wxMessageBox(
            wxString::Format(wxT("Failed to initialize slicer core:\n%s"), e.what()),
            wxT("Initialization Error"),
            wxOK | wxICON_ERROR
        );
    }
    
    // Set application icon (TODO: Add proper icon resource)
    // SetIcon(wxIcon(mako_icon_xpm));
    
    // Create UI components
    CreateMenuBar();
    CreateToolBar();
    CreateStatusBar();
    CreateLayout();
    ApplyModernStyling();
    
    // Center on screen
    CenterOnScreen();
    
    // Set minimum size
    SetMinSize(wxSize(1200, 800));
    
    // Update initial status
    SetStatusText(wxT("Ready - MakoSlicer Professional"));
}

MainFrame::~MainFrame() {
    // Cleanup AUI manager
    m_auiManager.UnInit();
}

void MainFrame::CreateMenuBar() {
    m_menuBar = new wxMenuBar();
    
    // File Menu
    wxMenu* fileMenu = new wxMenu();
    fileMenu->Append(wxID_NEW, wxT("&New Project\tCtrl+N"), 
                     wxT("Create a new project"));
    fileMenu->Append(wxID_OPEN, wxT("&Open STL...\tCtrl+O"), 
                     wxT("Load STL file"));
    fileMenu->AppendSeparator();
    fileMenu->Append(wxID_SAVE, wxT("&Save Project\tCtrl+S"), 
                     wxT("Save current project"));
    fileMenu->AppendSeparator();
    fileMenu->Append(wxID_EXIT, wxT("E&xit\tAlt+F4"), 
                     wxT("Exit MakoSlicer"));
    m_menuBar->Append(fileMenu, wxT("&File"));
    
    // Tools Menu  
    wxMenu* toolsMenu = new wxMenu();
    toolsMenu->Append(ID_SLICE, wxT("&Slice Model\tF5"), 
                      wxT("Generate G-code from loaded model"));
    toolsMenu->AppendSeparator();
    toolsMenu->Append(ID_PREFERENCES, wxT("&Preferences\tCtrl+,"), 
                      wxT("Open preferences dialog"));
    m_menuBar->Append(toolsMenu, wxT("&Tools"));
    
    // Help Menu
    wxMenu* helpMenu = new wxMenu();
    helpMenu->Append(wxID_ABOUT, wxT("&About MakoSlicer"), 
                     wxT("Show information about MakoSlicer"));
    m_menuBar->Append(helpMenu, wxT("&Help"));
    
    SetMenuBar(m_menuBar);
}

void MainFrame::CreateToolBar() {
    m_toolBar = CreateToolBar(wxTB_HORIZONTAL | wxTB_TEXT | wxTB_FLAT);
    
    // Add toolbar buttons (TODO: Add proper icon resources)
    m_toolBar->AddTool(wxID_OPEN, wxT("Open"), wxNullBitmap, 
                       wxT("Load STL file"));
    m_toolBar->AddSeparator();
    m_toolBar->AddTool(ID_SLICE, wxT("Slice"), wxNullBitmap, 
                       wxT("Generate G-code"));
    
    m_toolBar->Realize();
}

void MainFrame::CreateStatusBar() {
    m_statusBar = CreateStatusBar(3);
    SetStatusText(wxT("Ready"), 0);
    SetStatusText(wxT("No model loaded"), 1); 
    SetStatusText(wxT("MakoSlicer Professional"), 2);
}

void MainFrame::CreateLayout() {
    // Initialize AUI manager
    m_auiManager.SetManagedWindow(this);
    
    // Create main panels
    m_plater = new Plater(this);
    m_parametersPanel = new ParametersPanel(this);
    
    // Add panes to AUI manager
    m_auiManager.AddPane(m_plater, 
                        wxAuiPaneInfo()
                        .Name(wxT("plater"))
                        .Caption(wxT("3D Workspace"))
                        .Center()
                        .CloseButton(false)
                        .MaximizeButton(true));
    
    m_auiManager.AddPane(m_parametersPanel,
                        wxAuiPaneInfo()
                        .Name(wxT("parameters"))  
                        .Caption(wxT("Print Parameters"))
                        .Right()
                        .CloseButton(false)
                        .MinSize(350, 400)
                        .BestSize(400, 600));
    
    // Commit layout
    m_auiManager.Update();
}

void MainFrame::ApplyModernStyling() {
    // TODO: Apply modern dark/light theme styling
    // Set background colors, fonts, etc.
    SetBackgroundColour(wxColour(50, 50, 50));  // Dark theme
}

// Event Handlers

void MainFrame::OnNew(wxCommandEvent& WXUNUSED(event)) {
    // TODO: Clear current project and reset workspace
    SetStatusText(wxT("New project created"));
}

void MainFrame::OnOpen(wxCommandEvent& WXUNUSED(event)) {
    wxFileDialog openFileDialog(
        this,
        wxT("Load STL Model"),
        wxEmptyString,
        wxEmptyString,
        wxT("STL files (*.stl)|*.stl|All files (*.*)|*.*"),
        wxFD_OPEN | wxFD_FILE_MUST_EXIST
    );
    
    if (openFileDialog.ShowModal() == wxID_OK) {
        wxString filePath = openFileDialog.GetPath();
        LoadSTLFile(filePath);
    }
}

void MainFrame::OnSave(wxCommandEvent& WXUNUSED(event)) {
    // TODO: Implement project save functionality
    SetStatusText(wxT("Project saved"));
}

void MainFrame::OnExit(wxCommandEvent& WXUNUSED(event)) {
    Close(true);
}

void MainFrame::OnAbout(wxCommandEvent& WXUNUSED(event)) {
    wxAboutDialogInfo info;
    info.SetName(wxT("MakoSlicer Professional"));
    info.SetVersion(wxT("2.0"));
    info.SetDescription(wxT("Professional 3D Printing Slicer\n\nBuilt for the makers community with advanced AI optimization\nand industry-leading slicing algorithms."));
    info.SetCopyright(wxT("© 2025 MakoSlicer Project"));
    info.AddDeveloper(wxT("MakoSlicer Development Team"));
    
    wxAboutBox(info, this);
}

void MainFrame::OnSlice(wxCommandEvent& WXUNUSED(event)) {
    if (!m_slicer) {
        wxMessageBox(wxT("Slicer not initialized!"), wxT("Error"), wxOK | wxICON_ERROR);
        return;
    }
    
    // TODO: Get current model and parameters, then slice
    SetStatusText(wxT("Slicing model..."));
    
    // For now, show placeholder
    wxMessageBox(
        wxT("🚀 Slicing Integration Ready!\n\nYour working slicer core will be called here.\nSTL → G-code generation using proven algorithms."), 
        wxT("MakoSlicer Professional"), 
        wxOK | wxICON_INFORMATION
    );
    
    SetStatusText(wxT("Slicing complete"));
}

void MainFrame::OnPreferences(wxCommandEvent& WXUNUSED(event)) {
    // TODO: Show preferences dialog
    wxMessageBox(wxT("Preferences dialog will be implemented here"), 
                wxT("Preferences"), wxOK | wxICON_INFORMATION);
}

void MainFrame::LoadSTLFile(const wxString& filepath) {
    SetStatusText(wxT("Loading STL file..."));
    
    // TODO: Integrate with existing STL loading code
    // Use the proven STL loading functions from simple_test.cpp
    
    // For now, show that file was selected
    wxString filename = wxFileName(filepath).GetFullName();
    SetStatusText(wxString::Format(wxT("Loaded: %s"), filename), 1);
    
    // TODO: Update 3D viewer with model
    if (m_plater) {
        m_plater->LoadModel(filepath);
    }
}

void MainFrame::SaveProject(const wxString& filepath) {
    // TODO: Implement project save functionality
    SetStatusText(wxString::Format(wxT("Saved project: %s"), filepath));
}

} // namespace gui  
} // namespace mako