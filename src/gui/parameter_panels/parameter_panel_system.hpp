#pragma once

#include <QtWidgets/QWidget>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QSlider>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QTreeWidget>
#include <QtWidgets/QTreeWidgetItem>
#include <QtCore/QPropertyAnimation>
#include <memory>

#include "../../parameters/print_parameters.hpp"

namespace mako {
namespace gui {

/**
 * @brief Smart parameter control that adapts to parameter type and provides intelligent UI
 */
class ParameterControl : public QWidget {
    Q_OBJECT

public:
    explicit ParameterControl(const mako::parameters::ParameterDef& param_def, QWidget* parent = nullptr);

    void setValue(const mako::parameters::ParameterValue& value);
    mako::parameters::ParameterValue getValue() const;
    
    void setEnabled(bool enabled) override;
    void setVisible(bool visible) override;

signals:
    void valueChanged(const QString& parameter_key, const mako::parameters::ParameterValue& value);

private slots:
    void onControlValueChanged();

private:
    mako::parameters::ParameterDef param_def_;
    QHBoxLayout* layout_;
    QLabel* label_;
    QWidget* control_widget_;
    QLabel* unit_label_;
    QPushButton* help_button_;
    
    // Control widgets (only one will be used based on parameter type)
    QDoubleSpinBox* double_spin_;
    QSpinBox* int_spin_;
    QCheckBox* checkbox_;
    QComboBox* combo_box_;
    QSlider* slider_;
    QLineEdit* line_edit_;
    
    void createControlWidget();
    void setupTooltipAndHelp();
    void updateControlFromValue();
};

/**
 * @brief Comprehensive parameter panel for all MakoSlicer settings
 */
class ParameterPanelSystem : public QWidget {
    Q_OBJECT

private:
    mako::parameters::PrintParameterManager* param_manager_;
    
    // Main layout
    QVBoxLayout* main_layout_;
    
    // Search and filter
    QWidget* search_section_;
    QHBoxLayout* search_layout_;
    QLineEdit* search_edit_;
    QComboBox* category_filter_;
    QPushButton* show_advanced_btn_;
    QPushButton* reset_to_defaults_btn_;
    
    // Parameter organization
    QTabWidget* parameter_tabs_;
    
    // Individual parameter panels
    QScrollArea* layers_scroll_;
    QWidget* layers_panel_;
    QVBoxLayout* layers_layout_;
    
    QScrollArea* infill_scroll_;
    QWidget* infill_panel_;
    QVBoxLayout* infill_layout_;
    
    QScrollArea* supports_scroll_;
    QWidget* supports_panel_;
    QVBoxLayout* supports_layout_;
    
    QScrollArea* bed_adhesion_scroll_;
    QWidget* bed_adhesion_panel_;
    QVBoxLayout* bed_adhesion_layout_;
    
    QScrollArea* speeds_scroll_;
    QWidget* speeds_panel_;
    QVBoxLayout* speeds_layout_;
    
    QScrollArea* cooling_scroll_;
    QWidget* cooling_panel_;
    QVBoxLayout* cooling_layout_;
    
    QScrollArea* seams_scroll_;
    QWidget* seams_panel_;
    QVBoxLayout* seams_layout_;
    
    QScrollArea* variable_layers_scroll_;
    QWidget* variable_layers_panel_;
    QVBoxLayout* variable_layers_layout_;
    
    QScrollArea* ironing_scroll_;
    QWidget* ironing_panel_;
    QVBoxLayout* ironing_layout_;
    
    QScrollArea* modifiers_scroll_;
    QWidget* modifiers_panel_;
    QVBoxLayout* modifiers_layout_;
    
    QScrollArea* bridging_scroll_;
    QWidget* bridging_panel_;
    QVBoxLayout* bridging_layout_;
    
    QScrollArea* sequencing_scroll_;
    QWidget* sequencing_panel_;
    QVBoxLayout* sequencing_layout_;
    
    QScrollArea* flow_calibration_scroll_;
    QWidget* flow_calibration_panel_;
    QVBoxLayout* flow_calibration_layout_;
    
    QScrollArea* post_processing_scroll_;
    QWidget* post_processing_panel_;
    QVBoxLayout* post_processing_layout_;
    
    QScrollArea* macros_scroll_;
    QWidget* macros_panel_;
    QVBoxLayout* macros_layout_;
    
    // Parameter controls storage
    std::unordered_map<std::string, ParameterControl*> parameter_controls_;
    std::unordered_map<std::string, QGroupBox*> parameter_groups_;
    
    // UI state
    bool show_advanced_parameters_ = false;
    std::string current_search_filter_;
    std::string current_category_filter_;

public:
    explicit ParameterPanelSystem(mako::parameters::PrintParameterManager* param_manager, 
                                  QWidget* parent = nullptr);
    
    /**
     * @brief Initialize all parameter panels and controls
     */
    void initializeParameterPanels();
    
    /**
     * @brief Update UI from current parameter values
     */
    void updateFromParameters();
    
    /**
     * @brief Apply parameter changes to parameter manager
     */
    void applyParametersToManager();
    
    /**
     * @brief Load parameter profile
     */
    void loadProfile(const QString& profile_path);
    
    /**
     * @brief Save current parameters to profile
     */
    void saveProfile(const QString& profile_path);
    
    /**
     * @brief Reset all parameters to defaults
     */
    void resetToDefaults();
    
    /**
     * @brief Show/hide advanced parameters
     */
    void setShowAdvanced(bool show_advanced);
    
    /**
     * @brief Filter parameters by search text
     */
    void filterParameters(const QString& search_text);
    
    /**
     * @brief Filter by category
     */
    void filterByCategory(const QString& category);

signals:
    void parameterChanged(const QString& parameter_key, const mako::parameters::ParameterValue& value);
    void profileLoaded(const QString& profile_name);
    void profileSaved(const QString& profile_name);

private slots:
    void onParameterControlChanged(const QString& parameter_key, const mako::parameters::ParameterValue& value);
    void onSearchTextChanged(const QString& text);
    void onCategoryFilterChanged(const QString& category);
    void onShowAdvancedToggled();
    void onResetToDefaultsClicked();

private:
    /**
     * @brief Create individual parameter panels
     */
    void createLayersPanel();
    void createInfillPanel();
    void createSupportsPanel();
    void createBedAdhesionPanel();
    void createSpeedsPanel();
    void createCoolingPanel();
    void createSeamsPanel();
    void createVariableLayersPanel();
    void createIroningPanel();
    void createModifiersPanel();
    void createBridgingPanel();
    void createSequencingPanel();
    void createFlowCalibrationPanel();
    void createPostProcessingPanel();
    void createMacrosPanel();
    
    /**
     * @brief Helper methods for panel creation
     */
    QGroupBox* createParameterGroup(const QString& title, const QString& description);
    void addParameterToGroup(QGroupBox* group, const std::string& parameter_key);
    void addParametersToGroup(QGroupBox* group, const std::vector<std::string>& parameter_keys);
    
    /**
     * @brief Search and filter helpers
     */
    void updateParameterVisibility();
    bool parameterMatchesSearch(const std::string& parameter_key, const QString& search_text) const;
    bool parameterMatchesCategory(const std::string& parameter_key, const QString& category) const;
    
    /**
     * @brief Visual enhancements
     */
    void applyParameterPanelStyling();
    void animateParameterChange(ParameterControl* control);
    void showParameterTooltip(const QString& parameter_key, const QPoint& position);
    
    /**
     * @brief Parameter dependency handling
     */
    void updateParameterDependencies(const QString& changed_parameter);
    void enableDisableParameters();
    
    /**
     * @brief Validation and feedback
     */
    void validateParameter(const QString& parameter_key, const mako::parameters::ParameterValue& value);
    void showParameterWarning(const QString& parameter_key, const QString& warning);
    void clearParameterWarnings();
};

/**
 * @brief Quick settings presets for common print scenarios
 */
class QuickPresetsPanel : public QWidget {
    Q_OBJECT

private:
    QVBoxLayout* layout_;
    QGroupBox* presets_group_;
    QGridLayout* presets_layout_;
    
    // Preset buttons
    QPushButton* quality_preset_btn_;
    QPushButton* balanced_preset_btn_;
    QPushButton* speed_preset_btn_;
    QPushButton* strength_preset_btn_;
    QPushButton* miniature_preset_btn_;
    QPushButton* vase_mode_preset_btn_;
    QPushButton* prototype_preset_btn_;
    QPushButton* production_preset_btn_;
    
    // Custom preset management
    QGroupBox* custom_presets_group_;
    QVBoxLayout* custom_presets_layout_;
    QPushButton* save_preset_btn_;
    QPushButton* load_preset_btn_;
    QPushButton* manage_presets_btn_;
    
    mako::parameters::PrintParameterManager* param_manager_;

public:
    explicit QuickPresetsPanel(mako::parameters::PrintParameterManager* param_manager, 
                              QWidget* parent = nullptr);

signals:
    void presetApplied(const QString& preset_name);

private slots:
    void onQualityPresetClicked();
    void onBalancedPresetClicked();
    void onSpeedPresetClicked();
    void onStrengthPresetClicked();
    void onMiniaturePresetClicked();
    void onVaseModePresetClicked();
    void onPrototypePresetClicked();
    void onProductionPresetClicked();
    
    void onSavePresetClicked();
    void onLoadPresetClicked();
    void onManagePresetsClicked();

private:
    void applyPreset(const std::unordered_map<std::string, mako::parameters::ParameterValue>& preset_values);
    void setupPresetButton(QPushButton* button, const QString& title, const QString& description, const QColor& color);
};

/**
 * @brief Material-specific parameter recommendations
 */
class MaterialParameterPanel : public QWidget {
    Q_OBJECT

private:
    QVBoxLayout* layout_;
    
    // Material selection
    QGroupBox* material_selection_group_;
    QVBoxLayout* material_selection_layout_;
    QComboBox* material_combo_;
    QComboBox* manufacturer_combo_;
    QPushButton* material_database_btn_;
    
    // Material properties display
    QGroupBox* material_properties_group_;
    QGridLayout* properties_layout_;
    QLabel* density_label_;
    QLabel* glass_transition_label_;
    QLabel* print_temp_range_label_;
    QLabel* bed_temp_label_;
    
    // Recommended settings
    QGroupBox* recommended_settings_group_;
    QVBoxLayout* recommended_layout_;
    QPushButton* apply_recommended_btn_;
    QLabel* recommendations_text_;
    
    mako::materials::FilamentDatabase* material_db_;
    mako::parameters::PrintParameterManager* param_manager_;

public:
    explicit MaterialParameterPanel(mako::materials::FilamentDatabase* material_db,
                                   mako::parameters::PrintParameterManager* param_manager,
                                   QWidget* parent = nullptr);

signals:
    void materialChanged(const QString& material_id);
    void recommendedSettingsApplied();

private slots:
    void onMaterialChanged(const QString& material_name);
    void onManufacturerChanged(const QString& manufacturer);
    void onMaterialDatabaseClicked();
    void onApplyRecommendedClicked();

private:
    void updateMaterialProperties(const QString& material_id);
    void updateRecommendedSettings(const QString& material_id);
    void populateMaterialCombo();
    void populateManufacturerCombo();
};

/**
 * @brief Printer-specific configuration panel
 */
class PrinterConfigPanel : public QWidget {
    Q_OBJECT

private:
    QVBoxLayout* layout_;
    
    // Printer selection
    QGroupBox* printer_selection_group_;
    QVBoxLayout* printer_selection_layout_;
    QComboBox* printer_combo_;
    QPushButton* add_printer_btn_;
    QPushButton* edit_printer_btn_;
    
    // Printer capabilities display
    QGroupBox* capabilities_group_;
    QGridLayout* capabilities_layout_;
    
    // Printer-specific optimizations
    QGroupBox* optimizations_group_;
    QVBoxLayout* optimizations_layout_;
    QCheckBox* enable_pressure_advance_check_;
    QCheckBox* enable_input_shaping_check_;
    QCheckBox* enable_arc_welder_check_;
    QPushButton* calibrate_printer_btn_;

public:
    explicit PrinterConfigPanel(QWidget* parent = nullptr);

signals:
    void printerChanged(const QString& printer_profile);
    void calibrationRequested();

private slots:
    void onPrinterChanged(const QString& printer_name);
    void onAddPrinterClicked();
    void onEditPrinterClicked();
    void onCalibrateClicked();

private:
    void updatePrinterCapabilities(const QString& printer_profile);
    void populatePrinterCombo();
};

} // namespace gui
} // namespace mako