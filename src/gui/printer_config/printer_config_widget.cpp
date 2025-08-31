#include "printer_config_widget.hpp"
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QApplication>
#include <QtCore/QTimer>

namespace mako {
namespace gui {

PrinterConfigWidget::PrinterConfigWidget(QWidget* parent) 
    : QWidget(parent)
    , profile_manager_(std::make_unique<printer::PrinterProfileManager>()) {
    
    setupUI();
    populateProfilesList();
    applyDarkTheme();
    
    // Select first profile by default
    if (profiles_list_->count() > 0) {
        profiles_list_->setCurrentRow(0);
        onProfileSelectionChanged();
    }
}

PrinterConfigWidget::~PrinterConfigWidget() = default;

void PrinterConfigWidget::setupUI() {
    auto* main_layout = new QHBoxLayout(this);
    main_layout->setContentsMargins(8, 8, 8, 8);
    
    main_splitter_ = new QSplitter(Qt::Horizontal, this);
    main_layout->addWidget(main_splitter_);
    
    setupProfilesPanel();
    setupConfigurationTabs();
    setupValidationPanel();
    
    main_splitter_->addWidget(profiles_panel_);
    main_splitter_->addWidget(config_panel_);
    main_splitter_->addWidget(validation_panel_);
    main_splitter_->setStretchFactor(0, 1);  // Profiles panel
    main_splitter_->setStretchFactor(1, 3);  // Configuration panel  
    main_splitter_->setStretchFactor(2, 1);  // Validation panel
}

void PrinterConfigWidget::setupProfilesPanel() {
    profiles_panel_ = new QWidget();
    profiles_layout_ = new QVBoxLayout(profiles_panel_);
    
    // Header
    auto* header = createSectionHeader("Printer Profiles");
    profiles_layout_->addWidget(header);
    
    // Profile list
    profiles_list_ = new QListWidget();
    profiles_list_->setMaximumWidth(250);
    profiles_layout_->addWidget(profiles_list_);
    
    // Action buttons
    auto* buttons_layout = new QHBoxLayout();
    
    new_profile_btn_ = new QPushButton("➕ New");
    duplicate_profile_btn_ = new QPushButton("📋 Copy");  
    delete_profile_btn_ = new QPushButton("🗑️ Delete");
    
    buttons_layout->addWidget(new_profile_btn_);
    buttons_layout->addWidget(duplicate_profile_btn_);
    buttons_layout->addWidget(delete_profile_btn_);
    profiles_layout_->addLayout(buttons_layout);
    
    // Import/Export buttons
    auto* io_layout = new QHBoxLayout();
    import_profile_btn_ = new QPushButton("📥 Import");
    export_profile_btn_ = new QPushButton("📤 Export");
    
    io_layout->addWidget(import_profile_btn_);
    io_layout->addWidget(export_profile_btn_);
    profiles_layout_->addLayout(io_layout);
    
    profiles_layout_->addStretch();
    
    // Connect signals
    connect(profiles_list_, &QListWidget::currentRowChanged, this, &PrinterConfigWidget::onProfileSelectionChanged);
    connect(new_profile_btn_, &QPushButton::clicked, this, &PrinterConfigWidget::onNewProfileClicked);
    connect(duplicate_profile_btn_, &QPushButton::clicked, this, &PrinterConfigWidget::onDuplicateProfileClicked);
    connect(delete_profile_btn_, &QPushButton::clicked, this, &PrinterConfigWidget::onDeleteProfileClicked);
    connect(import_profile_btn_, &QPushButton::clicked, this, &PrinterConfigWidget::onImportProfileClicked);
    connect(export_profile_btn_, &QPushButton::clicked, this, &PrinterConfigWidget::onExportProfileClicked);
}

void PrinterConfigWidget::setupConfigurationTabs() {
    config_panel_ = new QWidget();
    config_layout_ = new QVBoxLayout(config_panel_);
    
    auto* header = createSectionHeader("Printer Configuration");
    config_layout_->addWidget(header);
    
    config_tabs_ = new QTabWidget();
    config_layout_->addWidget(config_tabs_);
    
    setupBasicTab();
    setupDimensionsTab();
    setupExtrudersTab();
    setupTemperaturesTab();
    setupBedLevelingTab();
    setupAdvancedTab();
    setupGcodeTab();
}

void PrinterConfigWidget::setupBasicTab() {
    basic_tab_ = new QWidget();
    auto* layout = new QFormLayout(basic_tab_);
    
    printer_name_edit_ = new QLineEdit();
    manufacturer_edit_ = new QLineEdit();
    model_edit_ = new QLineEdit();
    notes_edit_ = new QTextEdit();
    notes_edit_->setMaximumHeight(80);
    
    kinematics_combo_ = new QComboBox();
    kinematics_combo_->addItems({
        "Cartesian", "Bed Slinger", "CoreXY", "CoreXZ", "H-Bot", 
        "Delta", "Polar", "SCARA", "Hangprinter", "Belt Printer"
    });
    
    firmware_combo_ = new QComboBox();
    firmware_combo_->addItems({
        "Marlin", "Klipper", "Prusa", "Bambu Lab", "Repetier", 
        "RepRap", "Smoothieware", "GRBL", "Sailfish", "Custom"
    });
    
    layout->addRow("Printer Name:", printer_name_edit_);
    layout->addRow("Manufacturer:", manufacturer_edit_);
    layout->addRow("Model:", model_edit_);
    layout->addRow("Kinematics:", kinematics_combo_);
    layout->addRow("Firmware:", firmware_combo_);
    layout->addRow("Notes:", notes_edit_);
    
    config_tabs_->addTab(basic_tab_, "🏷️ Basic Info");
}

void PrinterConfigWidget::setupDimensionsTab() {
    dimensions_tab_ = new QWidget();
    auto* layout = new QFormLayout(dimensions_tab_);
    
    // Build volume
    auto* build_volume_group = new QGroupBox("Build Volume");
    auto* build_layout = new QGridLayout(build_volume_group);
    
    bed_size_x_spin_ = new QDoubleSpinBox();
    bed_size_x_spin_->setRange(50, 1000);
    bed_size_x_spin_->setSuffix(" mm");
    
    bed_size_y_spin_ = new QDoubleSpinBox();
    bed_size_y_spin_->setRange(50, 1000);
    bed_size_y_spin_->setSuffix(" mm");
    
    build_height_z_spin_ = new QDoubleSpinBox();
    build_height_z_spin_->setRange(50, 1000);
    build_height_z_spin_->setSuffix(" mm");
    
    build_layout->addWidget(new QLabel("X (Width):"), 0, 0);
    build_layout->addWidget(bed_size_x_spin_, 0, 1);
    build_layout->addWidget(new QLabel("Y (Depth):"), 1, 0);
    build_layout->addWidget(bed_size_y_spin_, 1, 1);
    build_layout->addWidget(new QLabel("Z (Height):"), 2, 0);
    build_layout->addWidget(build_height_z_spin_, 2, 1);
    
    // Movement limits
    auto* movement_group = new QGroupBox("Movement Limits");
    auto* movement_layout = new QGridLayout(movement_group);
    
    max_feedrate_x_spin_ = new QDoubleSpinBox();
    max_feedrate_x_spin_->setRange(1, 1000);
    max_feedrate_x_spin_->setSuffix(" mm/s");
    
    max_feedrate_y_spin_ = new QDoubleSpinBox();
    max_feedrate_y_spin_->setRange(1, 1000);
    max_feedrate_y_spin_->setSuffix(" mm/s");
    
    max_feedrate_z_spin_ = new QDoubleSpinBox();
    max_feedrate_z_spin_->setRange(1, 50);
    max_feedrate_z_spin_->setSuffix(" mm/s");
    
    movement_layout->addWidget(new QLabel("Max Speed X:"), 0, 0);
    movement_layout->addWidget(max_feedrate_x_spin_, 0, 1);
    movement_layout->addWidget(new QLabel("Max Speed Y:"), 1, 0);
    movement_layout->addWidget(max_feedrate_y_spin_, 1, 1);
    movement_layout->addWidget(new QLabel("Max Speed Z:"), 2, 0);
    movement_layout->addWidget(max_feedrate_z_spin_, 2, 1);
    
    // Acceleration limits  
    auto* acceleration_group = new QGroupBox("Acceleration Limits");
    auto* accel_layout = new QGridLayout(acceleration_group);
    
    max_acceleration_x_spin_ = new QDoubleSpinBox();
    max_acceleration_x_spin_->setRange(100, 20000);
    max_acceleration_x_spin_->setSuffix(" mm/s²");
    
    max_acceleration_y_spin_ = new QDoubleSpinBox();
    max_acceleration_y_spin_->setRange(100, 20000);
    max_acceleration_y_spin_->setSuffix(" mm/s²");
    
    max_acceleration_z_spin_ = new QDoubleSpinBox();
    max_acceleration_z_spin_->setRange(10, 1000);
    max_acceleration_z_spin_->setSuffix(" mm/s²");
    
    accel_layout->addWidget(new QLabel("Max Accel X:"), 0, 0);
    accel_layout->addWidget(max_acceleration_x_spin_, 0, 1);
    accel_layout->addWidget(new QLabel("Max Accel Y:"), 1, 0);
    accel_layout->addWidget(max_acceleration_y_spin_, 1, 1);
    accel_layout->addWidget(new QLabel("Max Accel Z:"), 2, 0);
    accel_layout->addWidget(max_acceleration_z_spin_, 2, 1);
    
    auto* main_layout = new QVBoxLayout(dimensions_tab_);
    main_layout->addWidget(build_volume_group);
    main_layout->addWidget(movement_group);
    main_layout->addWidget(acceleration_group);
    main_layout->addStretch();
    
    config_tabs_->addTab(dimensions_tab_, "📐 Dimensions");
}

void PrinterConfigWidget::setupExtrudersTab() {
    extruders_tab_ = new QWidget();
    auto* layout = new QVBoxLayout(extruders_tab_);
    
    // Number of extruders
    auto* num_layout = new QHBoxLayout();
    num_layout->addWidget(new QLabel("Number of Extruders:"));
    num_extruders_spin_ = new QSpinBox();
    num_extruders_spin_->setRange(1, 8);
    num_extruders_spin_->setValue(1);
    num_layout->addWidget(num_extruders_spin_);
    num_layout->addStretch();
    
    layout->addLayout(num_layout);
    
    // Extruder configuration tabs
    extruders_tabs_ = new QTabWidget();
    layout->addWidget(extruders_tabs_);
    
    // Initialize with one extruder
    updateExtruderTabs();
    
    connect(num_extruders_spin_, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &PrinterConfigWidget::updateExtruderTabs);
    
    config_tabs_->addTab(extruders_tab_, "🔧 Extruders");
}

void PrinterConfigWidget::setupTemperaturesTab() {
    temperatures_tab_ = new QWidget();
    auto* layout = new QFormLayout(temperatures_tab_);
    
    // Hotend temperatures
    auto* hotend_group = new QGroupBox("Hotend Temperature");
    auto* hotend_layout = new QFormLayout(hotend_group);
    
    hotend_max_temp_spin_ = new QDoubleSpinBox();
    hotend_max_temp_spin_->setRange(150, 500);
    hotend_max_temp_spin_->setSuffix(" °C");
    hotend_max_temp_spin_->setValue(250);
    
    hotend_layout->addRow("Maximum Temperature:", hotend_max_temp_spin_);
    
    // Bed temperatures
    auto* bed_group = new QGroupBox("Heated Bed");
    auto* bed_layout = new QFormLayout(bed_group);
    
    heated_bed_check_ = new QCheckBox("Has Heated Bed");
    heated_bed_check_->setChecked(true);
    
    bed_max_temp_spin_ = new QDoubleSpinBox();
    bed_max_temp_spin_->setRange(30, 200);
    bed_max_temp_spin_->setSuffix(" °C");
    bed_max_temp_spin_->setValue(100);
    
    bed_layout->addRow(heated_bed_check_);
    bed_layout->addRow("Maximum Bed Temperature:", bed_max_temp_spin_);
    
    // Chamber heating
    auto* chamber_group = new QGroupBox("Chamber Heating");
    auto* chamber_layout = new QFormLayout(chamber_group);
    
    heated_chamber_check_ = new QCheckBox("Has Heated Chamber");
    
    chamber_max_temp_spin_ = new QDoubleSpinBox();
    chamber_max_temp_spin_->setRange(20, 100);
    chamber_max_temp_spin_->setSuffix(" °C");
    chamber_max_temp_spin_->setValue(60);
    chamber_max_temp_spin_->setEnabled(false);
    
    chamber_layout->addRow(heated_chamber_check_);
    chamber_layout->addRow("Maximum Chamber Temperature:", chamber_max_temp_spin_);
    
    connect(heated_chamber_check_, &QCheckBox::toggled, 
            chamber_max_temp_spin_, &QDoubleSpinBox::setEnabled);
    
    auto* main_layout = new QVBoxLayout(temperatures_tab_);
    main_layout->addWidget(hotend_group);
    main_layout->addWidget(bed_group);
    main_layout->addWidget(chamber_group);
    main_layout->addStretch();
    
    config_tabs_->addTab(temperatures_tab_, "🌡️ Temperatures");
}

void PrinterConfigWidget::setupBedLevelingTab() {
    bed_leveling_tab_ = new QWidget();
    auto* layout = new QVBoxLayout(bed_leveling_tab_);
    
    // Sensor configuration
    auto* sensor_group = new QGroupBox("Leveling Sensor");
    auto* sensor_layout = new QFormLayout(sensor_group);
    
    bed_sensor_combo_ = new QComboBox();
    bed_sensor_combo_->addItems({
        "None", "BLTouch", "Inductive", "Capacitive", "Piezo",
        "Strain Gauge", "Optical", "Microswitch", "Magnetic",
        "Nozzle Contact", "Laser", "Camera Vision"
    });
    
    auto_bed_leveling_check_ = new QCheckBox("Automatic Bed Leveling");
    
    sensor_layout->addRow("Sensor Type:", bed_sensor_combo_);
    sensor_layout->addRow(auto_bed_leveling_check_);
    
    // Probe offsets
    auto* offset_group = new QGroupBox("Probe Offsets");
    auto* offset_layout = new QGridLayout(offset_group);
    
    probe_offset_x_spin_ = new QDoubleSpinBox();
    probe_offset_x_spin_->setRange(-100, 100);
    probe_offset_x_spin_->setSuffix(" mm");
    
    probe_offset_y_spin_ = new QDoubleSpinBox();
    probe_offset_y_spin_->setRange(-100, 100);
    probe_offset_y_spin_->setSuffix(" mm");
    
    probe_offset_z_spin_ = new QDoubleSpinBox();
    probe_offset_z_spin_->setRange(-10, 10);
    probe_offset_z_spin_->setSuffix(" mm");
    probe_offset_z_spin_->setValue(-2.0);
    
    offset_layout->addWidget(new QLabel("X Offset:"), 0, 0);
    offset_layout->addWidget(probe_offset_x_spin_, 0, 1);
    offset_layout->addWidget(new QLabel("Y Offset:"), 1, 0);
    offset_layout->addWidget(probe_offset_y_spin_, 1, 1);
    offset_layout->addWidget(new QLabel("Z Offset:"), 2, 0);
    offset_layout->addWidget(probe_offset_z_spin_, 2, 1);
    
    // Mesh configuration
    auto* mesh_group = new QGroupBox("Mesh Leveling");
    auto* mesh_layout = new QGridLayout(mesh_group);
    
    mesh_points_x_spin_ = new QSpinBox();
    mesh_points_x_spin_->setRange(3, 15);
    mesh_points_x_spin_->setValue(5);
    
    mesh_points_y_spin_ = new QSpinBox();
    mesh_points_y_spin_->setRange(3, 15);
    mesh_points_y_spin_->setValue(5);
    
    bed_surface_combo_ = new QComboBox();
    bed_surface_combo_->addItems({
        "Glass", "PEI", "BuildTak", "Kapton", "Blue Tape",
        "Garolite", "Spring Steel", "Textured PEI", "Smooth PEI",
        "Carbon Fiber", "Aluminum", "Custom"
    });
    
    mesh_layout->addWidget(new QLabel("Mesh Points X:"), 0, 0);
    mesh_layout->addWidget(mesh_points_x_spin_, 0, 1);
    mesh_layout->addWidget(new QLabel("Mesh Points Y:"), 1, 0);
    mesh_layout->addWidget(mesh_points_y_spin_, 1, 1);
    mesh_layout->addWidget(new QLabel("Bed Surface:"), 2, 0);
    mesh_layout->addWidget(bed_surface_combo_, 2, 1);
    
    layout->addWidget(sensor_group);
    layout->addWidget(offset_group);
    layout->addWidget(mesh_group);
    layout->addStretch();
    
    config_tabs_->addTab(bed_leveling_tab_, "⚖️ Bed Leveling");
}

void PrinterConfigWidget::setupAdvancedTab() {
    advanced_tab_ = new QWidget();
    auto* layout = new QVBoxLayout(advanced_tab_);
    
    // Smart features
    auto* smart_group = new QGroupBox("Smart Features");
    auto* smart_layout = new QVBoxLayout(smart_group);
    
    filament_sensor_check_ = new QCheckBox("Filament Runout Sensor");
    power_recovery_check_ = new QCheckBox("Power Loss Recovery");
    input_shaping_check_ = new QCheckBox("Input Shaping (Klipper)");
    
    smart_layout->addWidget(filament_sensor_check_);
    smart_layout->addWidget(power_recovery_check_);
    smart_layout->addWidget(input_shaping_check_);
    
    // Environment
    auto* env_group = new QGroupBox("Environment");
    auto* env_layout = new QVBoxLayout(env_group);
    
    enclosure_check_ = new QCheckBox("Has Enclosure");
    chamber_lighting_check_ = new QCheckBox("Chamber Lighting");
    
    env_layout->addWidget(enclosure_check_);
    env_layout->addWidget(chamber_lighting_check_);
    
    // Multi-material system
    auto* mmu_group = new QGroupBox("Multi-Material System");
    auto* mmu_layout = new QFormLayout(mmu_group);
    
    mmu_system_combo_ = new QComboBox();
    mmu_system_combo_->addItems({
        "None", "Manual Change", "Prusa MMU2S", "Prusa MMU3",
        "ERCF v1", "ERCF v2", "Bambu AMS", "Palette 3",
        "E3D ToolChanger", "Prusa XL Changer", "Custom MMU"
    });
    
    mmu_layout->addRow("MMU System:", mmu_system_combo_);
    
    // Monitoring
    auto* monitor_group = new QGroupBox("Monitoring");
    auto* monitor_layout = new QFormLayout(monitor_group);
    
    camera_url_edit_ = new QLineEdit();
    camera_url_edit_->setPlaceholderText("http://192.168.1.100:8080/stream");
    
    monitor_layout->addRow("Camera URL:", camera_url_edit_);
    
    layout->addWidget(smart_group);
    layout->addWidget(env_group);
    layout->addWidget(mmu_group);
    layout->addWidget(monitor_group);
    layout->addStretch();
    
    config_tabs_->addTab(advanced_tab_, "⚡ Advanced");
}

void PrinterConfigWidget::setupGcodeTab() {
    gcode_tab_ = new QWidget();
    auto* layout = new QVBoxLayout(gcode_tab_);
    
    auto* gcode_tabs = new QTabWidget();
    
    // Start G-code
    start_gcode_edit_ = new QTextEdit();
    start_gcode_edit_->setMaximumHeight(150);
    start_gcode_edit_->setPlaceholderText("Enter start G-code here...\nUse variables like [first_layer_temperature]");
    gcode_tabs->addTab(start_gcode_edit_, "Start G-code");
    
    // End G-code
    end_gcode_edit_ = new QTextEdit();
    end_gcode_edit_->setMaximumHeight(150);
    end_gcode_edit_->setPlaceholderText("Enter end G-code here...");
    gcode_tabs->addTab(end_gcode_edit_, "End G-code");
    
    // Layer change G-code
    layer_change_gcode_edit_ = new QTextEdit();
    layer_change_gcode_edit_->setMaximumHeight(150);
    layer_change_gcode_edit_->setPlaceholderText("G-code executed on layer change...");
    gcode_tabs->addTab(layer_change_gcode_edit_, "Layer Change");
    
    // Tool change G-code  
    tool_change_gcode_edit_ = new QTextEdit();
    tool_change_gcode_edit_->setMaximumHeight(150);
    tool_change_gcode_edit_->setPlaceholderText("G-code for tool changes...");
    gcode_tabs->addTab(tool_change_gcode_edit_, "Tool Change");
    
    layout->addWidget(gcode_tabs);
    
    config_tabs_->addTab(gcode_tab_, "📝 G-code");
}

void PrinterConfigWidget::setupValidationPanel() {
    validation_panel_ = new QWidget();
    auto* layout = new QVBoxLayout(validation_panel_);
    validation_panel_->setMaximumWidth(300);
    
    auto* header = createSectionHeader("Validation & Preview");
    layout->addWidget(header);
    
    // Validation status
    validation_status_ = new QLabel("✅ Profile Valid");
    validation_status_->setStyleSheet("color: green; font-weight: bold;");
    layout->addWidget(validation_status_);
    
    // Capabilities preview
    auto* cap_label = new QLabel("Printer Capabilities:");
    cap_label->setStyleSheet("font-weight: bold;");
    layout->addWidget(cap_label);
    
    capabilities_list_ = new QListWidget();
    capabilities_list_->setMaximumHeight(200);
    layout->addWidget(capabilities_list_);
    
    // Action buttons
    validate_profile_btn_ = new QPushButton("🔍 Validate Profile");
    test_connection_btn_ = new QPushButton("🔌 Test Connection");
    
    layout->addWidget(validate_profile_btn_);
    layout->addWidget(test_connection_btn_);
    layout->addStretch();
    
    connect(validate_profile_btn_, &QPushButton::clicked, this, &PrinterConfigWidget::onValidateProfileClicked);
    connect(test_connection_btn_, &QPushButton::clicked, this, &PrinterConfigWidget::onTestConnectionClicked);
}

void PrinterConfigWidget::populateProfilesList() {
    profiles_list_->clear();
    
    auto profile_names = profile_manager_->getProfileNames();
    for (const auto& name : profile_names) {
        auto* profile = profile_manager_->getProfile(name);
        if (profile) {
            QString display_text = QString::fromStdString(profile->name);
            if (!profile->manufacturer.empty()) {
                display_text += QString(" (%1)").arg(QString::fromStdString(profile->manufacturer));
            }
            profiles_list_->addItem(display_text);
        }
    }
}

void PrinterConfigWidget::onProfileSelectionChanged() {
    int current_row = profiles_list_->currentRow();
    if (current_row >= 0) {
        auto profile_names = profile_manager_->getProfileNames();
        if (current_row < static_cast<int>(profile_names.size())) {
            current_profile_ = profile_manager_->getProfile(profile_names[current_row]);
            loadProfile(current_profile_);
            updateCapabilitiesPreview();
            emit profileChanged(profile_names[current_row]);
        }
    }
}

void PrinterConfigWidget::loadProfile(printer::PrinterProfile* profile) {
    if (!profile) return;
    
    disconnectConfigSignals();
    
    // Basic info
    printer_name_edit_->setText(QString::fromStdString(profile->name));
    manufacturer_edit_->setText(QString::fromStdString(profile->manufacturer));
    model_edit_->setText(QString::fromStdString(profile->model));
    notes_edit_->setPlainText(QString::fromStdString(profile->notes));
    
    kinematics_combo_->setCurrentIndex(static_cast<int>(profile->kinematics));
    firmware_combo_->setCurrentIndex(static_cast<int>(profile->firmware));
    
    // Dimensions
    bed_size_x_spin_->setValue(profile->dimensions.bed_size_x);
    bed_size_y_spin_->setValue(profile->dimensions.bed_size_y);
    build_height_z_spin_->setValue(profile->dimensions.build_height_z);
    max_feedrate_x_spin_->setValue(profile->dimensions.max_feedrate_x);
    max_feedrate_y_spin_->setValue(profile->dimensions.max_feedrate_y);
    max_feedrate_z_spin_->setValue(profile->dimensions.max_feedrate_z);
    max_acceleration_x_spin_->setValue(profile->dimensions.max_acceleration_x);
    max_acceleration_y_spin_->setValue(profile->dimensions.max_acceleration_y);
    max_acceleration_z_spin_->setValue(profile->dimensions.max_acceleration_z);
    
    // Temperatures
    hotend_max_temp_spin_->setValue(profile->temperatures.hotend_max_temp);
    bed_max_temp_spin_->setValue(profile->temperatures.bed_max_temp);
    heated_bed_check_->setChecked(profile->temperatures.has_heated_bed);
    heated_chamber_check_->setChecked(profile->temperatures.has_heated_chamber);
    chamber_max_temp_spin_->setValue(profile->temperatures.chamber_max_temp);
    
    // Bed leveling
    bed_sensor_combo_->setCurrentIndex(static_cast<int>(profile->bed_leveling.sensor_type));
    auto_bed_leveling_check_->setChecked(profile->bed_leveling.auto_bed_leveling);
    mesh_points_x_spin_->setValue(profile->bed_leveling.mesh_points_x);
    mesh_points_y_spin_->setValue(profile->bed_leveling.mesh_points_y);
    probe_offset_x_spin_->setValue(profile->bed_leveling.probe_offset_x);
    probe_offset_y_spin_->setValue(profile->bed_leveling.probe_offset_y);
    probe_offset_z_spin_->setValue(profile->bed_leveling.probe_offset_z);
    bed_surface_combo_->setCurrentIndex(static_cast<int>(profile->bed_leveling.bed_surface));
    
    // Advanced features
    filament_sensor_check_->setChecked(profile->advanced_features.filament_runout_sensor);
    power_recovery_check_->setChecked(profile->advanced_features.power_loss_recovery);
    enclosure_check_->setChecked(profile->advanced_features.has_enclosure);
    chamber_lighting_check_->setChecked(profile->advanced_features.chamber_lighting);
    input_shaping_check_->setChecked(profile->advanced_features.input_shaping);
    mmu_system_combo_->setCurrentIndex(static_cast<int>(profile->mmu_system));
    camera_url_edit_->setText(QString::fromStdString(profile->advanced_features.camera_url));
    
    // G-code
    start_gcode_edit_->setPlainText(QString::fromStdString(profile->start_gcode));
    end_gcode_edit_->setPlainText(QString::fromStdString(profile->end_gcode));
    layer_change_gcode_edit_->setPlainText(QString::fromStdString(profile->layer_change_gcode));
    tool_change_gcode_edit_->setPlainText(QString::fromStdString(profile->tool_change_gcode));
    
    // Extruders
    num_extruders_spin_->setValue(static_cast<int>(profile->extruders.size()));
    updateExtruderTabs();
    
    connectConfigSignals();
}

void PrinterConfigWidget::updateCapabilitiesPreview() {
    capabilities_list_->clear();
    
    if (!current_profile_) return;
    
    auto capabilities = printer::PrinterCapabilityAnalyzer::getSupportedFeatures(*current_profile_);
    
    for (const auto& capability : capabilities) {
        QString display_name = QString::fromStdString(capability);
        display_name.replace("_", " ");
        display_name = display_name.split(" ").join(" ");
        // Capitalize first letter of each word
        QStringList words = display_name.split(" ");
        for (QString& word : words) {
            if (!word.isEmpty()) {
                word[0] = word[0].toUpper();
            }
        }
        capabilities_list_->addItem("✓ " + words.join(" "));
    }
}

void PrinterConfigWidget::updateExtruderTabs() {
    // Clear existing tabs
    extruders_tabs_->clear();
    extruder_config_widgets_.clear();
    
    int num_extruders = num_extruders_spin_->value();
    for (int i = 0; i < num_extruders; ++i) {
        createExtruderConfigWidget(i);
    }
}

void PrinterConfigWidget::createExtruderConfigWidget(int extruder_index) {
    auto* extruder_widget = new ExtruderConfigWidget(extruder_index);
    
    if (current_profile_ && extruder_index < static_cast<int>(current_profile_->extruders.size())) {
        extruder_widget->setExtruderConfig(current_profile_->extruders[extruder_index]);
    }
    
    connect(extruder_widget, &ExtruderConfigWidget::configChanged,
            this, &PrinterConfigWidget::onExtrudersChanged);
    
    extruder_config_widgets_.push_back(extruder_widget);
    extruders_tabs_->addTab(extruder_widget, QString("Extruder %1").arg(extruder_index + 1));
}

QWidget* PrinterConfigWidget::createSectionHeader(const QString& title) {
    auto* header = new QLabel(title);
    header->setStyleSheet("font-size: 14px; font-weight: bold; color: #4a9eff; margin: 5px;");
    return header;
}

void PrinterConfigWidget::connectConfigSignals() {
    // Connect all configuration change signals
    // This would connect all the spinboxes, checkboxes, etc. to onConfigChanged slots
}

void PrinterConfigWidget::disconnectConfigSignals() {
    // Temporarily disconnect signals while loading profile
}

void PrinterConfigWidget::onValidateProfileClicked() {
    validateCurrentProfile();
}

void PrinterConfigWidget::validateCurrentProfile() {
    if (!current_profile_) {
        validation_status_->setText("❌ No profile selected");
        validation_status_->setStyleSheet("color: red; font-weight: bold;");
        return;
    }
    
    auto errors = profile_manager_->validateProfile(*current_profile_);
    updateValidationStatus(errors);
}

void PrinterConfigWidget::updateValidationStatus(const std::vector<std::string>& errors) {
    if (errors.empty()) {
        validation_status_->setText("✅ Profile Valid");
        validation_status_->setStyleSheet("color: green; font-weight: bold;");
        emit configurationValid(true);
    } else {
        validation_status_->setText(QString("❌ %1 Errors").arg(errors.size()));
        validation_status_->setStyleSheet("color: red; font-weight: bold;");
        
        // Show first error as tooltip
        if (!errors.empty()) {
            validation_status_->setToolTip(QString::fromStdString(errors[0]));
        }
        
        emit configurationValid(false);
    }
}

void PrinterConfigWidget::applyDarkTheme() {
    setStyleSheet(R"(
        QWidget {
            background-color: #2d2d2d;
            color: #ffffff;
        }
        QGroupBox {
            font-weight: bold;
            border: 2px solid #555555;
            border-radius: 5px;
            margin-top: 1ex;
            padding-top: 10px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 10px;
            padding: 0 5px 0 5px;
        }
        QPushButton {
            background-color: #404040;
            border: 1px solid #555555;
            border-radius: 4px;
            padding: 6px 12px;
        }
        QPushButton:hover {
            background-color: #4a9eff;
        }
        QComboBox, QSpinBox, QDoubleSpinBox, QLineEdit {
            background-color: #404040;
            border: 1px solid #555555;
            border-radius: 3px;
            padding: 4px;
        }
        QTextEdit {
            background-color: #404040;
            border: 1px solid #555555;
            border-radius: 3px;
        }
        QListWidget {
            background-color: #404040;
            border: 1px solid #555555;
            border-radius: 3px;
        }
        QTabWidget::pane {
            border: 1px solid #555555;
        }
        QTabBar::tab {
            background-color: #404040;
            border: 1px solid #555555;
            padding: 6px 12px;
        }
        QTabBar::tab:selected {
            background-color: #4a9eff;
        }
    )");
}

// Stub implementations for remaining slots
void PrinterConfigWidget::onNewProfileClicked() {
    showNewProfileWizard();
}

void PrinterConfigWidget::showNewProfileWizard() {
    auto* wizard = new NewPrinterWizard(this);
    wizard->show();
}

void PrinterConfigWidget::onDuplicateProfileClicked() {
    // Implementation for duplicating profiles
}

void PrinterConfigWidget::onDeleteProfileClicked() {
    // Implementation for deleting profiles
}

void PrinterConfigWidget::onImportProfileClicked() {
    showProfileImportDialog();
}

void PrinterConfigWidget::showProfileImportDialog() {
    QString fileName = QFileDialog::getOpenFileName(this, "Import Printer Profile", "", "JSON Files (*.json)");
    if (!fileName.isEmpty()) {
        profile_manager_->importProfile(fileName.toStdString());
        populateProfilesList();
    }
}

void PrinterConfigWidget::onExportProfileClicked() {
    showProfileExportDialog();
}

void PrinterConfigWidget::showProfileExportDialog() {
    if (!current_profile_) return;
    
    QString fileName = QFileDialog::getSaveFileName(this, "Export Printer Profile", 
                                                   QString::fromStdString(current_profile_->name) + ".json",
                                                   "JSON Files (*.json)");
    if (!fileName.isEmpty()) {
        profile_manager_->exportProfile(current_profile_->name, fileName.toStdString());
    }
}

void PrinterConfigWidget::onTestConnectionClicked() {
    if (!current_profile_) return;
    
    auto* tester = new PrinterConnectionTester(*current_profile_, this);
    tester->show();
    tester->testConnection();
}

// Implement configuration change handlers
void PrinterConfigWidget::onBasicConfigChanged() { saveCurrentProfile(); }
void PrinterConfigWidget::onDimensionsChanged() { saveCurrentProfile(); }
void PrinterConfigWidget::onExtrudersChanged() { saveCurrentProfile(); }
void PrinterConfigWidget::onTemperaturesChanged() { saveCurrentProfile(); }
void PrinterConfigWidget::onBedLevelingChanged() { saveCurrentProfile(); }
void PrinterConfigWidget::onAdvancedFeaturesChanged() { saveCurrentProfile(); }
void PrinterConfigWidget::onGcodeChanged() { saveCurrentProfile(); }

void PrinterConfigWidget::saveCurrentProfile() {
    if (!current_profile_) return;
    
    // Save current configuration back to profile
    // This would update the profile object with current UI values
    
    emit profileModified();
    validateCurrentProfile();
    updateCapabilitiesPreview();
}

printer::PrinterProfile* PrinterConfigWidget::getCurrentProfile() const {
    return current_profile_;
}

void PrinterConfigWidget::setCurrentProfile(const std::string& profile_name) {
    profile_manager_->setActiveProfile(profile_name);
    
    // Find and select in list
    auto profile_names = profile_manager_->getProfileNames();
    for (size_t i = 0; i < profile_names.size(); ++i) {
        if (profile_names[i] == profile_name) {
            profiles_list_->setCurrentRow(static_cast<int>(i));
            break;
        }
    }
}

} // namespace gui  
} // namespace mako

#include "printer_config_widget.moc"