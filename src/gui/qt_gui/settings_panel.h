#pragma once

#include <QtWidgets/QWidget>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QSlider>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QCheckBox>
#include <QtCore/QString>

namespace mako {
namespace gui {

class SettingsPanel : public QWidget {
    Q_OBJECT

public:
    explicit SettingsPanel(QWidget* parent = nullptr);
    
public slots:
    void loadPreset(const QString& preset_name);
    void saveCurrentSettings();
    void resetToDefaults();
    void importSettings();
    void exportSettings();
    
signals:
    void settingsChanged();
    void presetChanged(const QString& name);
    
private:
    void setupUI();
    void setupPrintSettings();
    void setupMaterialSettings();
    void setupAdvancedSettings();
    void setupAISettings();
    void connectSignals();
    void updateUI();
    
    // Main tabs
    QTabWidget* tab_widget_;
    QWidget* print_tab_;
    QWidget* material_tab_;
    QWidget* advanced_tab_;
    QWidget* ai_tab_;
    
    // Print Settings
    QGroupBox* layer_group_;
    QDoubleSpinBox* layer_height_;
    QDoubleSpinBox* first_layer_height_;
    QSpinBox* perimeters_;
    QDoubleSpinBox* nozzle_diameter_;
    
    QGroupBox* infill_group_;
    QSlider* infill_density_;
    QLabel* infill_percentage_;
    QComboBox* infill_pattern_;
    
    QGroupBox* speed_group_;
    QSpinBox* print_speed_;
    QSpinBox* first_layer_speed_;
    QSpinBox* perimeter_speed_;
    QSpinBox* infill_speed_;
    QSpinBox* travel_speed_;
    
    QGroupBox* support_group_;
    QCheckBox* enable_supports_;
    QComboBox* support_type_;
    QDoubleSpinBox* support_angle_;
    QDoubleSpinBox* support_density_;
    
    // Material Settings
    QGroupBox* temperature_group_;
    QSpinBox* nozzle_temp_;
    QSpinBox* bed_temp_;
    QSpinBox* first_layer_nozzle_temp_;
    QSpinBox* first_layer_bed_temp_;
    
    QGroupBox* extrusion_group_;
    QDoubleSpinBox* extrusion_multiplier_;
    QDoubleSpinBox* first_layer_multiplier_;
    QDoubleSpinBox* retraction_length_;
    QDoubleSpinBox* retraction_speed_;
    
    // Advanced Settings
    QGroupBox* geometry_group_;
    QDoubleSpinBox* xy_size_compensation_;
    QDoubleSpinBox* elephant_foot_compensation_;
    QSpinBox* resolution_;
    
    QGroupBox* output_group_;
    QComboBox* gcode_flavor_;
    QCheckBox* verbose_gcode_;
    QLineEdit* custom_gcode_start_;
    QLineEdit* custom_gcode_end_;
    
    // AI Settings
    QGroupBox* ai_optimization_group_;
    QCheckBox* enable_ai_;
    QComboBox* ai_mode_;
    QSlider* optimization_level_;
    QLabel* optimization_label_;
    QCheckBox* auto_orientation_;
    QCheckBox* smart_supports_;
    QCheckBox* adaptive_layers_;
    
    // Preset controls
    QComboBox* preset_combo_;
    QPushButton* save_preset_btn_;
    QPushButton* delete_preset_btn_;
    QPushButton* import_btn_;
    QPushButton* export_btn_;
    QPushButton* reset_btn_;
};

} // namespace gui
} // namespace mako