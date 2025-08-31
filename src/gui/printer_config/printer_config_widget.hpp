#pragma once

#include "../../printer/printer_profiles.hpp"
#include <QtWidgets/QWidget>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QLabel>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QSplitter>
#include <memory>

namespace mako {
namespace gui {

/**
 * @brief Comprehensive printer configuration and management widget
 * 
 * Features:
 * - Visual printer profile selection
 * - Complete printer specification editing  
 * - Real-time validation and capability analysis
 * - Import/export printer profiles
 * - Wizard for creating new profiles
 * - Live preview of printer capabilities
 */
class PrinterConfigWidget : public QWidget {
    Q_OBJECT
    
private:
    std::unique_ptr<printer::PrinterProfileManager> profile_manager_;
    printer::PrinterProfile* current_profile_ = nullptr;
    
    // Main layout
    QSplitter* main_splitter_;
    
    // Left panel - Profile selection
    QWidget* profiles_panel_;
    QVBoxLayout* profiles_layout_;
    QListWidget* profiles_list_;
    QPushButton* new_profile_btn_;
    QPushButton* duplicate_profile_btn_;
    QPushButton* delete_profile_btn_;
    QPushButton* import_profile_btn_;
    QPushButton* export_profile_btn_;
    
    // Right panel - Configuration
    QWidget* config_panel_;
    QVBoxLayout* config_layout_;
    QTabWidget* config_tabs_;
    
    // Configuration tabs
    QWidget* basic_tab_;
    QWidget* dimensions_tab_;
    QWidget* extruders_tab_;
    QWidget* temperatures_tab_;
    QWidget* bed_leveling_tab_;
    QWidget* advanced_tab_;
    QWidget* gcode_tab_;
    
    // Basic configuration controls
    QLineEdit* printer_name_edit_;
    QLineEdit* manufacturer_edit_;
    QLineEdit* model_edit_;
    QTextEdit* notes_edit_;
    QComboBox* kinematics_combo_;
    QComboBox* firmware_combo_;
    
    // Dimensions controls
    QDoubleSpinBox* bed_size_x_spin_;
    QDoubleSpinBox* bed_size_y_spin_;
    QDoubleSpinBox* build_height_z_spin_;
    QDoubleSpinBox* max_feedrate_x_spin_;
    QDoubleSpinBox* max_feedrate_y_spin_;
    QDoubleSpinBox* max_feedrate_z_spin_;
    QDoubleSpinBox* max_acceleration_x_spin_;
    QDoubleSpinBox* max_acceleration_y_spin_;
    QDoubleSpinBox* max_acceleration_z_spin_;
    
    // Extruder configuration
    QSpinBox* num_extruders_spin_;
    QTabWidget* extruders_tabs_;
    std::vector<QWidget*> extruder_config_widgets_;
    
    // Temperature controls
    QDoubleSpinBox* hotend_max_temp_spin_;
    QDoubleSpinBox* bed_max_temp_spin_;
    QCheckBox* heated_bed_check_;
    QCheckBox* heated_chamber_check_;
    QDoubleSpinBox* chamber_max_temp_spin_;
    
    // Bed leveling controls
    QComboBox* bed_sensor_combo_;
    QCheckBox* auto_bed_leveling_check_;
    QSpinBox* mesh_points_x_spin_;
    QSpinBox* mesh_points_y_spin_;
    QDoubleSpinBox* probe_offset_x_spin_;
    QDoubleSpinBox* probe_offset_y_spin_;
    QDoubleSpinBox* probe_offset_z_spin_;
    QComboBox* bed_surface_combo_;
    
    // Advanced features
    QCheckBox* filament_sensor_check_;
    QCheckBox* power_recovery_check_;
    QCheckBox* enclosure_check_;
    QCheckBox* chamber_lighting_check_;
    QCheckBox* input_shaping_check_;
    QComboBox* mmu_system_combo_;
    QLineEdit* camera_url_edit_;
    
    // G-code configuration
    QTextEdit* start_gcode_edit_;
    QTextEdit* end_gcode_edit_;
    QTextEdit* layer_change_gcode_edit_;
    QTextEdit* tool_change_gcode_edit_;
    
    // Validation and preview
    QWidget* validation_panel_;
    QLabel* validation_status_;
    QListWidget* capabilities_list_;
    QPushButton* test_connection_btn_;
    QPushButton* validate_profile_btn_;
    
public:
    explicit PrinterConfigWidget(QWidget* parent = nullptr);
    ~PrinterConfigWidget();
    
    /**
     * @brief Get current printer profile
     */
    printer::PrinterProfile* getCurrentProfile() const;
    
    /**
     * @brief Set active printer profile
     */
    void setCurrentProfile(const std::string& profile_name);
    
    /**
     * @brief Get profile manager
     */
    printer::PrinterProfileManager* getProfileManager() const { return profile_manager_.get(); }

signals:
    void profileChanged(const std::string& profile_name);
    void profileModified();
    void configurationValid(bool valid);

private slots:
    void onProfileSelectionChanged();
    void onNewProfileClicked();
    void onDuplicateProfileClicked();
    void onDeleteProfileClicked();
    void onImportProfileClicked();
    void onExportProfileClicked();
    
    void onBasicConfigChanged();
    void onDimensionsChanged();
    void onExtrudersChanged();
    void onTemperaturesChanged();
    void onBedLevelingChanged();
    void onAdvancedFeaturesChanged();
    void onGcodeChanged();
    
    void onValidateProfileClicked();
    void onTestConnectionClicked();
    void updateCapabilitiesPreview();

private:
    void setupUI();
    void setupProfilesPanel();
    void setupConfigurationTabs();
    void setupBasicTab();
    void setupDimensionsTab();
    void setupExtrudersTab();
    void setupTemperaturesTab();
    void setupBedLevelingTab();
    void setupAdvancedTab();
    void setupGcodeTab();
    void setupValidationPanel();
    
    void populateProfilesList();
    void loadProfile(printer::PrinterProfile* profile);
    void saveCurrentProfile();
    void updateExtruderTabs();
    void createExtruderConfigWidget(int extruder_index);
    
    void validateCurrentProfile();
    void updateValidationStatus(const std::vector<std::string>& errors);
    void updateCapabilitiesList();
    
    void applyDarkTheme();
    
    // Utility functions
    QWidget* createSectionHeader(const QString& title);
    QGroupBox* createConfigGroup(const QString& title, QWidget* content);
    void connectConfigSignals();
    void disconnectConfigSignals();
    
    // Profile operations
    void showNewProfileWizard();
    void showProfileImportDialog();
    void showProfileExportDialog();
    bool confirmProfileDeletion(const std::string& profile_name);
};

/**
 * @brief New printer profile creation wizard
 */
class NewPrinterWizard : public QWidget {
    Q_OBJECT
    
public:
    explicit NewPrinterWizard(QWidget* parent = nullptr);
    
    printer::PrinterProfile createProfile() const;

private:
    // Wizard pages
    QTabWidget* wizard_tabs_;
    
    // Basic info page
    QLineEdit* name_edit_;
    QLineEdit* manufacturer_edit_;
    QLineEdit* model_edit_;
    QComboBox* preset_combo_;
    
    // Quick configuration page
    QComboBox* kinematics_combo_;
    QComboBox* firmware_combo_;
    QDoubleSpinBox* bed_x_spin_;
    QDoubleSpinBox* bed_y_spin_;
    QDoubleSpinBox* bed_z_spin_;
    QComboBox* extruder_type_combo_;
    QCheckBox* heated_bed_check_;
    QCheckBox* auto_leveling_check_;
    
private:
    void setupUI();
    void populatePresets();
    void onPresetChanged();
};

/**
 * @brief Individual extruder configuration widget
 */
class ExtruderConfigWidget : public QWidget {
    Q_OBJECT
    
public:
    explicit ExtruderConfigWidget(int extruder_index, QWidget* parent = nullptr);
    
    void setExtruderConfig(const printer::ExtruderConfig& config);
    printer::ExtruderConfig getExtruderConfig() const;

signals:
    void configChanged();

private:
    int extruder_index_;
    
    QComboBox* extruder_type_combo_;
    QDoubleSpinBox* nozzle_diameter_spin_;
    QDoubleSpinBox* filament_diameter_spin_;
    QDoubleSpinBox* retraction_distance_spin_;
    QDoubleSpinBox* retraction_speed_spin_;
    QDoubleSpinBox* offset_x_spin_;
    QDoubleSpinBox* offset_y_spin_;
    QDoubleSpinBox* offset_z_spin_;
    QCheckBox* linear_advance_check_;
    QDoubleSpinBox* linear_advance_k_spin_;
    QCheckBox* pressure_advance_check_;
    QDoubleSpinBox* pressure_advance_spin_;
    
private:
    void setupUI();
    void connectSignals();
};

/**
 * @brief Printer connection tester
 */
class PrinterConnectionTester : public QWidget {
    Q_OBJECT
    
public:
    explicit PrinterConnectionTester(const printer::PrinterProfile& profile, QWidget* parent = nullptr);

public slots:
    void testConnection();

signals:
    void connectionResult(bool success, const QString& message);

private:
    const printer::PrinterProfile& profile_;
    QPushButton* test_btn_;
    QLabel* status_label_;
    QTextEdit* log_edit_;
    
private:
    void setupUI();
    void simulateConnectionTest();
};

} // namespace gui
} // namespace mako