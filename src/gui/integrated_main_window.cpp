#include "integrated_main_window.hpp"
#include <QtWidgets/QApplication>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QToolBar>
#include <QtWidgets/QStatusBar>
#include <QtCore/QStandardPaths>
#include <QtCore/QTimer>

namespace mako {
namespace gui {

IntegratedMainWindow::IntegratedMainWindow(QWidget* parent)
    : QMainWindow(parent) {
    
    setWindowTitle("MakoSlicer Professional v2.0");
    setMinimumSize(1200, 800);
    resize(1600, 1000);
    
    // Initialize core systems
    param_manager_ = std::make_unique<mako::parameters::PrintParameterManager>();
    material_db_ = std::make_unique<mako::materials::FilamentDatabase>();
}

IntegratedMainWindow::~IntegratedMainWindow() = default;

void IntegratedMainWindow::initialize() {
    setupUI();
    initializeParameterManager();
    initializeMaterialDatabase();
    initializeConnections();
    
    loadApplicationSettings();
    applyIntegratedWindowStyling();
    
    // Start timers
    ui_update_timer_ = new QTimer(this);
    connect(ui_update_timer_, &QTimer::timeout, this, &IntegratedMainWindow::onUpdateUI);
    ui_update_timer_->start(100); // 10 FPS UI updates
    
    auto_save_timer_ = new QTimer(this);
    connect(auto_save_timer_, &QTimer::timeout, this, &IntegratedMainWindow::onAutoSave);
    auto_save_timer_->start(300000); // Auto-save every 5 minutes
    
    printer_status_timer_ = new QTimer(this);
    connect(printer_status_timer_, &QTimer::timeout, this, &IntegratedMainWindow::onUpdatePrinterStatus);
    printer_status_timer_->start(5000); // Check printer status every 5 seconds
    
    updateActionStates();
    
    statusBar()->showMessage("MakoSlicer Professional initialized successfully", 3000);
}

void IntegratedMainWindow::setupUI() {
    setupMenuBar();
    setupToolBar();
    setupStatusBar();
    
    // Create main splitter layout
    main_splitter_ = new QSplitter(Qt::Horizontal, this);
    setCentralWidget(main_splitter_);
    
    setupLeftPanel();
    setupCenterPanel();
    setupRightPanel();
    setupBottomPanel();
    setupDockWidgets();
    
    // Set splitter proportions (20% - 50% - 30%)
    main_splitter_->setSizes({320, 800, 480});
    main_splitter_->setCollapsible(0, false);
    main_splitter_->setCollapsible(1, false);
    main_splitter_->setCollapsible(2, false);
}

void IntegratedMainWindow::setupMenuBar() {
    // File menu
    file_menu_ = menuBar()->addMenu("&File");
    
    new_project_action_ = file_menu_->addAction("&New Project", this, &IntegratedMainWindow::onNewProject, QKeySequence::New);
    open_project_action_ = file_menu_->addAction("&Open Project...", this, &IntegratedMainWindow::onOpenProject, QKeySequence::Open);
    save_project_action_ = file_menu_->addAction("&Save Project", this, &IntegratedMainWindow::onSaveProject, QKeySequence::Save);
    file_menu_->addAction("Save Project &As...", this, &IntegratedMainWindow::onSaveProjectAs, QKeySequence::SaveAs);
    
    file_menu_->addSeparator();
    import_model_action_ = file_menu_->addAction("&Import Model...", this, &IntegratedMainWindow::onImportModel, QKeySequence("Ctrl+I"));
    export_gcode_action_ = file_menu_->addAction("&Export G-code...", this, &IntegratedMainWindow::onExportGcode, QKeySequence("Ctrl+E"));
    
    file_menu_->addSeparator();
    exit_action_ = file_menu_->addAction("E&xit", this, &IntegratedMainWindow::onExit, QKeySequence::Quit);
    
    // Edit menu
    edit_menu_ = menuBar()->addMenu("&Edit");
    undo_action_ = edit_menu_->addAction("&Undo", this, &IntegratedMainWindow::onUndo, QKeySequence::Undo);
    redo_action_ = edit_menu_->addAction("&Redo", this, &IntegratedMainWindow::onRedo, QKeySequence::Redo);
    edit_menu_->addSeparator();
    copy_action_ = edit_menu_->addAction("&Copy", this, &IntegratedMainWindow::onCopy, QKeySequence::Copy);
    paste_action_ = edit_menu_->addAction("&Paste", this, &IntegratedMainWindow::onPaste, QKeySequence::Paste);
    select_all_action_ = edit_menu_->addAction("Select &All", this, &IntegratedMainWindow::onSelectAll, QKeySequence::SelectAll);
    delete_action_ = edit_menu_->addAction("&Delete", this, &IntegratedMainWindow::onDelete, QKeySequence::Delete);
    
    // View menu
    view_menu_ = menuBar()->addMenu("&View");
    show_bed_action_ = view_menu_->addAction("Show Print &Bed", this, [this](bool show) { onShowBed(show); });
    show_bed_action_->setCheckable(true);
    show_bed_action_->setChecked(true);
    
    show_supports_action_ = view_menu_->addAction("Show &Supports", this, [this](bool show) { onShowSupports(show); });
    show_supports_action_->setCheckable(true);
    
    view_menu_->addSeparator();
    wireframe_action_ = view_menu_->addAction("&Wireframe Mode", this, [this](bool enabled) { onWireframeMode(enabled); });
    wireframe_action_->setCheckable(true);
    
    xray_action_ = view_menu_->addAction("&X-Ray Mode", this, [this](bool enabled) { onXRayMode(enabled); });
    xray_action_->setCheckable(true);
    
    layer_view_action_ = view_menu_->addAction("&Layer Preview", this, [this](bool enabled) { onLayerView(enabled); });
    layer_view_action_->setCheckable(true);
    
    view_menu_->addSeparator();
    fullscreen_action_ = view_menu_->addAction("&Fullscreen", this, [this](bool enabled) { onFullscreen(enabled); });
    fullscreen_action_->setCheckable(true);
    fullscreen_action_->setShortcut(QKeySequence("F11"));
    
    // Tools menu
    tools_menu_ = menuBar()->addMenu("&Tools");
    repair_mesh_action_ = tools_menu_->addAction("&Repair Mesh", this, &IntegratedMainWindow::onRepairMesh);
    auto_arrange_action_ = tools_menu_->addAction("&Auto Arrange", this, &IntegratedMainWindow::onAutoArrange);
    center_on_bed_action_ = tools_menu_->addAction("&Center on Bed", this, &IntegratedMainWindow::onCenterOnBed);
    tools_menu_->addSeparator();
    support_generator_action_ = tools_menu_->addAction("&Generate Supports", this, &IntegratedMainWindow::onGenerateSupports);
    calibration_action_ = tools_menu_->addAction("&Calibration Wizard", this, &IntegratedMainWindow::onOpenCalibration);
    
    // Settings menu
    settings_menu_ = menuBar()->addMenu("&Settings");
    preferences_action_ = settings_menu_->addAction("&Preferences...", this, &IntegratedMainWindow::onPreferences);
    printer_settings_action_ = settings_menu_->addAction("&Printer Settings...", this, &IntegratedMainWindow::onPrinterSettings);
    material_settings_action_ = settings_menu_->addAction("&Material Settings...", this, &IntegratedMainWindow::onMaterialSettings);
    theme_action_ = settings_menu_->addAction("&Theme Settings...", this, &IntegratedMainWindow::onThemeSettings);
    
    // Help menu
    help_menu_ = menuBar()->addMenu("&Help");
    user_manual_action_ = help_menu_->addAction("&User Manual", this, &IntegratedMainWindow::onUserManual);
    shortcuts_action_ = help_menu_->addAction("&Keyboard Shortcuts", this, &IntegratedMainWindow::onShortcuts);
    help_menu_->addSeparator();
    check_updates_action_ = help_menu_->addAction("Check for &Updates", this, &IntegratedMainWindow::onCheckUpdates);
    about_action_ = help_menu_->addAction("&About MakoSlicer", this, &IntegratedMainWindow::onAbout);
}

void IntegratedMainWindow::setupToolBar() {
    main_toolbar_ = addToolBar("Main");
    main_toolbar_->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    
    main_toolbar_->addAction(QIcon(":/icons/new.png"), "New", this, &IntegratedMainWindow::onNewProject);
    main_toolbar_->addAction(QIcon(":/icons/open.png"), "Open", this, &IntegratedMainWindow::onOpenProject);
    main_toolbar_->addAction(QIcon(":/icons/save.png"), "Save", this, &IntegratedMainWindow::onSaveProject);
    main_toolbar_->addSeparator();
    
    main_toolbar_->addAction(QIcon(":/icons/import.png"), "Import Model", this, &IntegratedMainWindow::onImportModel);
    main_toolbar_->addSeparator();
    
    main_toolbar_->addAction(QIcon(":/icons/slice.png"), "Slice", this, &IntegratedMainWindow::onSliceClicked);
    main_toolbar_->addAction(QIcon(":/icons/preview.png"), "Preview", this, &IntegratedMainWindow::onPreviewClicked);
    main_toolbar_->addSeparator();
    
    main_toolbar_->addAction(QIcon(":/icons/printer.png"), "Send to Printer", this, &IntegratedMainWindow::onSendToPrinterClicked);
    main_toolbar_->addAction(QIcon(":/icons/print.png"), "Start Print", this, &IntegratedMainWindow::onStartPrintClicked);
}

void IntegratedMainWindow::setupStatusBar() {
    printer_status_label_ = new QLabel("No printer connected");
    statusBar()->addWidget(printer_status_label_);
    
    connection_status_label_ = new QLabel("Offline");
    statusBar()->addWidget(connection_status_label_);
    
    background_progress_ = new QProgressBar();
    background_progress_->setVisible(false);
    background_progress_->setMaximumWidth(200);
    statusBar()->addPermanentWidget(background_progress_);
    
    coordinates_label_ = new QLabel("X: 0.0 Y: 0.0 Z: 0.0");
    statusBar()->addPermanentWidget(coordinates_label_);
}

void IntegratedMainWindow::setupLeftPanel() {
    left_panel_ = new QWidget();
    left_panel_layout_ = new QVBoxLayout(left_panel_);
    left_tabs_ = new QTabWidget();
    
    // Project tab
    project_tab_ = new QWidget();
    project_layout_ = new QVBoxLayout(project_tab_);
    
    // Model browser
    model_browser_group_ = new QGroupBox("Models");
    model_browser_layout_ = new QVBoxLayout(model_browser_group_);
    
    load_model_button_ = new QPushButton("Load Model");
    connect(load_model_button_, &QPushButton::clicked, this, &IntegratedMainWindow::onLoadModelClicked);
    model_browser_layout_->addWidget(load_model_button_);
    
    add_model_button_ = new QPushButton("Add Model");
    connect(add_model_button_, &QPushButton::clicked, this, &IntegratedMainWindow::onAddModelClicked);
    model_browser_layout_->addWidget(add_model_button_);
    
    model_list_ = new QListWidget();
    connect(model_list_, &QListWidget::itemSelectionChanged, this, &IntegratedMainWindow::onModelSelectionChanged);
    model_browser_layout_->addWidget(model_list_);
    
    project_layout_->addWidget(model_browser_group_);
    
    // Quick presets
    presets_group_ = new QGroupBox("Quick Presets");
    // presets_panel_ would be created here with proper initialization
    project_layout_->addWidget(presets_group_);
    
    // Material selection
    material_group_ = new QGroupBox("Material");
    // material_panel_ would be created here with proper initialization
    project_layout_->addWidget(material_group_);
    
    left_tabs_->addTab(project_tab_, "Project");
    left_panel_layout_->addWidget(left_tabs_);
    
    main_splitter_->addWidget(left_panel_);
}

void IntegratedMainWindow::setupCenterPanel() {
    center_panel_ = new QWidget();
    center_layout_ = new QVBoxLayout(center_panel_);
    
    // Viewport toolbar
    viewport_toolbar_ = new QWidget();
    viewport_toolbar_layout_ = new QHBoxLayout(viewport_toolbar_);
    
    view_home_button_ = new QPushButton("Home");
    view_top_button_ = new QPushButton("Top");
    view_front_button_ = new QPushButton("Front");
    view_iso_button_ = new QPushButton("Iso");
    
    viewport_toolbar_layout_->addWidget(view_home_button_);
    viewport_toolbar_layout_->addWidget(view_top_button_);
    viewport_toolbar_layout_->addWidget(view_front_button_);
    viewport_toolbar_layout_->addWidget(view_iso_button_);
    
    render_mode_combo_ = new QComboBox();
    render_mode_combo_->addItems({"Solid", "Wireframe", "X-Ray", "Layer Preview"});
    connect(render_mode_combo_, &QComboBox::currentTextChanged, this, &IntegratedMainWindow::onRenderModeChanged);
    viewport_toolbar_layout_->addWidget(render_mode_combo_);
    
    frame_all_button_ = new QPushButton("Frame All");
    support_paint_button_ = new QPushButton("Paint Supports");
    connect(support_paint_button_, &QPushButton::clicked, this, &IntegratedMainWindow::onSupportPaintClicked);
    
    viewport_toolbar_layout_->addWidget(frame_all_button_);
    viewport_toolbar_layout_->addWidget(support_paint_button_);
    viewport_toolbar_layout_->addStretch();
    
    center_layout_->addWidget(viewport_toolbar_);
    
    // 3D viewport - create a placeholder for now
    QLabel* viewport_placeholder = new QLabel("3D Viewport\n\n[Advanced OpenGL 3D View]\n\nDrag and drop STL files here");
    viewport_placeholder->setAlignment(Qt::AlignCenter);
    viewport_placeholder->setMinimumHeight(400);
    viewport_placeholder->setStyleSheet("border: 2px dashed #74b9ff; background: rgba(116, 185, 255, 0.1);");
    center_layout_->addWidget(viewport_placeholder);
    
    // Layer controls
    layer_controls_ = new QWidget();
    layer_controls_layout_ = new QHBoxLayout(layer_controls_);
    
    QPushButton* first_layer_btn = new QPushButton("First");
    QPushButton* prev_layer_btn = new QPushButton("Prev");
    QPushButton* play_btn = new QPushButton("Play");
    QPushButton* next_layer_btn = new QPushButton("Next");
    QPushButton* last_layer_btn = new QPushButton("Last");
    
    layer_controls_layout_->addWidget(first_layer_btn);
    layer_controls_layout_->addWidget(prev_layer_btn);
    layer_controls_layout_->addWidget(play_btn);
    layer_controls_layout_->addWidget(next_layer_btn);
    layer_controls_layout_->addWidget(last_layer_btn);
    layer_controls_layout_->addStretch();
    
    center_layout_->addWidget(layer_controls_);
    
    main_splitter_->addWidget(center_panel_);
}

void IntegratedMainWindow::setupRightPanel() {
    right_panel_ = new QWidget();
    right_panel_layout_ = new QVBoxLayout(right_panel_);
    right_tabs_ = new QTabWidget();
    
    // Print settings tab with parameter panel placeholder
    print_settings_scroll_ = new QScrollArea();
    QLabel* params_placeholder = new QLabel("Print Parameters\n\n[250+ Professional Parameters]\n\nOrganized in logical sections:\n• Layers & Quality\n• Infill & Structure\n• Supports & Adhesion\n• Speeds & Cooling\n• Advanced Features");
    params_placeholder->setAlignment(Qt::AlignCenter);
    params_placeholder->setWordWrap(true);
    print_settings_scroll_->setWidget(params_placeholder);
    print_settings_scroll_->setWidgetResizable(true);
    right_tabs_->addTab(print_settings_scroll_, "Print Settings");
    
    // Printer management tab placeholder
    QLabel* printer_placeholder = new QLabel("Printer Management\n\n[Multi-Printer Support]\n\n• Live status monitoring\n• Temperature control\n• Print job management\n• Camera feeds\n• Network discovery");
    printer_placeholder->setAlignment(Qt::AlignCenter);
    printer_placeholder->setWordWrap(true);
    right_tabs_->addTab(printer_placeholder, "Printers");
    
    // Calibration tab placeholder
    QLabel* calibration_placeholder = new QLabel("Calibration Suite\n\n[Professional Calibration]\n\n• Automated workflows\n• 15+ calibration tests\n• Parameter optimization\n• Quality analysis\n• Comparison tools");
    calibration_placeholder->setAlignment(Qt::AlignCenter);
    calibration_placeholder->setWordWrap(true);
    right_tabs_->addTab(calibration_placeholder, "Calibration");
    
    // Camera monitoring tab placeholder
    QLabel* camera_placeholder = new QLabel("Camera Monitoring\n\n[Live Camera Feeds]\n\n• Multiple printer cameras\n• MJPEG streaming\n• Auto-reconnection\n• Recording capabilities\n• Time-lapse creation");
    camera_placeholder->setAlignment(Qt::AlignCenter);
    camera_placeholder->setWordWrap(true);
    right_tabs_->addTab(camera_placeholder, "Cameras");
    
    right_panel_layout_->addWidget(right_tabs_);
    main_splitter_->addWidget(right_panel_);
}

void IntegratedMainWindow::setupBottomPanel() {
    bottom_panel_ = new QWidget();
    bottom_layout_ = new QHBoxLayout(bottom_panel_);
    
    // Print statistics
    stats_group_ = new QGroupBox("Print Statistics");
    stats_layout_ = new QGridLayout(stats_group_);
    
    print_time_label_ = new QLabel("Print Time: --");
    material_usage_label_ = new QLabel("Material: -- g");
    print_cost_label_ = new QLabel("Cost: $--");
    layer_count_label_ = new QLabel("Layers: --");
    
    stats_layout_->addWidget(print_time_label_, 0, 0);
    stats_layout_->addWidget(material_usage_label_, 0, 1);
    stats_layout_->addWidget(print_cost_label_, 1, 0);
    stats_layout_->addWidget(layer_count_label_, 1, 1);
    
    bottom_layout_->addWidget(stats_group_);
    
    // Progress section
    progress_section_ = new QWidget();
    progress_layout_ = new QVBoxLayout(progress_section_);
    
    slice_progress_ = new QProgressBar();
    slice_progress_->setVisible(false);
    slice_status_ = new QLabel("Ready to slice");
    
    progress_layout_->addWidget(slice_progress_);
    progress_layout_->addWidget(slice_status_);
    
    bottom_layout_->addWidget(progress_section_);
    
    // Action buttons
    action_buttons_ = new QWidget();
    action_buttons_layout_ = new QHBoxLayout(action_buttons_);
    
    slice_button_ = new QPushButton("Slice");
    slice_button_->setMinimumHeight(40);
    connect(slice_button_, &QPushButton::clicked, this, &IntegratedMainWindow::onSliceClicked);
    
    preview_button_ = new QPushButton("Preview");
    preview_button_->setMinimumHeight(40);
    connect(preview_button_, &QPushButton::clicked, this, &IntegratedMainWindow::onPreviewClicked);
    
    save_gcode_button_ = new QPushButton("Save G-code");
    save_gcode_button_->setMinimumHeight(40);
    connect(save_gcode_button_, &QPushButton::clicked, this, &IntegratedMainWindow::onSaveGcodeClicked);
    
    send_to_printer_button_ = new QPushButton("Send to Printer");
    send_to_printer_button_->setMinimumHeight(40);
    connect(send_to_printer_button_, &QPushButton::clicked, this, &IntegratedMainWindow::onSendToPrinterClicked);
    
    start_print_button_ = new QPushButton("Start Print");
    start_print_button_->setMinimumHeight(40);
    start_print_button_->setStyleSheet("QPushButton { background: #00b894; } QPushButton:hover { background: #00a085; }");
    connect(start_print_button_, &QPushButton::clicked, this, &IntegratedMainWindow::onStartPrintClicked);
    
    action_buttons_layout_->addWidget(slice_button_);
    action_buttons_layout_->addWidget(preview_button_);
    action_buttons_layout_->addWidget(save_gcode_button_);
    action_buttons_layout_->addWidget(send_to_printer_button_);
    action_buttons_layout_->addWidget(start_print_button_);
    
    bottom_layout_->addWidget(action_buttons_);
    
    // Add bottom panel to main window
    QWidget* main_widget = new QWidget();
    QVBoxLayout* main_layout = new QVBoxLayout(main_widget);
    main_layout->addWidget(main_splitter_);
    main_layout->addWidget(bottom_panel_);
    main_layout->setContentsMargins(0, 0, 0, 0);
    setCentralWidget(main_widget);
}

void IntegratedMainWindow::setupDockWidgets() {
    // Support painter dock
    support_painter_dock_ = new QDockWidget("Support Painter", this);
    QLabel* support_painter_placeholder = new QLabel("Support Painter\n\n[Intelligent Support Painting]\n\n• Click and drag to paint supports\n• Automatic support detection\n• Tree support generation\n• Support removal optimization");
    support_painter_placeholder->setAlignment(Qt::AlignCenter);
    support_painter_placeholder->setWordWrap(true);
    support_painter_dock_->setWidget(support_painter_placeholder);
    support_painter_dock_->setFloating(true);
    support_painter_dock_->hide();
    addDockWidget(Qt::LeftDockWidgetArea, support_painter_dock_);
    
    // Printer config dock
    printer_config_dock_ = new QDockWidget("Printer Configuration", this);
    QLabel* printer_config_placeholder = new QLabel("Printer Configuration\n\n[Advanced Printer Setup]\n\n• Kinematic configuration\n• Firmware settings\n• Calibration parameters\n• Custom G-code macros");
    printer_config_placeholder->setAlignment(Qt::AlignCenter);
    printer_config_placeholder->setWordWrap(true);
    printer_config_dock_->setWidget(printer_config_placeholder);
    printer_config_dock_->setFloating(true);
    printer_config_dock_->hide();
    addDockWidget(Qt::RightDockWidgetArea, printer_config_dock_);
}

void IntegratedMainWindow::initializeParameterManager() {
    param_manager_->initializeParameters();
}

void IntegratedMainWindow::initializeMaterialDatabase() {
    material_db_->initialize();
}

void IntegratedMainWindow::initializeConnections() {
    // This would set up signal-slot connections between components
}

void IntegratedMainWindow::applyIntegratedWindowStyling() {
    // Additional custom styling beyond what's applied in main()
    setStyleSheet(styleSheet() + R"(
        QMainWindow::separator {
            background: #74b9ff;
            width: 2px;
            height: 2px;
            border-radius: 1px;
        }
        
        QSplitter::handle {
            background: #74b9ff;
        }
        
        QSplitter::handle:pressed {
            background: #81ecec;
        }
    )");
}

void IntegratedMainWindow::loadApplicationSettings() {
    // Load user preferences
}

void IntegratedMainWindow::saveApplicationSettings() {
    // Save user preferences
}

// Slot implementations (simplified for demo)
void IntegratedMainWindow::onNewProject() {
    if (!confirmSaveChanges()) return;
    
    current_project_file_.clear();
    setProjectModified(false);
    updateWindowTitle();
    statusBar()->showMessage("New project created", 2000);
}

void IntegratedMainWindow::onOpenProject() {
    if (!confirmSaveChanges()) return;
    
    QString fileName = QFileDialog::getOpenFileName(this,
        "Open Project", QString(), "MakoSlicer Projects (*.mkproj)");
    
    if (!fileName.isEmpty()) {
        if (loadProject(fileName)) {
            statusBar()->showMessage("Project loaded successfully", 2000);
        }
    }
}

void IntegratedMainWindow::onSaveProject() {
    if (current_project_file_.isEmpty()) {
        onSaveProjectAs();
    } else {
        saveProject(current_project_file_);
    }
}

void IntegratedMainWindow::onSaveProjectAs() {
    QString fileName = QFileDialog::getSaveFileName(this,
        "Save Project", QString(), "MakoSlicer Projects (*.mkproj)");
    
    if (!fileName.isEmpty()) {
        if (saveProject(fileName)) {
            statusBar()->showMessage("Project saved successfully", 2000);
        }
    }
}

void IntegratedMainWindow::onImportModel() {
    QString fileName = QFileDialog::getOpenFileName(this,
        "Import 3D Model", QString(), 
        "3D Models (*.stl *.obj *.3mf *.ply);;STL Files (*.stl);;OBJ Files (*.obj);;3MF Files (*.3mf);;All Files (*)");
    
    if (!fileName.isEmpty()) {
        loadModel(fileName);
    }
}

void IntegratedMainWindow::onSliceClicked() {
    if (model_list_->count() == 0) {
        QMessageBox::information(this, "No Models", "Please load a 3D model before slicing.");
        return;
    }
    
    startSlicing();
}

void IntegratedMainWindow::onPreviewClicked() {
    layer_view_action_->setChecked(true);
    onLayerView(true);
    right_tabs_->setCurrentIndex(0); // Switch to print settings to show layer preview
}

void IntegratedMainWindow::onSupportPaintClicked() {
    support_painter_dock_->show();
    support_painter_dock_->raise();
}

void IntegratedMainWindow::onLoadModelClicked() {
    onImportModel();
}

void IntegratedMainWindow::onAddModelClicked() {
    onImportModel();
}

void IntegratedMainWindow::loadModel(const QString& filename) {
    // Add model to list
    QFileInfo fileInfo(filename);
    model_list_->addItem(fileInfo.baseName());
    
    updatePrintStatistics();
    emit modelLoaded(filename);
    statusBar()->showMessage("Model loaded: " + fileInfo.baseName(), 2000);
}

void IntegratedMainWindow::startSlicing() {
    is_slicing_ = true;
    updateSlicingUI(true);
    
    slice_progress_->setVisible(true);
    slice_progress_->setValue(0);
    slice_status_->setText("Preparing to slice...");
    
    // Simulate slicing process
    QTimer* slice_timer = new QTimer(this);
    connect(slice_timer, &QTimer::timeout, [this, slice_timer]() {
        int value = slice_progress_->value() + 5;
        slice_progress_->setValue(value);
        
        if (value < 100) {
            slice_status_->setText(QString("Slicing... %1%").arg(value));
        } else {
            slice_timer->stop();
            slice_timer->deleteLater();
            onSlicingCompleted();
        }
    });
    
    slice_timer->start(100); // Update every 100ms
    
    emit slicingStarted();
}

void IntegratedMainWindow::onSlicingCompleted() {
    is_slicing_ = false;
    updateSlicingUI(false);
    
    slice_status_->setText("Slicing completed successfully");
    
    // Update print statistics
    print_time_label_->setText("Print Time: 2h 34m");
    material_usage_label_->setText("Material: 23.5 g");
    print_cost_label_->setText("Cost: $1.18");
    layer_count_label_->setText("Layers: 234");
    
    statusBar()->showMessage("Slicing completed - Ready to print!", 3000);
    emit slicingCompleted("output.gcode");
}

void IntegratedMainWindow::updateSlicingUI(bool is_slicing) {
    slice_button_->setEnabled(!is_slicing);
    slice_button_->setText(is_slicing ? "Slicing..." : "Slice");
    
    save_gcode_button_->setEnabled(!is_slicing);
    send_to_printer_button_->setEnabled(!is_slicing);
    start_print_button_->setEnabled(!is_slicing);
}

void IntegratedMainWindow::updatePrintStatistics() {
    // This would calculate actual statistics based on loaded models and parameters
}

void IntegratedMainWindow::updateActionStates() {
    bool has_models = model_list_->count() > 0;
    bool has_project = !current_project_file_.isEmpty();
    
    save_project_action_->setEnabled(project_modified_);
    slice_button_->setEnabled(has_models && !is_slicing_);
    preview_button_->setEnabled(has_models);
}

void IntegratedMainWindow::updateWindowTitle() {
    QString title = "MakoSlicer Professional v2.0";
    if (!current_project_file_.isEmpty()) {
        QFileInfo fileInfo(current_project_file_);
        title += " - " + fileInfo.baseName();
        if (project_modified_) {
            title += "*";
        }
    }
    setWindowTitle(title);
}

void IntegratedMainWindow::setProjectModified(bool modified) {
    if (project_modified_ != modified) {
        project_modified_ = modified;
        updateWindowTitle();
        updateActionStates();
    }
}

bool IntegratedMainWindow::confirmSaveChanges() {
    if (!project_modified_) return true;
    
    int ret = QMessageBox::question(this, "Save Changes",
        "The current project has unsaved changes. Do you want to save them?",
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    
    switch (ret) {
        case QMessageBox::Save:
            onSaveProject();
            return !project_modified_; // Return false if save failed
        case QMessageBox::Discard:
            return true;
        default:
            return false;
    }
}

bool IntegratedMainWindow::saveProject(const QString& filename) {
    // Implement project saving
    current_project_file_ = filename;
    setProjectModified(false);
    emit projectSaved(filename);
    return true;
}

bool IntegratedMainWindow::loadProject(const QString& filename) {
    // Implement project loading
    current_project_file_ = filename;
    setProjectModified(false);
    updateWindowTitle();
    emit projectLoaded(filename);
    return true;
}

// Timer slot implementations
void IntegratedMainWindow::onUpdateUI() {
    // Update UI elements that need regular refresh
    updateActionStates();
}

void IntegratedMainWindow::onAutoSave() {
    if (project_modified_ && !current_project_file_.isEmpty()) {
        // Auto-save project
    }
}

void IntegratedMainWindow::onUpdatePrinterStatus() {
    // Update printer status from connected printers
}

// Stub implementations for other menu actions
void IntegratedMainWindow::onExit() { close(); }
void IntegratedMainWindow::onUndo() {}
void IntegratedMainWindow::onRedo() {}
void IntegratedMainWindow::onCopy() {}
void IntegratedMainWindow::onPaste() {}
void IntegratedMainWindow::onSelectAll() {}
void IntegratedMainWindow::onDelete() {}
void IntegratedMainWindow::onShowBed(bool show) {}
void IntegratedMainWindow::onShowSupports(bool show) {}
void IntegratedMainWindow::onWireframeMode(bool enabled) {}
void IntegratedMainWindow::onXRayMode(bool enabled) {}
void IntegratedMainWindow::onLayerView(bool enabled) {}
void IntegratedMainWindow::onFullscreen(bool enabled) {}
void IntegratedMainWindow::onRepairMesh() {}
void IntegratedMainWindow::onAutoArrange() {}
void IntegratedMainWindow::onCenterOnBed() {}
void IntegratedMainWindow::onGenerateSupports() {}
void IntegratedMainWindow::onOpenCalibration() {}
void IntegratedMainWindow::onPreferences() {}
void IntegratedMainWindow::onPrinterSettings() {}
void IntegratedMainWindow::onMaterialSettings() {}
void IntegratedMainWindow::onThemeSettings() {}
void IntegratedMainWindow::onUserManual() {}
void IntegratedMainWindow::onShortcuts() {}
void IntegratedMainWindow::onAbout() {
    QMessageBox::about(this, "About MakoSlicer",
        "<h2>MakoSlicer Professional v2.0</h2>"
        "<p>Intelligent 3D printing slicer with AI optimization</p>"
        "<p>Built with Qt6 and modern C++</p>"
        "<p>&copy; 2024 Mako Development Team</p>");
}
void IntegratedMainWindow::onCheckUpdates() {}
void IntegratedMainWindow::onExportGcode() {}
void IntegratedMainWindow::onSaveGcodeClicked() {}
void IntegratedMainWindow::onSendToPrinterClicked() {}
void IntegratedMainWindow::onStartPrintClicked() {}
void IntegratedMainWindow::onModelSelectionChanged() {}
void IntegratedMainWindow::onRenderModeChanged(const QString& mode) {}

void IntegratedMainWindow::closeEvent(QCloseEvent* event) {
    if (confirmSaveChanges()) {
        saveApplicationSettings();
        event->accept();
    } else {
        event->ignore();
    }
}

void IntegratedMainWindow::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void IntegratedMainWindow::dropEvent(QDropEvent* event) {
    const QMimeData* mimeData = event->mimeData();
    if (mimeData->hasUrls()) {
        for (const QUrl& url : mimeData->urls()) {
            if (url.isLocalFile()) {
                QString filename = url.toLocalFile();
                QFileInfo fileInfo(filename);
                
                if (fileInfo.suffix().toLower() == "stl" || 
                    fileInfo.suffix().toLower() == "obj" ||
                    fileInfo.suffix().toLower() == "3mf") {
                    loadModel(filename);
                }
            }
        }
        event->acceptProposedAction();
    }
}

} // namespace gui
} // namespace mako

#include "integrated_main_window.moc"