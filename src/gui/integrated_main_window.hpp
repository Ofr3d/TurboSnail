#pragma once

#include <QtWidgets/QMainWindow>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QSplitter>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QStackedWidget>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QToolBar>
#include <QtWidgets/QStatusBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QLabel>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QDockWidget>
#include <QtCore/QTimer>
#include <memory>

// Include all our custom widgets
#include "modern_ui/mako_main_window.hpp"
#include "parameter_panels/parameter_panel_system.hpp"
#include "viewport/advanced_3d_viewport.hpp"
#include "camera/camera_feed_widget.hpp"
#include "printer_management/printer_connection_panel.hpp"
#include "calibration/calibration_interface.hpp"
#include "support_painting/support_painter.hpp"
#include "printer_config/printer_config_widget.hpp"

#include "../parameters/print_parameters.hpp"
#include "../materials/filament_database.hpp"

namespace mako {
namespace gui {

/**
 * @brief Comprehensive integrated main window combining all MakoSlicer features
 */
class IntegratedMainWindow : public QMainWindow {
    Q_OBJECT

private:
    // === CORE SYSTEMS ===
    std::unique_ptr<mako::parameters::PrintParameterManager> param_manager_;
    std::unique_ptr<mako::materials::FilamentDatabase> material_db_;
    
    // === MAIN UI COMPONENTS ===
    
    // Central widget and splitters
    QSplitter* main_splitter_;
    QSplitter* left_splitter_;
    QSplitter* right_splitter_;
    
    // Left panel - Project and model management
    QWidget* left_panel_;
    QVBoxLayout* left_panel_layout_;
    QTabWidget* left_tabs_;
    
    // Project tab
    QWidget* project_tab_;
    QVBoxLayout* project_layout_;
    
    // Model browser
    QGroupBox* model_browser_group_;
    QVBoxLayout* model_browser_layout_;
    QPushButton* load_model_button_;
    QPushButton* add_model_button_;
    QListWidget* model_list_;
    
    // Quick presets
    QGroupBox* presets_group_;
    std::unique_ptr<QuickPresetsPanel> presets_panel_;
    
    // Material selection
    QGroupBox* material_group_;
    std::unique_ptr<MaterialParameterPanel> material_panel_;
    
    // Center panel - 3D viewport and layer preview
    QWidget* center_panel_;
    QVBoxLayout* center_layout_;
    
    // Viewport toolbar
    QWidget* viewport_toolbar_;
    QHBoxLayout* viewport_toolbar_layout_;
    QPushButton* view_home_button_;
    QPushButton* view_top_button_;
    QPushButton* view_front_button_;
    QPushButton* view_iso_button_;
    QComboBox* render_mode_combo_;
    QPushButton* frame_all_button_;
    QPushButton* support_paint_button_;
    
    // 3D viewport
    std::unique_ptr<Advanced3DViewport> viewport_3d_;
    
    // Layer preview controls
    QWidget* layer_controls_;
    QHBoxLayout* layer_controls_layout_;
    std::unique_ptr<LayerPreviewWidget> layer_preview_;
    
    // Right panel - Parameters and controls
    QWidget* right_panel_;
    QVBoxLayout* right_panel_layout_;
    QTabWidget* right_tabs_;
    
    // Print settings tab
    QScrollArea* print_settings_scroll_;
    std::unique_ptr<ParameterPanelSystem> parameter_panel_;
    
    // Printer management tab
    std::unique_ptr<PrinterConnectionPanel> printer_panel_;
    
    // Calibration tab
    std::unique_ptr<CalibrationInterface> calibration_interface_;
    
    // Camera monitoring tab
    std::unique_ptr<CameraFeedWidget> camera_widget_;
    
    // === BOTTOM PANEL - SLICE AND PRINT ===
    
    QWidget* bottom_panel_;
    QHBoxLayout* bottom_layout_;
    
    // Print statistics
    QGroupBox* stats_group_;
    QGridLayout* stats_layout_;
    QLabel* print_time_label_;
    QLabel* material_usage_label_;
    QLabel* print_cost_label_;
    QLabel* layer_count_label_;
    
    // Progress section
    QWidget* progress_section_;
    QVBoxLayout* progress_layout_;
    QProgressBar* slice_progress_;
    QLabel* slice_status_;
    
    // Action buttons
    QWidget* action_buttons_;
    QHBoxLayout* action_buttons_layout_;
    QPushButton* slice_button_;
    QPushButton* preview_button_;
    QPushButton* save_gcode_button_;
    QPushButton* send_to_printer_button_;
    QPushButton* start_print_button_;
    
    // === DOCK WIDGETS FOR ADVANCED FEATURES ===
    
    QDockWidget* support_painter_dock_;
    std::unique_ptr<SupportPainter> support_painter_;
    
    QDockWidget* printer_config_dock_;
    std::unique_ptr<PrinterConfigWidget> printer_config_;
    
    // === MENU AND TOOLBAR SYSTEM ===
    
    // File menu
    QMenu* file_menu_;
    QAction* new_project_action_;
    QAction* open_project_action_;
    QAction* save_project_action_;
    QAction* import_model_action_;
    QAction* export_gcode_action_;
    QAction* recent_files_action_;
    QAction* exit_action_;
    
    // Edit menu
    QMenu* edit_menu_;
    QAction* undo_action_;
    QAction* redo_action_;
    QAction* copy_action_;
    QAction* paste_action_;
    QAction* select_all_action_;
    QAction* delete_action_;
    
    // View menu
    QMenu* view_menu_;
    QAction* show_bed_action_;
    QAction* show_supports_action_;
    QAction* wireframe_action_;
    QAction* xray_action_;
    QAction* layer_view_action_;
    QAction* fullscreen_action_;
    
    // Tools menu
    QMenu* tools_menu_;
    QAction* repair_mesh_action_;
    QAction* auto_arrange_action_;
    QAction* center_on_bed_action_;
    QAction* support_generator_action_;
    QAction* calibration_action_;
    
    // Settings menu
    QMenu* settings_menu_;
    QAction* preferences_action_;
    QAction* printer_settings_action_;
    QAction* material_settings_action_;
    QAction* theme_action_;
    
    // Help menu
    QMenu* help_menu_;
    QAction* user_manual_action_;
    QAction* shortcuts_action_;
    QAction* about_action_;
    QAction* check_updates_action_;
    
    // Main toolbar
    QToolBar* main_toolbar_;
    
    // === STATUS BAR COMPONENTS ===
    
    QLabel* printer_status_label_;
    QLabel* connection_status_label_;
    QProgressBar* background_progress_;
    QLabel* coordinates_label_;
    
    // === TIMERS AND AUTOMATION ===
    
    QTimer* ui_update_timer_;
    QTimer* auto_save_timer_;
    QTimer* printer_status_timer_;
    
    // === APPLICATION STATE ===
    
    QString current_project_file_;
    QString current_gcode_file_;
    bool project_modified_ = false;
    bool is_slicing_ = false;
    bool auto_slice_enabled_ = false;

public:
    explicit IntegratedMainWindow(QWidget* parent = nullptr);
    ~IntegratedMainWindow();
    
    /**
     * @brief Initialize all systems and UI
     */
    void initialize();
    
    /**
     * @brief Load a 3D model file
     */
    void loadModel(const QString& filename);
    
    /**
     * @brief Save current project
     */
    bool saveProject(const QString& filename = QString());
    
    /**
     * @brief Load existing project
     */
    bool loadProject(const QString& filename);
    
    /**
     * @brief Start slicing process
     */
    void startSlicing();
    
    /**
     * @brief Get current parameter manager
     */
    mako::parameters::PrintParameterManager* getParameterManager() { return param_manager_.get(); }
    
    /**
     * @brief Get material database
     */
    mako::materials::FilamentDatabase* getMaterialDatabase() { return material_db_.get(); }

signals:
    void projectLoaded(const QString& filename);
    void projectSaved(const QString& filename);
    void modelLoaded(const QString& filename);
    void slicingStarted();
    void slicingCompleted(const QString& gcode_file);
    void slicingFailed(const QString& error_message);

protected:
    void closeEvent(QCloseEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private slots:
    // File menu actions
    void onNewProject();
    void onOpenProject();
    void onSaveProject();
    void onSaveProjectAs();
    void onImportModel();
    void onExportGcode();
    void onExit();
    
    // Edit menu actions
    void onUndo();
    void onRedo();
    void onCopy();
    void onPaste();
    void onSelectAll();
    void onDelete();
    
    // View menu actions
    void onShowBed(bool show);
    void onShowSupports(bool show);
    void onWireframeMode(bool enabled);
    void onXRayMode(bool enabled);
    void onLayerView(bool enabled);
    void onFullscreen(bool enabled);
    
    // Tools menu actions
    void onRepairMesh();
    void onAutoArrange();
    void onCenterOnBed();
    void onGenerateSupports();
    void onOpenCalibration();
    
    // Settings menu actions
    void onPreferences();
    void onPrinterSettings();
    void onMaterialSettings();
    void onThemeSettings();
    
    // Help menu actions
    void onUserManual();
    void onShortcuts();
    void onAbout();
    void onCheckUpdates();
    
    // Main UI interactions
    void onLoadModelClicked();
    void onAddModelClicked();
    void onModelSelectionChanged();
    void onPresetChanged(const QString& preset_name);
    void onMaterialChanged(const QString& material_id);
    void onParameterChanged(const QString& parameter_key, const mako::parameters::ParameterValue& value);
    
    // Viewport interactions
    void onViewportModelSelected(int model_index);
    void onViewportSceneChanged();
    void onRenderModeChanged(const QString& mode);
    void onSupportPaintClicked();
    
    // Bottom panel actions
    void onSliceClicked();
    void onPreviewClicked();
    void onSaveGcodeClicked();
    void onSendToPrinterClicked();
    void onStartPrintClicked();
    
    // Background processes
    void onSlicingProgress(int percentage, const QString& status);
    void onSlicingCompleted();
    void onSlicingFailed(const QString& error);
    
    // Printer management
    void onPrinterStatusChanged(const QString& printer_id, bool connected);
    void onPrintJobStatusChanged(const QString& printer_id, double progress, const QString& filename);
    
    // Calibration
    void onCalibrationCompleted(const QString& printer_profile, const QString& material_type,
                               const mako::post_processing::CalibrationReport& report);
    
    // Timers
    void onUpdateUI();
    void onAutoSave();
    void onUpdatePrinterStatus();

private:
    /**
     * @brief UI setup methods
     */
    void setupUI();
    void setupMenuBar();
    void setupToolBar();
    void setupStatusBar();
    void setupLeftPanel();
    void setupCenterPanel();
    void setupRightPanel();
    void setupBottomPanel();
    void setupDockWidgets();
    
    /**
     * @brief Initialize core systems
     */
    void initializeParameterManager();
    void initializeMaterialDatabase();
    void initializeConnections();
    
    /**
     * @brief Project management
     */
    bool confirmSaveChanges();
    void updateWindowTitle();
    void updateRecentFiles();
    void setProjectModified(bool modified);
    
    /**
     * @brief UI updates
     */
    void updatePrintStatistics();
    void updateActionStates();
    void updatePrinterStatus();
    void updateSlicingUI(bool is_slicing);
    
    /**
     * @brief Settings management
     */
    void loadApplicationSettings();
    void saveApplicationSettings();
    void applyTheme(const QString& theme_name);
    
    /**
     * @brief Model management
     */
    void updateModelList();
    void removeSelectedModel();
    void duplicateSelectedModel();
    
    /**
     * @brief Slicing integration
     */
    void prepareSlicing();
    void processSlicingResults();
    void showSlicingReport();
    
    /**
     * @brief Error handling and user feedback
     */
    void showError(const QString& title, const QString& message);
    void showWarning(const QString& title, const QString& message);
    void showInfo(const QString& title, const QString& message);
    bool askQuestion(const QString& title, const QString& question);
    
    /**
     * @brief Advanced features integration
     */
    void showSupportPainter();
    void showPrinterConfiguration();
    void showAdvancedCalibration();
    
    /**
     * @brief Keyboard shortcuts
     */
    void setupKeyboardShortcuts();
    
    /**
     * @brief Application styling
     */
    void applyIntegratedWindowStyling();
    void setupAnimations();
    
    /**
     * @brief Performance optimization
     */
    void optimizeUI();
    void preloadResources();
};

} // namespace gui
} // namespace mako