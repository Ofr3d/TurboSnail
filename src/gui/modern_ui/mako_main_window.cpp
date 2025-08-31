#include "mako_main_window.hpp"
#include "../camera/camera_feed_widget.hpp"
#include <QtWidgets/QApplication>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QSplitter>
#include <QtWidgets/QFrame>
#include <QtWidgets/QSpacerItem>
#include <QtGui/QPainter>
#include <QtGui/QLinearGradient>
#include <QtGui/QPainterPath>
#include <QtCore/QPropertyAnimation>
#include <QtCore/QEasingCurve>

namespace mako {
namespace gui {

MakoMainWindow::MakoMainWindow(QWidget* parent)
    : QMainWindow(parent),
      main_splitter_(nullptr),
      slice_animation_(nullptr),
      ui_update_timer_(new QTimer(this)),
      camera_monitor_window_(nullptr),
      current_theme_(Theme::DARK) {
    
    setWindowTitle("MakoSlicer - AI-Native 3D Printing Revolution");
    setWindowIcon(QIcon(":/icons/mako_logo.svg"));
    setMinimumSize(1200, 800);
    resize(1600, 1000);
    
    setupUI();
    applyModernStyling();
    setupCameraMonitoring();
    
    // Start UI update timer for live updates
    connect(ui_update_timer_, &QTimer::timeout, this, &MakoMainWindow::updatePrintEstimates);
    ui_update_timer_->start(1000); // Update every second
}

MakoMainWindow::~MakoMainWindow() {
    // Cleanup handled by Qt parent-child system
}

void MakoMainWindow::setupUI() {
    // Create central widget and main splitter
    auto* central_widget = new QWidget(this);
    setCentralWidget(central_widget);
    
    auto* main_layout = new QVBoxLayout(central_widget);
    main_layout->setContentsMargins(0, 0, 0, 0);
    main_layout->setSpacing(0);
    
    // Create main splitter (3-panel layout)
    main_splitter_ = new QSplitter(Qt::Horizontal, this);
    main_layout->addWidget(main_splitter_);
    
    setupHeroSection();
    setup3DViewport();
    setupSmartSettings();
    setupActionPanel();
    
    // Set splitter proportions (25% - 50% - 25%)
    main_splitter_->setSizes({300, 800, 300});
    main_splitter_->setCollapsible(0, false);
    main_splitter_->setCollapsible(1, false);
    main_splitter_->setCollapsible(2, true); // Right panel can be collapsed
}

void MakoMainWindow::setupHeroSection() {
    // === LEFT PANEL ===
    left_panel_ = new QWidget();
    left_panel_->setObjectName("leftPanel");
    left_layout_ = new QVBoxLayout(left_panel_);
    left_layout_->setSpacing(20);
    left_layout_->setContentsMargins(20, 20, 20, 20);
    
    // Hero section with beautiful drag-drop area
    hero_section_ = new DragDropArea(left_panel_);
    hero_section_->setObjectName("heroSection");
    hero_section_->setMinimumHeight(200);
    
    hero_layout_ = new QVBoxLayout(hero_section_);
    hero_layout_->setAlignment(Qt::AlignCenter);
    hero_layout_->setSpacing(15);
    
    // Beautiful icon
    hero_icon_ = new QLabel();
    hero_icon_->setPixmap(QPixmap(":/icons/upload_model.svg").scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    hero_icon_->setAlignment(Qt::AlignCenter);
    hero_layout_->addWidget(hero_icon_);
    
    // Welcoming text
    hero_title_ = new QLabel("Ready to Create Something Amazing?");
    hero_title_->setObjectName("heroTitle");
    hero_title_->setAlignment(Qt::AlignCenter);
    hero_title_->setWordWrap(true);
    hero_layout_->addWidget(hero_title_);
    
    hero_subtitle_ = new QLabel("Drop your 3D model here or click to browse");
    hero_subtitle_->setObjectName("heroSubtitle"); 
    hero_subtitle_->setAlignment(Qt::AlignCenter);
    hero_subtitle_->setWordWrap(true);
    hero_layout_->addWidget(hero_subtitle_);
    
    // Load button
    load_model_btn_ = new GlowButton("Choose 3D Model");
    load_model_btn_->setObjectName("loadModelBtn");
    load_model_btn_->setGlowColor(QColor(0, 150, 255));
    hero_layout_->addWidget(load_model_btn_);
    
    // Supported formats hint
    drag_drop_hint_ = new QLabel("Supports STL, OBJ, 3MF, AMF files");
    drag_drop_hint_->setObjectName("dragDropHint");
    drag_drop_hint_->setAlignment(Qt::AlignCenter);
    hero_layout_->addWidget(drag_drop_hint_);
    
    left_layout_->addWidget(hero_section_);
    
    setupModelManagement();
    setupQuickPresets();
    
    main_splitter_->addWidget(left_panel_);
}

void MakoMainWindow::setupModelManagement() {
    // Recent projects
    recent_projects_group_ = new QGroupBox("Recent Projects");
    recent_projects_group_->setObjectName("recentProjectsGroup");
    
    auto* recent_layout = new QVBoxLayout(recent_projects_group_);
    recent_projects_list_ = new QListWidget();
    recent_projects_list_->setObjectName("recentProjectsList");
    recent_projects_list_->setMaximumHeight(120);
    
    // Add some example recent projects
    recent_projects_list_->addItem("🏆 Benchy_v2.stl - 15 min ago");
    recent_projects_list_->addItem("🔧 Phone_Stand.3mf - 1 hour ago");  
    recent_projects_list_->addItem("🎨 Vase_Spiral.obj - Yesterday");
    
    recent_layout->addWidget(recent_projects_list_);
    left_layout_->addWidget(recent_projects_group_);
    
    // Model info panel (hidden until model loaded)
    model_info_group_ = new QGroupBox("Model Information");
    model_info_group_->setObjectName("modelInfoGroup");
    model_info_group_->setVisible(false);
    
    model_info_layout_ = new QVBoxLayout(model_info_group_);
    model_name_label_ = new QLabel("Model: Not loaded");
    model_size_label_ = new QLabel("Size: -- × -- × -- mm");
    model_triangles_label_ = new QLabel("Triangles: --");
    model_volume_label_ = new QLabel("Volume: -- cm³");
    
    model_info_layout_->addWidget(model_name_label_);
    model_info_layout_->addWidget(model_size_label_);
    model_info_layout_->addWidget(model_triangles_label_);
    model_info_layout_->addWidget(model_volume_label_);
    
    left_layout_->addWidget(model_info_group_);
    
    // Spacer to push everything up
    left_layout_->addStretch();
}

void MakoMainWindow::setupQuickPresets() {
    quick_start_group_ = new QGroupBox("Quick Start Presets");
    quick_start_group_->setObjectName("quickStartGroup");
    
    quick_start_grid_ = new QGridLayout(quick_start_group_);
    quick_start_grid_->setSpacing(10);
    
    // Beautiful preset buttons with icons and descriptions
    quality_preset_btn_ = new GlowButton("🏆 Quality\nSlow & Beautiful");
    quality_preset_btn_->setGlowColor(QColor(255, 215, 0)); // Gold
    quality_preset_btn_->setToolTip("0.15mm layers, finest details, ~2x time");
    
    speed_preset_btn_ = new GlowButton("⚡ Speed\nFast & Good");
    speed_preset_btn_->setGlowColor(QColor(0, 255, 127)); // Green
    speed_preset_btn_->setToolTip("0.25mm layers, quick results, good quality");
    
    strength_preset_btn_ = new GlowButton("💪 Strength\nRobust & Durable"); 
    strength_preset_btn_->setGlowColor(QColor(255, 69, 0)); // Red-Orange
    strength_preset_btn_->setToolTip("Extra perimeters, dense infill, maximum strength");
    
    detailed_preset_btn_ = new GlowButton("🔬 Detailed\nIntricate Features");
    detailed_preset_btn_->setGlowColor(QColor(147, 0, 211)); // Purple
    detailed_preset_btn_->setToolTip("Ultra-fine layers, perfect for miniatures");
    
    quick_start_grid_->addWidget(quality_preset_btn_, 0, 0);
    quick_start_grid_->addWidget(speed_preset_btn_, 0, 1);
    quick_start_grid_->addWidget(strength_preset_btn_, 1, 0);
    quick_start_grid_->addWidget(detailed_preset_btn_, 1, 1);
    
    // Connect preset buttons
    connect(quality_preset_btn_, &QPushButton::clicked, this, &MakoMainWindow::onQualityPresetClicked);
    connect(speed_preset_btn_, &QPushButton::clicked, this, &MakoMainWindow::onSpeedPresetClicked);
    connect(strength_preset_btn_, &QPushButton::clicked, this, &MakoMainWindow::onStrengthPresetClicked);
    connect(detailed_preset_btn_, &QPushButton::clicked, this, &MakoMainWindow::onDetailedPresetClicked);
    
    left_layout_->addWidget(quick_start_group_);
}

void MakoMainWindow::setup3DViewport() {
    // === CENTER PANEL ===
    center_panel_ = new QWidget();
    center_panel_->setObjectName("centerPanel");
    center_layout_ = new QVBoxLayout(center_panel_);
    center_layout_->setContentsMargins(0, 0, 0, 0);
    center_layout_->setSpacing(0);
    
    // Viewport toolbar
    viewport_toolbar_ = new QWidget();
    viewport_toolbar_->setObjectName("viewportToolbar");
    viewport_toolbar_->setFixedHeight(50);
    
    viewport_toolbar_layout_ = new QHBoxLayout(viewport_toolbar_);
    viewport_toolbar_layout_->setContentsMargins(15, 5, 15, 5);
    
    // View control buttons
    view_home_btn_ = new QPushButton("🏠");
    view_home_btn_->setObjectName("viewControlBtn");
    view_home_btn_->setToolTip("Home View (Spacebar)");
    view_home_btn_->setFixedSize(40, 40);
    
    view_top_btn_ = new QPushButton("⬆️");
    view_top_btn_->setObjectName("viewControlBtn");
    view_top_btn_->setToolTip("Top View (T)");
    view_top_btn_->setFixedSize(40, 40);
    
    view_front_btn_ = new QPushButton("👁️");
    view_front_btn_->setObjectName("viewControlBtn");
    view_front_btn_->setToolTip("Front View (F)");
    view_front_btn_->setFixedSize(40, 40);
    
    view_right_btn_ = new QPushButton("➡️");
    view_right_btn_->setObjectName("viewControlBtn");
    view_right_btn_->setToolTip("Right View (R)");
    view_right_btn_->setFixedSize(40, 40);
    
    // View mode combo
    view_mode_combo_ = new QComboBox();
    view_mode_combo_->setObjectName("viewModeCombo");
    view_mode_combo_->addItems({"Solid", "Wireframe", "X-Ray", "Layer Preview"});
    view_mode_combo_->setMinimumWidth(120);
    
    viewport_toolbar_layout_->addWidget(view_home_btn_);
    viewport_toolbar_layout_->addWidget(view_top_btn_);
    viewport_toolbar_layout_->addWidget(view_front_btn_);
    viewport_toolbar_layout_->addWidget(view_right_btn_);
    viewport_toolbar_layout_->addSpacing(20);
    viewport_toolbar_layout_->addWidget(new QLabel("View:"));
    viewport_toolbar_layout_->addWidget(view_mode_combo_);
    viewport_toolbar_layout_->addStretch();
    
    // Layer preview slider
    layer_slider_ = new ModernSlider(Qt::Horizontal);
    layer_slider_->setObjectName("layerSlider");
    layer_slider_->setRange(0, 100);
    layer_slider_->setValue(100);
    layer_slider_->setMinimumWidth(200);
    layer_slider_->setVisible(false); // Hidden until slicing
    
    layer_info_label_ = new QLabel("Layer 0/0");
    layer_info_label_->setObjectName("layerInfoLabel");
    layer_info_label_->setVisible(false);
    
    viewport_toolbar_layout_->addWidget(new QLabel("Layer:"));
    viewport_toolbar_layout_->addWidget(layer_slider_);
    viewport_toolbar_layout_->addWidget(layer_info_label_);
    
    center_layout_->addWidget(viewport_toolbar_);
    
    // 3D OpenGL viewport
    viewport_3d_ = new QOpenGLWidget();
    viewport_3d_->setObjectName("viewport3D");
    viewport_3d_->setMinimumSize(400, 300);
    center_layout_->addWidget(viewport_3d_);
    
    // Viewport status bar
    viewport_status_ = new QWidget();
    viewport_status_->setObjectName("viewportStatus");
    viewport_status_->setFixedHeight(40);
    
    viewport_status_layout_ = new QHBoxLayout(viewport_status_);
    viewport_status_layout_->setContentsMargins(15, 5, 15, 5);
    
    print_time_label_ = new QLabel("⏱️ Est. Time: --");
    print_time_label_->setObjectName("statusLabel");
    
    material_usage_label_ = new QLabel("🧵 Material: -- g");  
    material_usage_label_->setObjectName("statusLabel");
    
    cost_estimate_label_ = new QLabel("💰 Cost: $--");
    cost_estimate_label_->setObjectName("statusLabel");
    
    slice_preview_btn_ = new GlowButton("🔍 Preview Slice");
    slice_preview_btn_->setGlowColor(QColor(0, 150, 255));
    slice_preview_btn_->setVisible(false);
    
    viewport_status_layout_->addWidget(print_time_label_);
    viewport_status_layout_->addSpacing(20);
    viewport_status_layout_->addWidget(material_usage_label_);
    viewport_status_layout_->addSpacing(20);
    viewport_status_layout_->addWidget(cost_estimate_label_);
    viewport_status_layout_->addStretch();
    viewport_status_layout_->addWidget(slice_preview_btn_);
    
    center_layout_->addWidget(viewport_status_);
    
    main_splitter_->addWidget(center_panel_);
}

void MakoMainWindow::setupSmartSettings() {
    // === RIGHT PANEL ===
    right_panel_ = new QWidget();
    right_panel_->setObjectName("rightPanel");
    right_layout_ = new QVBoxLayout(right_panel_);
    right_layout_->setContentsMargins(20, 20, 20, 20);
    right_layout_->setSpacing(0);
    
    // Smart settings tabs
    settings_tabs_ = new QTabWidget();
    settings_tabs_->setObjectName("settingsTabs");
    
    // === PRINT TAB - Essential Settings ===
    print_scroll_ = new QScrollArea();
    print_widget_ = new QWidget();
    print_layout_ = new QVBoxLayout(print_widget_);
    print_layout_->setSpacing(20);
    
    // Quality slider - the heart of simplicity
    quality_group_ = createSettingGroup(
        "Print Quality",
        "Higher quality = finer details, longer print time",
        createQualitySlider()
    );
    print_layout_->addWidget(quality_group_);
    
    // Speed vs Quality balance
    speed_group_ = createSettingGroup(
        "Speed Balance", 
        "Find the perfect balance for your needs",
        createSpeedBalance()
    );
    print_layout_->addWidget(speed_group_);
    
    print_layout_->addStretch();
    print_scroll_->setWidget(print_widget_);
    print_scroll_->setWidgetResizable(true);
    settings_tabs_->addTab(print_scroll_, "🎯 Print");
    
    // === MATERIAL TAB ===
    material_scroll_ = new QScrollArea();
    material_widget_ = new QWidget();
    material_layout_ = new QVBoxLayout(material_widget_);
    material_layout_->setSpacing(20);
    
    material_group_ = createSettingGroup(
        "Material Settings",
        "Choose your filament and optimize temperatures",
        createMaterialSelector()
    );
    material_layout_->addWidget(material_group_);
    
    material_layout_->addStretch();
    material_scroll_->setWidget(material_widget_);
    material_scroll_->setWidgetResizable(true);  
    settings_tabs_->addTab(material_scroll_, "🧵 Material");
    
    // === SUPPORT TAB ===
    support_scroll_ = new QScrollArea();
    support_widget_ = new QWidget();
    support_layout_ = new QVBoxLayout(support_widget_);
    support_layout_->setSpacing(20);
    
    support_settings_group_ = createSettingGroup(
        "Support Generation",
        "Intelligent supports that are easy to remove",
        createSupportControls()
    );
    support_layout_->addWidget(support_settings_group_);
    
    support_layout_->addStretch();
    support_scroll_->setWidget(support_widget_);
    support_scroll_->setWidgetResizable(true);
    settings_tabs_->addTab(support_scroll_, "🏗️ Support");
    
    // === ADVANCED TAB ===
    advanced_scroll_ = new QScrollArea();
    advanced_widget_ = new QWidget();
    advanced_layout_ = new QVBoxLayout(advanced_widget_);
    advanced_layout_->setSpacing(20);
    
    // This will contain all 250+ parameters in organized groups
    auto* advanced_label = new QLabel("Advanced settings for expert users...");
    advanced_label->setAlignment(Qt::AlignCenter);
    advanced_layout_->addWidget(advanced_label);
    advanced_layout_->addStretch();
    
    advanced_scroll_->setWidget(advanced_widget_);
    advanced_scroll_->setWidgetResizable(true);
    settings_tabs_->addTab(advanced_scroll_, "⚙️ Advanced");
    
    right_layout_->addWidget(settings_tabs_);
    
    main_splitter_->addWidget(right_panel_);
}

void MakoMainWindow::setupActionPanel() {
    // === BOTTOM PANEL ===
    bottom_panel_ = new QWidget();
    bottom_panel_->setObjectName("bottomPanel");
    bottom_panel_->setFixedHeight(80);
    
    bottom_layout_ = new QHBoxLayout(bottom_panel_);
    bottom_layout_->setContentsMargins(20, 10, 20, 10);
    bottom_layout_->setSpacing(20);
    
    // Progress section
    progress_section_ = new QWidget();
    progress_layout_ = new QVBoxLayout(progress_section_);
    progress_layout_->setSpacing(5);
    
    slice_progress_ = new SmartProgressBar();
    slice_progress_->setObjectName("sliceProgress");
    slice_progress_->setVisible(false);
    
    slice_status_ = new QLabel("Ready to slice");
    slice_status_->setObjectName("sliceStatus");
    
    progress_layout_->addWidget(slice_status_);
    progress_layout_->addWidget(slice_progress_);
    
    // Action buttons
    action_section_ = new QWidget();
    action_layout_ = new QHBoxLayout(action_section_);
    action_layout_->setSpacing(15);
    
    slice_btn_ = new GlowButton("🚀 Slice Model");
    slice_btn_->setObjectName("sliceBtn");
    slice_btn_->setGlowColor(QColor(0, 255, 127));
    slice_btn_->setMinimumSize(120, 50);
    slice_btn_->setEnabled(false); // Enabled when model loaded
    
    preview_btn_ = new GlowButton("👁️ Preview");
    preview_btn_->setObjectName("previewBtn");
    preview_btn_->setGlowColor(QColor(0, 150, 255));
    preview_btn_->setMinimumSize(100, 50);
    preview_btn_->setVisible(false); // Shown after slicing
    
    save_gcode_btn_ = new GlowButton("💾 Save G-code");
    save_gcode_btn_->setObjectName("saveGcodeBtn");
    save_gcode_btn_->setGlowColor(QColor(255, 140, 0));
    save_gcode_btn_->setMinimumSize(120, 50);
    save_gcode_btn_->setVisible(false); // Shown after slicing
    
    print_btn_ = new GlowButton("🖨️ Print Now");
    print_btn_->setObjectName("printBtn");
    print_btn_->setGlowColor(QColor(255, 20, 147));
    print_btn_->setMinimumSize(120, 50);
    print_btn_->setVisible(false); // Shown after slicing
    
    camera_monitor_btn_ = new GlowButton("📹 Monitor");
    camera_monitor_btn_->setObjectName("cameraMonitorBtn");
    camera_monitor_btn_->setGlowColor(QColor(138, 43, 226));
    camera_monitor_btn_->setMinimumSize(100, 50);
    camera_monitor_btn_->setToolTip("Open camera monitor window");
    
    action_layout_->addWidget(slice_btn_);
    action_layout_->addWidget(preview_btn_);
    action_layout_->addWidget(save_gcode_btn_);
    action_layout_->addWidget(print_btn_);
    action_layout_->addWidget(camera_monitor_btn_);
    
    // Quick stats
    stats_section_ = new QWidget();
    stats_layout_ = new QVBoxLayout(stats_section_);
    stats_layout_->setSpacing(2);
    
    estimated_time_ = new QLabel("⏱️ --:--");
    estimated_time_->setObjectName("quickStat");
    
    material_weight_ = new QLabel("🧵 -- g");
    material_weight_->setObjectName("quickStat");
    
    print_cost_ = new QLabel("💰 $--");
    print_cost_->setObjectName("quickStat");
    
    stats_layout_->addWidget(estimated_time_);
    stats_layout_->addWidget(material_weight_);
    stats_layout_->addWidget(print_cost_);
    
    bottom_layout_->addWidget(progress_section_);
    bottom_layout_->addStretch();
    bottom_layout_->addWidget(action_section_);
    bottom_layout_->addStretch();
    bottom_layout_->addWidget(stats_section_);
    
    // Add to main layout
    qobject_cast<QVBoxLayout*>(centralWidget()->layout())->addWidget(bottom_panel_);
    
    // Connect action buttons
    connect(slice_btn_, &QPushButton::clicked, this, &MakoMainWindow::onSliceClicked);
    connect(preview_btn_, &QPushButton::clicked, this, &MakoMainWindow::onPreviewClicked);  
    connect(print_btn_, &QPushButton::clicked, this, &MakoMainWindow::onPrintClicked);
    connect(camera_monitor_btn_, &QPushButton::clicked, this, &MakoMainWindow::onCameraMonitorClicked);
}

QWidget* MakoMainWindow::createQualitySlider() {
    auto* widget = new QWidget();
    auto* layout = new QVBoxLayout(widget);
    layout->setSpacing(10);
    
    // Main quality slider
    quality_slider_ = new ModernSlider(Qt::Horizontal);
    quality_slider_->setRange(0, 100);
    quality_slider_->setValue(70); // Default to "High" quality
    quality_slider_->setObjectName("qualitySlider");
    
    // Quality labels
    auto* label_layout = new QHBoxLayout();
    auto* draft_label = new QLabel("Draft\n(0.3mm)");
    draft_label->setObjectName("qualityRangeLabel");
    draft_label->setAlignment(Qt::AlignLeft);
    
    auto* normal_label = new QLabel("Normal\n(0.2mm)");
    normal_label->setObjectName("qualityRangeLabel");
    normal_label->setAlignment(Qt::AlignCenter);
    
    auto* fine_label = new QLabel("Fine\n(0.15mm)");
    fine_label->setObjectName("qualityRangeLabel");
    
    auto* ultra_label = new QLabel("Ultra\n(0.1mm)");
    ultra_label->setObjectName("qualityRangeLabel");
    ultra_label->setAlignment(Qt::AlignRight);
    
    label_layout->addWidget(draft_label);
    label_layout->addStretch();
    label_layout->addWidget(normal_label);
    label_layout->addStretch();
    label_layout->addWidget(fine_label);
    label_layout->addStretch();
    label_layout->addWidget(ultra_label);
    
    // Current quality display
    quality_label_ = new QLabel("High Quality (0.15mm layers)");
    quality_label_->setObjectName("currentQualityLabel");
    quality_label_->setAlignment(Qt::AlignCenter);
    
    quality_description_ = new QLabel("Perfect balance of detail and speed");
    quality_description_->setObjectName("qualityDescription");
    quality_description_->setAlignment(Qt::AlignCenter);
    
    // Advanced toggle
    adaptive_layers_check_ = new QCheckBox("🧠 AI Adaptive Layers");
    adaptive_layers_check_->setObjectName("adaptiveLayersCheck");
    adaptive_layers_check_->setChecked(true);
    adaptive_layers_check_->setToolTip("Let AI optimize layer heights for best quality");
    
    layout->addWidget(quality_label_);
    layout->addWidget(quality_slider_);
    layout->addLayout(label_layout);
    layout->addWidget(quality_description_);
    layout->addWidget(adaptive_layers_check_);
    
    // Connect slider
    connect(quality_slider_, &QSlider::valueChanged, this, &MakoMainWindow::onQualitySliderChanged);
    
    return widget;
}

QWidget* MakoMainWindow::createSpeedBalance() {
    auto* widget = new QWidget();
    auto* layout = new QVBoxLayout(widget);
    layout->setSpacing(10);
    
    // Speed balance slider
    speed_balance_slider_ = new ModernSlider(Qt::Horizontal);
    speed_balance_slider_->setRange(0, 100);
    speed_balance_slider_->setValue(60); // Slightly toward speed
    speed_balance_slider_->setObjectName("speedBalanceSlider");
    
    // Speed labels
    auto* speed_label_layout = new QHBoxLayout();
    auto* quality_label = new QLabel("Quality\n(Slow)");
    quality_label->setObjectName("speedRangeLabel");
    
    auto* balanced_label = new QLabel("Balanced");
    balanced_label->setObjectName("speedRangeLabel");
    balanced_label->setAlignment(Qt::AlignCenter);
    
    auto* speed_label_right = new QLabel("Speed\n(Fast)");
    speed_label_right->setObjectName("speedRangeLabel");
    speed_label_right->setAlignment(Qt::AlignRight);
    
    speed_label_layout->addWidget(quality_label);
    speed_label_layout->addStretch();
    speed_label_layout->addWidget(balanced_label);
    speed_label_layout->addStretch();
    speed_label_layout->addWidget(speed_label_right);
    
    // Current speed display
    speed_label_ = new QLabel("Balanced Speed (65 mm/s)");
    speed_label_->setObjectName("currentSpeedLabel");
    speed_label_->setAlignment(Qt::AlignCenter);
    
    // VFA elimination
    vfa_elimination_check_ = new QCheckBox("⚡ VFA Elimination");
    vfa_elimination_check_->setObjectName("vfaEliminationCheck");
    vfa_elimination_check_->setChecked(true);
    vfa_elimination_check_->setToolTip("Eliminate vibrations for smoother surfaces");
    
    layout->addWidget(speed_label_);
    layout->addWidget(speed_balance_slider_);
    layout->addLayout(speed_label_layout);
    layout->addWidget(vfa_elimination_check_);
    
    // Connect slider
    connect(speed_balance_slider_, &QSlider::valueChanged, this, &MakoMainWindow::onSpeedBalanceChanged);
    
    return widget;
}

QWidget* MakoMainWindow::createMaterialSelector() {
    auto* widget = new QWidget();
    auto* layout = new QVBoxLayout(widget);
    layout->setSpacing(15);
    
    // Material preset dropdown
    material_preset_combo_ = new QComboBox();
    material_preset_combo_->setObjectName("materialPresetCombo");
    material_preset_combo_->addItems({
        "Generic PLA (210°C)",
        "Generic ABS (245°C)",
        "Generic PETG (230°C)",
        "TPU Flexible (220°C)",
        "Wood-filled PLA (200°C)",
        "Carbon Fiber PETG (260°C)",
        "Custom Material..."
    });
    
    // Temperature controls
    auto* temp_layout = new QGridLayout();
    
    temp_layout->addWidget(new QLabel("🔥 Nozzle:"), 0, 0);
    nozzle_temp_spin_ = new QDoubleSpinBox();
    nozzle_temp_spin_->setRange(150, 350);
    nozzle_temp_spin_->setValue(210);
    nozzle_temp_spin_->setSuffix("°C");
    nozzle_temp_spin_->setObjectName("tempSpinBox");
    temp_layout->addWidget(nozzle_temp_spin_, 0, 1);
    
    temp_layout->addWidget(new QLabel("🛏️ Bed:"), 1, 0);
    bed_temp_spin_ = new QDoubleSpinBox();
    bed_temp_spin_->setRange(0, 120);
    bed_temp_spin_->setValue(60);
    bed_temp_spin_->setSuffix("°C");
    bed_temp_spin_->setObjectName("tempSpinBox");
    temp_layout->addWidget(bed_temp_spin_, 1, 1);
    
    // Advanced material settings button
    material_settings_btn_ = new QPushButton("⚙️ Advanced Material Settings");
    material_settings_btn_->setObjectName("materialSettingsBtn");
    
    layout->addWidget(new QLabel("Material Preset:"));
    layout->addWidget(material_preset_combo_);
    layout->addLayout(temp_layout);
    layout->addWidget(material_settings_btn_);
    
    // Connect material selector
    connect(material_preset_combo_, QOverload<const QString&>::of(&QComboBox::currentTextChanged),
            this, &MakoMainWindow::onMaterialChanged);
    
    return widget;
}

QWidget* MakoMainWindow::createSupportControls() {
    auto* widget = new QWidget();
    auto* layout = new QVBoxLayout(widget);
    layout->setSpacing(15);
    
    // Enable supports
    enable_supports_check_ = new QCheckBox("🏗️ Generate Supports");
    enable_supports_check_->setObjectName("enableSupportsCheck");
    enable_supports_check_->setChecked(true);
    
    // Support type
    auto* type_layout = new QHBoxLayout();
    type_layout->addWidget(new QLabel("Type:"));
    
    support_type_combo_ = new QComboBox();
    support_type_combo_->setObjectName("supportTypeCombo");
    support_type_combo_->addItems({"🌳 Tree (Recommended)", "📐 Classic Grid", "🧠 Intelligent"});
    type_layout->addWidget(support_type_combo_);
    
    // Support density slider
    auto* density_layout = new QVBoxLayout();
    density_layout->addWidget(new QLabel("Density:"));
    
    support_density_slider_ = new ModernSlider(Qt::Horizontal);
    support_density_slider_->setRange(5, 50);
    support_density_slider_->setValue(15);
    support_density_slider_->setObjectName("supportDensitySlider");
    
    auto* density_labels = new QHBoxLayout();
    density_labels->addWidget(new QLabel("Light"));
    density_labels->addStretch();
    density_labels->addWidget(new QLabel("Dense"));
    
    density_layout->addWidget(support_density_slider_);
    density_layout->addLayout(density_labels);
    
    // Intelligent features
    tree_supports_check_ = new QCheckBox("🌿 Easy-Remove Tree Supports");
    tree_supports_check_->setObjectName("treeSupportsCheck");
    tree_supports_check_->setChecked(true);
    tree_supports_check_->setToolTip("Uses less material, easier to remove");
    
    intelligent_supports_check_ = new QCheckBox("🧠 Perpendicular Contact Optimization");
    intelligent_supports_check_->setObjectName("intelligentSupportsCheck"); 
    intelligent_supports_check_->setChecked(true);
    intelligent_supports_check_->setToolTip("MakoSlicer's AI optimizes support contact angles");
    
    layout->addWidget(enable_supports_check_);
    layout->addLayout(type_layout);
    layout->addLayout(density_layout);
    layout->addWidget(tree_supports_check_);
    layout->addWidget(intelligent_supports_check_);
    
    // Connect support settings
    connect(enable_supports_check_, &QCheckBox::toggled, this, &MakoMainWindow::onSupportSettingsChanged);
    connect(support_type_combo_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MakoMainWindow::onSupportSettingsChanged);
    
    return widget;
}

QWidget* MakoMainWindow::createSettingGroup(const QString& title, const QString& description, 
                                           QWidget* content) {
    auto* group = new QGroupBox(title);
    group->setObjectName("settingGroup");
    
    auto* layout = new QVBoxLayout(group);
    layout->setSpacing(10);
    
    // Description label
    auto* desc_label = new QLabel(description);
    desc_label->setObjectName("settingDescription");
    desc_label->setWordWrap(true);
    layout->addWidget(desc_label);
    
    // Content
    layout->addWidget(content);
    
    return group;
}

void MakoMainWindow::applyModernStyling() {
    QString dark_theme = R"(
        /* Main Window */
        QMainWindow {
            background-color: #1e1e1e;
            color: #ffffff;
        }
        
        /* Panels */
        #leftPanel, #rightPanel {
            background-color: #2d2d2d;
            border-right: 1px solid #404040;
        }
        
        #centerPanel {
            background-color: #1e1e1e;
        }
        
        #bottomPanel {
            background-color: #2d2d2d;
            border-top: 1px solid #404040;
        }
        
        /* Hero Section */
        #heroSection {
            background: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1,
                stop: 0 #3a3a3a, stop: 1 #2d2d2d);
            border: 2px dashed #555555;
            border-radius: 12px;
            padding: 20px;
        }
        
        #heroTitle {
            font-size: 18px;
            font-weight: bold;
            color: #ffffff;
        }
        
        #heroSubtitle {
            font-size: 14px;
            color: #b0b0b0;
        }
        
        #dragDropHint {
            font-size: 12px;
            color: #808080;
        }
        
        /* Group Boxes */
        QGroupBox {
            font-weight: bold;
            border: 2px solid #404040;
            border-radius: 8px;
            margin: 12px 0px;
            padding-top: 20px;
            background-color: #333333;
        }
        
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 15px;
            padding: 0 8px 0 8px;
            color: #ffffff;
            font-size: 14px;
        }
        
        #settingGroup {
            border: 1px solid #505050;
            background-color: #383838;
        }
        
        /* Buttons */
        QPushButton {
            background: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1,
                stop: 0 #505050, stop: 1 #404040);
            border: 1px solid #606060;
            border-radius: 6px;
            padding: 8px 16px;
            color: #ffffff;
            font-weight: bold;
            min-height: 20px;
        }
        
        QPushButton:hover {
            background: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1,
                stop: 0 #606060, stop: 1 #505050);
            border-color: #707070;
        }
        
        QPushButton:pressed {
            background: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1,
                stop: 0 #404040, stop: 1 #505050);
        }
        
        QPushButton:disabled {
            background-color: #2a2a2a;
            border-color: #3a3a3a;
            color: #666666;
        }
        
        /* Preset Buttons */
        #loadModelBtn, #sliceBtn, #previewBtn, #saveGcodeBtn, #printBtn {
            font-size: 14px;
            min-height: 35px;
            border-radius: 8px;
        }
        
        /* View Control Buttons */
        #viewControlBtn {
            border-radius: 20px;
            font-size: 16px;
            min-width: 40px;
            min-height: 40px;
        }
        
        /* Lists and Trees */
        QListWidget {
            background-color: #2a2a2a;
            border: 1px solid #404040;
            border-radius: 4px;
            color: #ffffff;
            selection-background-color: #0078d4;
        }
        
        QListWidget::item {
            padding: 5px;
            border-bottom: 1px solid #3a3a3a;
        }
        
        QListWidget::item:hover {
            background-color: #3a3a3a;
        }
        
        /* Combo Boxes */
        QComboBox {
            background-color: #404040;
            border: 1px solid #606060;
            border-radius: 4px;
            padding: 5px 10px;
            color: #ffffff;
            min-height: 20px;
        }
        
        QComboBox:hover {
            border-color: #0078d4;
        }
        
        QComboBox::drop-down {
            border: none;
            width: 20px;
        }
        
        QComboBox::down-arrow {
            image: url(:/icons/dropdown_arrow.png);
            width: 12px;
            height: 12px;
        }
        
        QComboBox QAbstractItemView {
            background-color: #404040;
            border: 1px solid #606060;
            selection-background-color: #0078d4;
            color: #ffffff;
        }
        
        /* Spin Boxes */
        QSpinBox, QDoubleSpinBox {
            background-color: #404040;
            border: 1px solid #606060;
            border-radius: 4px;
            padding: 5px;
            color: #ffffff;
            min-height: 20px;
        }
        
        QSpinBox:hover, QDoubleSpinBox:hover {
            border-color: #0078d4;
        }
        
        /* Check Boxes */
        QCheckBox {
            color: #ffffff;
            spacing: 8px;
        }
        
        QCheckBox::indicator {
            width: 18px;
            height: 18px;
            border-radius: 3px;
            border: 2px solid #606060;
            background-color: #404040;
        }
        
        QCheckBox::indicator:hover {
            border-color: #0078d4;
        }
        
        QCheckBox::indicator:checked {
            background-color: #0078d4;
            border-color: #0078d4;
            image: url(:/icons/checkmark.png);
        }
        
        /* Sliders */
        QSlider::groove:horizontal {
            background-color: #404040;
            height: 6px;
            border-radius: 3px;
        }
        
        QSlider::handle:horizontal {
            background: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1,
                stop: 0 #0078d4, stop: 1 #005a9e);
            width: 20px;
            height: 20px;
            border-radius: 10px;
            margin: -7px 0;
        }
        
        QSlider::handle:horizontal:hover {
            background: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1,
                stop: 0 #106ebe, stop: 1 #0078d4);
        }
        
        QSlider::sub-page:horizontal {
            background: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1,
                stop: 0 #0078d4, stop: 1 #005a9e);
            border-radius: 3px;
        }
        
        /* Progress Bar */
        QProgressBar {
            background-color: #404040;
            border: 1px solid #606060;
            border-radius: 4px;
            text-align: center;
            color: #ffffff;
        }
        
        QProgressBar::chunk {
            background: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1,
                stop: 0 #0078d4, stop: 1 #005a9e);
            border-radius: 3px;
        }
        
        /* Tabs */
        QTabWidget::pane {
            border: 1px solid #404040;
            background-color: #2d2d2d;
        }
        
        QTabBar::tab {
            background: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1,
                stop: 0 #505050, stop: 1 #404040);
            border: 1px solid #606060;
            border-bottom: none;
            padding: 8px 16px;
            margin-right: 2px;
            color: #b0b0b0;
            border-top-left-radius: 6px;
            border-top-right-radius: 6px;
        }
        
        QTabBar::tab:selected {
            background: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1,
                stop: 0 #0078d4, stop: 1 #005a9e);
            color: #ffffff;
            font-weight: bold;
        }
        
        QTabBar::tab:hover:!selected {
            background: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1,
                stop: 0 #606060, stop: 1 #505050);
            color: #ffffff;
        }
        
        /* Scroll Areas */
        QScrollArea {
            background-color: transparent;
            border: none;
        }
        
        QScrollBar:vertical {
            background-color: #2d2d2d;
            width: 12px;
            border-radius: 6px;
        }
        
        QScrollBar::handle:vertical {
            background-color: #505050;
            border-radius: 6px;
            min-height: 20px;
        }
        
        QScrollBar::handle:vertical:hover {
            background-color: #606060;
        }
        
        /* Labels */
        QLabel {
            color: #ffffff;
        }
        
        #settingDescription {
            color: #b0b0b0;
            font-style: italic;
        }
        
        #currentQualityLabel, #currentSpeedLabel {
            font-size: 14px;
            font-weight: bold;
            color: #0078d4;
        }
        
        #qualityDescription {
            font-size: 12px;
            color: #b0b0b0;
        }
        
        #qualityRangeLabel, #speedRangeLabel {
            font-size: 10px;
            color: #808080;
        }
        
        #statusLabel, #quickStat {
            font-size: 12px;
            color: #b0b0b0;
            font-weight: bold;
        }
        
        #layerInfoLabel {
            color: #0078d4;
            font-weight: bold;
        }
        
        /* Viewport */
        #viewport3D {
            background-color: #1a1a1a;
            border: 1px solid #404040;
        }
        
        #viewportToolbar, #viewportStatus {
            background-color: #333333;
            border: none;
        }
    )";
    
    setStyleSheet(dark_theme);
}

// === SLOT IMPLEMENTATIONS ===

void MakoMainWindow::onQualityPresetClicked() {
    quality_slider_->setValue(85); // High quality
    animateButtonPress(quality_preset_btn_);
    applyIntelligentDefaults();
}

void MakoMainWindow::onSpeedPresetClicked() {
    speed_balance_slider_->setValue(80); // Speed focused
    animateButtonPress(speed_preset_btn_);
    applyIntelligentDefaults();
}

void MakoMainWindow::onStrengthPresetClicked() {
    quality_slider_->setValue(60); // Moderate quality for strength
    // TODO: Set high infill, extra perimeters
    animateButtonPress(strength_preset_btn_);
    applyIntelligentDefaults();
}

void MakoMainWindow::onDetailedPresetClicked() {
    quality_slider_->setValue(95); // Ultra quality
    animateButtonPress(detailed_preset_btn_);
    applyIntelligentDefaults();
}

void MakoMainWindow::onQualitySliderChanged(int value) {
    // Update quality display based on slider value
    QString quality_text, description;
    double layer_height;
    
    if (value <= 25) {
        quality_text = "Draft Quality (0.3mm layers)";
        description = "Fast prints with visible layer lines";
        layer_height = 0.3;
    } else if (value <= 50) {
        quality_text = "Normal Quality (0.2mm layers)";
        description = "Good balance of speed and quality";
        layer_height = 0.2;
    } else if (value <= 75) {
        quality_text = "High Quality (0.15mm layers)";
        description = "Fine details with moderate print time";
        layer_height = 0.15;
    } else {
        quality_text = "Ultra Quality (0.1mm layers)";
        description = "Maximum detail, longest print time";
        layer_height = 0.1;
    }
    
    quality_label_->setText(quality_text);
    quality_description_->setText(description);
    
    // Update layer height spinbox if it exists
    if (layer_height_spin_) {
        layer_height_spin_->setValue(layer_height);
    }
    
    updatePrintEstimates();
}

void MakoMainWindow::onSpeedBalanceChanged(int value) {
    // Calculate speed based on slider value
    int speed = 30 + (value * 100) / 100; // 30-130 mm/s range
    
    QString speed_text;
    if (value <= 33) {
        speed_text = QString("Quality Focus (%1 mm/s)").arg(speed);
    } else if (value <= 66) {
        speed_text = QString("Balanced Speed (%1 mm/s)").arg(speed);
    } else {
        speed_text = QString("Speed Focus (%1 mm/s)").arg(speed);
    }
    
    speed_label_->setText(speed_text);
    
    updatePrintEstimates();
}

void MakoMainWindow::onMaterialChanged(const QString& material) {
    // Parse material string to extract temperatures
    if (material.contains("PLA")) {
        nozzle_temp_spin_->setValue(210);
        bed_temp_spin_->setValue(60);
    } else if (material.contains("ABS")) {
        nozzle_temp_spin_->setValue(245);
        bed_temp_spin_->setValue(80);
    } else if (material.contains("PETG")) {
        nozzle_temp_spin_->setValue(230);
        bed_temp_spin_->setValue(70);
    } else if (material.contains("TPU")) {
        nozzle_temp_spin_->setValue(220);
        bed_temp_spin_->setValue(50);
    }
    
    updatePrintEstimates();
}

void MakoMainWindow::onSupportSettingsChanged() {
    bool supports_enabled = enable_supports_check_->isChecked();
    
    // Enable/disable support controls
    support_type_combo_->setEnabled(supports_enabled);
    support_density_slider_->setEnabled(supports_enabled);
    tree_supports_check_->setEnabled(supports_enabled);
    intelligent_supports_check_->setEnabled(supports_enabled);
    
    updatePrintEstimates();
}

void MakoMainWindow::onSliceClicked() {
    slice_btn_->setEnabled(false);
    slice_progress_->setVisible(true);
    
    // Start slicing animation
    animateSliceProgress();
    
    // TODO: Actually start slicing process
    // For now, simulate with a timer
    QTimer::singleShot(3000, [this]() {
        // Slicing complete
        slice_progress_->setVisible(false);
        slice_btn_->setText("🔄 Re-slice");
        slice_btn_->setEnabled(true);
        
        // Show post-slice buttons
        preview_btn_->setVisible(true);
        save_gcode_btn_->setVisible(true);
        print_btn_->setVisible(true);
        slice_preview_btn_->setVisible(true);
        
        // Show layer slider
        layer_slider_->setVisible(true);
        layer_info_label_->setVisible(true);
        layer_info_label_->setText("Layer 245/245");
        
        slice_status_->setText("✅ Slicing complete!");
    });
}

void MakoMainWindow::onPreviewClicked() {
    // Switch to layer preview mode
    view_mode_combo_->setCurrentText("Layer Preview");
    animateButtonPress(preview_btn_);
}

void MakoMainWindow::onPrintClicked() {
    // TODO: Send to printer or show print dialog
    animateButtonPress(print_btn_);
    slice_status_->setText("🖨️ Printing started!");
}

void MakoMainWindow::onCameraMonitorClicked() {
    // Animation feedback
    animateButtonPress(camera_monitor_btn_);
    
    // Show camera monitor window
    if (!camera_monitor_window_) {
        camera_monitor_window_ = new CameraMonitorWindow(this);
        
        // Add some demo cameras for testing
        camera_monitor_window_->addCamera("Prusa i3 MK3S+", "http://192.168.1.100:8080/stream", "mjpeg");
        camera_monitor_window_->addCamera("Ender 3 V2", "http://192.168.1.101:8080/stream", "mjpeg");
    }
    
    camera_monitor_window_->show();
    camera_monitor_window_->raise();
    camera_monitor_window_->activateWindow();
}

void MakoMainWindow::setupCameraMonitoring() {
    // Camera monitoring is set up on-demand when user clicks the button
    // This keeps startup fast and lightweight
}

void MakoMainWindow::addPrinterCamera(const QString& printer_name, const QString& camera_url) {
    if (!camera_monitor_window_) {
        camera_monitor_window_ = new CameraMonitorWindow(this);
    }
    camera_monitor_window_->addCamera(printer_name, camera_url, "mjpeg");
}

void MakoMainWindow::updateCameraStatus(const QString& printer_name, bool connected) {
    if (camera_monitor_window_) {
        // Update connection status in monitor window
        // Implementation would depend on CameraMonitorWindow interface
    }
}

void MakoMainWindow::updatePrintEstimates() {
    // TODO: Calculate real estimates based on settings
    // For now, show example data
    
    int quality = quality_slider_->value();
    int speed_balance = speed_balance_slider_->value();
    
    // Estimate print time (inverse relation with quality and speed)
    int base_minutes = 120; // 2 hours base
    double quality_factor = 2.0 - (quality / 100.0); // 1.0 to 2.0
    double speed_factor = 1.5 - (speed_balance / 100.0) * 0.8; // 1.5 to 0.7
    
    int total_minutes = static_cast<int>(base_minutes * quality_factor * speed_factor);
    int hours = total_minutes / 60;
    int minutes = total_minutes % 60;
    
    QString time_str = QString("%1h %2m").arg(hours).arg(minutes, 2, 10, QChar('0'));
    
    // Update labels
    print_time_label_->setText(QString("⏱️ Est. Time: %1").arg(time_str));
    estimated_time_->setText(QString("⏱️ %1").arg(time_str));
    
    // Estimate material usage
    double material_grams = 15.5 + (quality / 100.0) * 5.0; // 15-20g range
    material_usage_label_->setText(QString("🧵 Material: %1g").arg(material_grams, 0, 'f', 1));
    material_weight_->setText(QString("🧵 %1g").arg(material_grams, 0, 'f', 1));
    
    // Estimate cost
    double cost = material_grams * 0.03; // $0.03/gram
    cost_estimate_label_->setText(QString("💰 Cost: $%1").arg(cost, 0, 'f', 2));
    print_cost_->setText(QString("💰 $%1").arg(cost, 0, 'f', 2));
}

void MakoMainWindow::animateSliceProgress() {
    slice_progress_->setVisible(true);
    slice_status_->setText("🔄 Analyzing model...");
    
    // Simulate slicing progress
    auto* timer = new QTimer(this);
    int progress = 0;
    
    connect(timer, &QTimer::timeout, [this, timer, &progress]() {
        progress += 2;
        
        if (progress <= 30) {
            slice_status_->setText("🔄 Analyzing geometry...");
        } else if (progress <= 60) {
            slice_status_->setText("🔄 Generating layers...");  
        } else if (progress <= 90) {
            slice_status_->setText("🔄 Optimizing toolpaths...");
        } else {
            slice_status_->setText("🔄 Finalizing G-code...");
        }
        
        slice_progress_->setValue(progress);
        
        if (progress >= 100) {
            timer->stop();
            timer->deleteLater();
        }
    });
    
    timer->start(50); // Update every 50ms
}

void MakoMainWindow::animateButtonPress(QPushButton* button) {
    // Simple press animation
    auto* animation = new QPropertyAnimation(button, "pos");
    animation->setDuration(100);
    animation->setStartValue(button->pos());
    animation->setEndValue(button->pos() + QPoint(0, 2));
    animation->setEasingCurve(QEasingCurve::InOutQuad);
    
    connect(animation, &QPropertyAnimation::finished, [button, animation]() {
        auto* return_animation = new QPropertyAnimation(button, "pos");
        return_animation->setDuration(100);
        return_animation->setStartValue(button->pos());
        return_animation->setEndValue(button->pos() - QPoint(0, 2));
        return_animation->start(QAbstractAnimation::DeleteWhenStopped);
        animation->deleteLater();
    });
    
    animation->start();
}

void MakoMainWindow::applyIntelligentDefaults() {
    // TODO: Apply AI-driven intelligent defaults based on model and settings
    updatePrintEstimates();
}

// === CUSTOM WIDGET IMPLEMENTATIONS ===

ModernSlider::ModernSlider(Qt::Orientation orientation, QWidget* parent)
    : QSlider(orientation, parent),
      accent_color_(0, 120, 215),
      track_color_(64, 64, 64),
      is_hovering_(false) {
    
    setFocusPolicy(Qt::NoFocus);
}

void ModernSlider::paintEvent(QPaintEvent* event) {
    // Custom modern slider appearance with smooth gradients
    QSlider::paintEvent(event);
}

GlowButton::GlowButton(const QString& text, QWidget* parent)
    : QPushButton(text, parent),
      glow_color_(0, 150, 255),
      glow_radius_(10),
      is_glowing_(false) {
    
    setFocusPolicy(Qt::NoFocus);
    
    glow_animation_ = new QPropertyAnimation(this, "geometry");
    glow_animation_->setDuration(200);
}

void GlowButton::setGlowColor(const QColor& color) {
    glow_color_ = color;
    update();
}

void GlowButton::setGlowRadius(int radius) {
    glow_radius_ = radius;
    update();
}

void GlowButton::paintEvent(QPaintEvent* event) {
    QPushButton::paintEvent(event);
    
    if (is_glowing_) {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        
        // Draw glow effect
        QColor glow = glow_color_;
        glow.setAlpha(50);
        
        QPen pen(glow, 2);
        painter.setPen(pen);
        painter.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 6, 6);
    }
}

void GlowButton::enterEvent(QEnterEvent* event) {
    is_glowing_ = true;
    update();
    QPushButton::enterEvent(event);
}

void GlowButton::leaveEvent(QEvent* event) {
    is_glowing_ = false;
    update();
    QPushButton::leaveEvent(event);
}

SmartProgressBar::SmartProgressBar(QWidget* parent)
    : QProgressBar(parent),
      pulse_timer_(new QTimer(this)),
      pulse_phase_(0) {
    
    connect(pulse_timer_, &QTimer::timeout, [this]() {
        pulse_phase_ = (pulse_phase_ + 1) % 100;
        update();
    });
}

void SmartProgressBar::setProgress(int value, const QString& status_text) {
    setValue(value);
    status_text_ = status_text;
    
    if (value < maximum()) {
        if (!pulse_timer_->isActive()) {
            pulse_timer_->start(50);
        }
    } else {
        pulse_timer_->stop();
    }
    
    update();
}

void SmartProgressBar::setEstimatedTime(const QString& time_remaining) {
    time_remaining_ = time_remaining;
    update();
}

void SmartProgressBar::paintEvent(QPaintEvent* event) {
    QProgressBar::paintEvent(event);
    
    // Draw status text overlay
    if (!status_text_.isEmpty()) {
        QPainter painter(this);
        painter.setPen(Qt::white);
        painter.drawText(rect(), Qt::AlignCenter, status_text_);
    }
}

DragDropArea::DragDropArea(QWidget* parent)
    : QWidget(parent),
      is_dragging_(false) {
    
    setAcceptDrops(true);
    
    highlight_animation_ = new QPropertyAnimation(this, "geometry");
    highlight_animation_->setDuration(200);
}

void DragDropArea::paintEvent(QPaintEvent* event) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    if (is_dragging_) {
        // Highlight when dragging
        QColor highlight(0, 150, 255, 100);
        painter.fillRect(rect(), highlight);
        
        QPen pen(QColor(0, 150, 255), 3, Qt::DashLine);
        painter.setPen(pen);
        painter.drawRoundedRect(rect().adjusted(5, 5, -5, -5), 12, 12);
    }
    
    QWidget::paintEvent(event);
}

void DragDropArea::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls()) {
        is_dragging_ = true;
        event->acceptProposedAction();
        update();
    }
}

void DragDropArea::dragLeaveEvent(QDragLeaveEvent* event) {
    is_dragging_ = false;
    update();
    QWidget::dragLeaveEvent(event);
}

void DragDropArea::dropEvent(QDropEvent* event) {
    is_dragging_ = false;
    
    const QMimeData* mimeData = event->mimeData();
    if (mimeData->hasUrls()) {
        QList<QUrl> urls = mimeData->urls();
        if (!urls.isEmpty()) {
            QString filename = urls.first().toLocalFile();
            emit fileDropped(filename);
        }
    }
    
    update();
    event->acceptProposedAction();
}

} // namespace gui
} // namespace mako

#include "mako_main_window.moc"