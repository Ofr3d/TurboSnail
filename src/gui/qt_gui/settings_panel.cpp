#include "settings_panel.h"
#include <QtWidgets/QLineEdit>

namespace mako {
namespace gui {

SettingsPanel::SettingsPanel(QWidget* parent)
    : QWidget(parent)
{
    setupUI();
    connectSignals();
    resetToDefaults();
}

void SettingsPanel::setupUI() {
    auto* main_layout = new QVBoxLayout(this);
    
    // Preset controls at top
    auto* preset_layout = new QHBoxLayout();
    preset_layout->addWidget(new QLabel("Preset:"));
    preset_combo_ = new QComboBox();
    preset_combo_->addItems({"Default", "High Quality", "Fast Print", "PETG", "ABS"});
    preset_layout->addWidget(preset_combo_);
    
    save_preset_btn_ = new QPushButton("Save");
    delete_preset_btn_ = new QPushButton("Delete");
    import_btn_ = new QPushButton("Import");
    export_btn_ = new QPushButton("Export");
    reset_btn_ = new QPushButton("Reset");
    
    preset_layout->addWidget(save_preset_btn_);
    preset_layout->addWidget(delete_preset_btn_);
    preset_layout->addWidget(import_btn_);
    preset_layout->addWidget(export_btn_);
    preset_layout->addWidget(reset_btn_);
    preset_layout->addStretch();
    
    main_layout->addLayout(preset_layout);
    
    // Main settings tabs
    tab_widget_ = new QTabWidget();
    setupPrintSettings();
    setupMaterialSettings();
    setupAdvancedSettings();
    setupAISettings();
    
    main_layout->addWidget(tab_widget_);
}

void SettingsPanel::setupPrintSettings() {
    print_tab_ = new QWidget();
    auto* layout = new QVBoxLayout(print_tab_);
    
    // Layer settings
    layer_group_ = new QGroupBox("Layer & Perimeter");
    auto* layer_layout = new QGridLayout(layer_group_);
    
    layer_layout->addWidget(new QLabel("Layer Height (mm):"), 0, 0);
    layer_height_ = new QDoubleSpinBox();
    layer_height_->setRange(0.05, 0.5);
    layer_height_->setSingleStep(0.05);
    layer_height_->setValue(0.2);
    layer_layout->addWidget(layer_height_, 0, 1);
    
    layer_layout->addWidget(new QLabel("First Layer Height (mm):"), 1, 0);
    first_layer_height_ = new QDoubleSpinBox();
    first_layer_height_->setRange(0.1, 1.0);
    first_layer_height_->setSingleStep(0.05);
    first_layer_height_->setValue(0.3);
    layer_layout->addWidget(first_layer_height_, 1, 1);
    
    layer_layout->addWidget(new QLabel("Perimeters:"), 2, 0);
    perimeters_ = new QSpinBox();
    perimeters_->setRange(1, 10);
    perimeters_->setValue(3);
    layer_layout->addWidget(perimeters_, 2, 1);
    
    layer_layout->addWidget(new QLabel("Nozzle Diameter (mm):"), 3, 0);
    nozzle_diameter_ = new QDoubleSpinBox();
    nozzle_diameter_->setRange(0.2, 2.0);
    nozzle_diameter_->setSingleStep(0.1);
    nozzle_diameter_->setValue(0.4);
    layer_layout->addWidget(nozzle_diameter_, 3, 1);
    
    layout->addWidget(layer_group_);
    
    // Infill settings
    infill_group_ = new QGroupBox("Infill");
    auto* infill_layout = new QGridLayout(infill_group_);
    
    infill_layout->addWidget(new QLabel("Density:"), 0, 0);
    infill_density_ = new QSlider(Qt::Horizontal);
    infill_density_->setRange(0, 100);
    infill_density_->setValue(20);
    infill_layout->addWidget(infill_density_, 0, 1);
    
    infill_percentage_ = new QLabel("20%");
    infill_layout->addWidget(infill_percentage_, 0, 2);
    
    infill_layout->addWidget(new QLabel("Pattern:"), 1, 0);
    infill_pattern_ = new QComboBox();
    infill_pattern_->addItems({"Grid", "Lines", "Triangular", "Stars", "Cubic", "Gyroid", "Honeycomb"});
    infill_layout->addWidget(infill_pattern_, 1, 1, 1, 2);
    
    layout->addWidget(infill_group_);
    
    // Speed settings
    speed_group_ = new QGroupBox("Speed (mm/s)");
    auto* speed_layout = new QGridLayout(speed_group_);
    
    speed_layout->addWidget(new QLabel("Print Speed:"), 0, 0);
    print_speed_ = new QSpinBox();
    print_speed_->setRange(10, 300);
    print_speed_->setValue(60);
    speed_layout->addWidget(print_speed_, 0, 1);
    
    speed_layout->addWidget(new QLabel("First Layer Speed:"), 1, 0);
    first_layer_speed_ = new QSpinBox();
    first_layer_speed_->setRange(5, 100);
    first_layer_speed_->setValue(30);
    speed_layout->addWidget(first_layer_speed_, 1, 1);
    
    speed_layout->addWidget(new QLabel("Perimeter Speed:"), 2, 0);
    perimeter_speed_ = new QSpinBox();
    perimeter_speed_->setRange(10, 200);
    perimeter_speed_->setValue(45);
    speed_layout->addWidget(perimeter_speed_, 2, 1);
    
    speed_layout->addWidget(new QLabel("Infill Speed:"), 3, 0);
    infill_speed_ = new QSpinBox();
    infill_speed_->setRange(20, 300);
    infill_speed_->setValue(80);
    speed_layout->addWidget(infill_speed_, 3, 1);
    
    speed_layout->addWidget(new QLabel("Travel Speed:"), 4, 0);
    travel_speed_ = new QSpinBox();
    travel_speed_->setRange(50, 500);
    travel_speed_->setValue(150);
    speed_layout->addWidget(travel_speed_, 4, 1);
    
    layout->addWidget(speed_group_);
    
    // Support settings
    support_group_ = new QGroupBox("Support Material");
    auto* support_layout = new QGridLayout(support_group_);
    
    enable_supports_ = new QCheckBox("Generate Support Material");
    support_layout->addWidget(enable_supports_, 0, 0, 1, 2);
    
    support_layout->addWidget(new QLabel("Support Type:"), 1, 0);
    support_type_ = new QComboBox();
    support_type_->addItems({"Touching Buildplate", "Everywhere", "For Support Enforcers Only"});
    support_layout->addWidget(support_type_, 1, 1);
    
    support_layout->addWidget(new QLabel("Overhang Threshold:"), 2, 0);
    support_angle_ = new QDoubleSpinBox();
    support_angle_->setRange(0, 90);
    support_angle_->setValue(45);
    support_angle_->setSuffix("°");
    support_layout->addWidget(support_angle_, 2, 1);
    
    support_layout->addWidget(new QLabel("Support Density:"), 3, 0);
    support_density_ = new QDoubleSpinBox();
    support_density_->setRange(5, 50);
    support_density_->setValue(15);
    support_density_->setSuffix("%");
    support_layout->addWidget(support_density_, 3, 1);
    
    layout->addWidget(support_group_);
    
    layout->addStretch();
    tab_widget_->addTab(print_tab_, "Print Settings");
}

void SettingsPanel::setupMaterialSettings() {
    material_tab_ = new QWidget();
    auto* layout = new QVBoxLayout(material_tab_);
    
    // Temperature settings
    temperature_group_ = new QGroupBox("Temperature (°C)");
    auto* temp_layout = new QGridLayout(temperature_group_);
    
    temp_layout->addWidget(new QLabel("Nozzle Temperature:"), 0, 0);
    nozzle_temp_ = new QSpinBox();
    nozzle_temp_->setRange(160, 300);
    nozzle_temp_->setValue(210);
    temp_layout->addWidget(nozzle_temp_, 0, 1);
    
    temp_layout->addWidget(new QLabel("Bed Temperature:"), 1, 0);
    bed_temp_ = new QSpinBox();
    bed_temp_->setRange(0, 120);
    bed_temp_->setValue(60);
    temp_layout->addWidget(bed_temp_, 1, 1);
    
    temp_layout->addWidget(new QLabel("First Layer Nozzle:"), 2, 0);
    first_layer_nozzle_temp_ = new QSpinBox();
    first_layer_nozzle_temp_->setRange(160, 300);
    first_layer_nozzle_temp_->setValue(215);
    temp_layout->addWidget(first_layer_nozzle_temp_, 2, 1);
    
    temp_layout->addWidget(new QLabel("First Layer Bed:"), 3, 0);
    first_layer_bed_temp_ = new QSpinBox();
    first_layer_bed_temp_->setRange(0, 120);
    first_layer_bed_temp_->setValue(65);
    temp_layout->addWidget(first_layer_bed_temp_, 3, 1);
    
    layout->addWidget(temperature_group_);
    
    // Extrusion settings
    extrusion_group_ = new QGroupBox("Extrusion");
    auto* ext_layout = new QGridLayout(extrusion_group_);
    
    ext_layout->addWidget(new QLabel("Extrusion Multiplier:"), 0, 0);
    extrusion_multiplier_ = new QDoubleSpinBox();
    extrusion_multiplier_->setRange(0.5, 2.0);
    extrusion_multiplier_->setSingleStep(0.05);
    extrusion_multiplier_->setValue(1.0);
    ext_layout->addWidget(extrusion_multiplier_, 0, 1);
    
    ext_layout->addWidget(new QLabel("First Layer Multiplier:"), 1, 0);
    first_layer_multiplier_ = new QDoubleSpinBox();
    first_layer_multiplier_->setRange(0.5, 2.0);
    first_layer_multiplier_->setSingleStep(0.05);
    first_layer_multiplier_->setValue(1.1);
    ext_layout->addWidget(first_layer_multiplier_, 1, 1);
    
    ext_layout->addWidget(new QLabel("Retraction Length (mm):"), 2, 0);
    retraction_length_ = new QDoubleSpinBox();
    retraction_length_->setRange(0, 10);
    retraction_length_->setSingleStep(0.1);
    retraction_length_->setValue(2.0);
    ext_layout->addWidget(retraction_length_, 2, 1);
    
    ext_layout->addWidget(new QLabel("Retraction Speed (mm/s):"), 3, 0);
    retraction_speed_ = new QDoubleSpinBox();
    retraction_speed_->setRange(10, 100);
    retraction_speed_->setValue(40);
    ext_layout->addWidget(retraction_speed_, 3, 1);
    
    layout->addWidget(extrusion_group_);
    
    layout->addStretch();
    tab_widget_->addTab(material_tab_, "Material");
}

void SettingsPanel::setupAdvancedSettings() {
    advanced_tab_ = new QWidget();
    auto* layout = new QVBoxLayout(advanced_tab_);
    
    // Geometry settings
    geometry_group_ = new QGroupBox("Geometry");
    auto* geo_layout = new QGridLayout(geometry_group_);
    
    geo_layout->addWidget(new QLabel("XY Size Compensation (mm):"), 0, 0);
    xy_size_compensation_ = new QDoubleSpinBox();
    xy_size_compensation_->setRange(-2.0, 2.0);
    xy_size_compensation_->setSingleStep(0.01);
    xy_size_compensation_->setValue(0.0);
    geo_layout->addWidget(xy_size_compensation_, 0, 1);
    
    geo_layout->addWidget(new QLabel("Elephant Foot Compensation (mm):"), 1, 0);
    elephant_foot_compensation_ = new QDoubleSpinBox();
    elephant_foot_compensation_->setRange(0.0, 2.0);
    elephant_foot_compensation_->setSingleStep(0.01);
    elephant_foot_compensation_->setValue(0.2);
    geo_layout->addWidget(elephant_foot_compensation_, 1, 1);
    
    geo_layout->addWidget(new QLabel("Resolution (mm):"), 2, 0);
    resolution_ = new QSpinBox();
    resolution_->setRange(1, 100);
    resolution_->setValue(12);
    resolution_->setSuffix(" μm");
    geo_layout->addWidget(resolution_, 2, 1);
    
    layout->addWidget(geometry_group_);
    
    // Output settings
    output_group_ = new QGroupBox("G-code Output");
    auto* out_layout = new QGridLayout(output_group_);
    
    out_layout->addWidget(new QLabel("G-code Flavor:"), 0, 0);
    gcode_flavor_ = new QComboBox();
    gcode_flavor_->addItems({"Marlin", "RepRap", "Klipper", "RepetierHost", "Makerware"});
    out_layout->addWidget(gcode_flavor_, 0, 1);
    
    verbose_gcode_ = new QCheckBox("Verbose G-code");
    out_layout->addWidget(verbose_gcode_, 1, 0, 1, 2);
    
    out_layout->addWidget(new QLabel("Start G-code:"), 2, 0);
    custom_gcode_start_ = new QLineEdit();
    custom_gcode_start_->setPlaceholderText("Custom start commands...");
    out_layout->addWidget(custom_gcode_start_, 2, 1);
    
    out_layout->addWidget(new QLabel("End G-code:"), 3, 0);
    custom_gcode_end_ = new QLineEdit();
    custom_gcode_end_->setPlaceholderText("Custom end commands...");
    out_layout->addWidget(custom_gcode_end_, 3, 1);
    
    layout->addWidget(output_group_);
    
    layout->addStretch();
    tab_widget_->addTab(advanced_tab_, "Advanced");
}

void SettingsPanel::setupAISettings() {
    ai_tab_ = new QWidget();
    auto* layout = new QVBoxLayout(ai_tab_);
    
    // AI Optimization settings
    ai_optimization_group_ = new QGroupBox("AI Optimization");
    auto* ai_layout = new QGridLayout(ai_optimization_group_);
    
    enable_ai_ = new QCheckBox("Enable AI Optimization");
    enable_ai_->setChecked(true);
    ai_layout->addWidget(enable_ai_, 0, 0, 1, 2);
    
    ai_layout->addWidget(new QLabel("AI Mode:"), 1, 0);
    ai_mode_ = new QComboBox();
    ai_mode_->addItems({"Balanced", "Speed Priority", "Quality Priority", "Strength Priority"});
    ai_layout->addWidget(ai_mode_, 1, 1);
    
    ai_layout->addWidget(new QLabel("Optimization Level:"), 2, 0);
    optimization_level_ = new QSlider(Qt::Horizontal);
    optimization_level_->setRange(1, 5);
    optimization_level_->setValue(3);
    ai_layout->addWidget(optimization_level_, 2, 1);
    
    optimization_label_ = new QLabel("Medium");
    ai_layout->addWidget(optimization_label_, 2, 2);
    
    auto_orientation_ = new QCheckBox("Auto Model Orientation");
    auto_orientation_->setChecked(true);
    ai_layout->addWidget(auto_orientation_, 3, 0, 1, 2);
    
    smart_supports_ = new QCheckBox("Smart Support Placement");
    smart_supports_->setChecked(true);
    ai_layout->addWidget(smart_supports_, 4, 0, 1, 2);
    
    adaptive_layers_ = new QCheckBox("Adaptive Layer Heights");
    adaptive_layers_->setChecked(false);
    ai_layout->addWidget(adaptive_layers_, 5, 0, 1, 2);
    
    layout->addWidget(ai_optimization_group_);
    
    layout->addStretch();
    tab_widget_->addTab(ai_tab_, "AI Features");
}

void SettingsPanel::connectSignals() {
    // Infill density slider
    connect(infill_density_, &QSlider::valueChanged, [this](int value) {
        infill_percentage_->setText(QString("%1%").arg(value));
        emit settingsChanged();
    });
    
    // Optimization level slider
    connect(optimization_level_, &QSlider::valueChanged, [this](int value) {
        QStringList levels = {"Minimal", "Light", "Medium", "High", "Maximum"};
        optimization_label_->setText(levels[value - 1]);
        emit settingsChanged();
    });
    
    // All spinboxes and controls
    connect(layer_height_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &SettingsPanel::settingsChanged);
    connect(first_layer_height_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &SettingsPanel::settingsChanged);
    connect(perimeters_, QOverload<int>::of(&QSpinBox::valueChanged), this, &SettingsPanel::settingsChanged);
    connect(nozzle_diameter_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &SettingsPanel::settingsChanged);
    
    // Preset controls
    connect(preset_combo_, QOverload<const QString&>::of(&QComboBox::currentTextChanged), this, &SettingsPanel::loadPreset);
    connect(save_preset_btn_, &QPushButton::clicked, this, &SettingsPanel::saveCurrentSettings);
    connect(reset_btn_, &QPushButton::clicked, this, &SettingsPanel::resetToDefaults);
    connect(import_btn_, &QPushButton::clicked, this, &SettingsPanel::importSettings);
    connect(export_btn_, &QPushButton::clicked, this, &SettingsPanel::exportSettings);
}

void SettingsPanel::loadPreset(const QString& preset_name) {
    if (preset_name == "High Quality") {
        layer_height_->setValue(0.1);
        perimeters_->setValue(4);
        infill_density_->setValue(30);
        print_speed_->setValue(45);
    } else if (preset_name == "Fast Print") {
        layer_height_->setValue(0.3);
        perimeters_->setValue(2);
        infill_density_->setValue(15);
        print_speed_->setValue(80);
    } else {
        resetToDefaults();
    }
    emit presetChanged(preset_name);
}

void SettingsPanel::resetToDefaults() {
    layer_height_->setValue(0.2);
    first_layer_height_->setValue(0.3);
    perimeters_->setValue(3);
    nozzle_diameter_->setValue(0.4);
    infill_density_->setValue(20);
    infill_percentage_->setText("20%");
    print_speed_->setValue(60);
    first_layer_speed_->setValue(30);
    nozzle_temp_->setValue(210);
    bed_temp_->setValue(60);
    optimization_level_->setValue(3);
    optimization_label_->setText("Medium");
    emit settingsChanged();
}

void SettingsPanel::saveCurrentSettings() {
    // Implementation for saving current settings as preset
}

void SettingsPanel::importSettings() {
    // Implementation for importing settings from file
}

void SettingsPanel::exportSettings() {
    // Implementation for exporting settings to file
}

} // namespace gui
} // namespace mako

#include "settings_panel.moc"