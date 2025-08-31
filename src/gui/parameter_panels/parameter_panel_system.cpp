#include "parameter_panel_system.hpp"
#include <QtWidgets/QApplication>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QInputDialog>
#include <QtCore/QStandardPaths>
#include <QtGui/QPainter>
#include <QtCore/QDir>
#include <algorithm>

namespace mako {
namespace gui {

ParameterControl::ParameterControl(const mako::parameters::ParameterDef& param_def, QWidget* parent)
    : QWidget(parent), param_def_(param_def), double_spin_(nullptr), int_spin_(nullptr),
      checkbox_(nullptr), combo_box_(nullptr), slider_(nullptr), line_edit_(nullptr) {
    
    layout_ = new QHBoxLayout(this);
    layout_->setContentsMargins(0, 0, 0, 0);
    
    // Create label
    label_ = new QLabel(QString::fromStdString(param_def_.display_name), this);
    label_->setMinimumWidth(150);
    layout_->addWidget(label_);
    
    // Create appropriate control widget
    createControlWidget();
    
    // Create unit label if needed
    if (!param_def_.unit.empty()) {
        unit_label_ = new QLabel(QString::fromStdString(param_def_.unit), this);
        unit_label_->setStyleSheet("color: #888; font-size: 10pt;");
        layout_->addWidget(unit_label_);
    } else {
        unit_label_ = nullptr;
    }
    
    // Create help button
    help_button_ = new QPushButton("?", this);
    help_button_->setMaximumSize(20, 20);
    help_button_->setToolTip(QString::fromStdString(param_def_.tooltip));
    layout_->addWidget(help_button_);
    
    setupTooltipAndHelp();
}

void ParameterControl::createControlWidget() {
    switch (param_def_.type) {
        case mako::parameters::ParameterType::DOUBLE:
        case mako::parameters::ParameterType::PERCENTAGE:
        case mako::parameters::ParameterType::TEMPERATURE:
        case mako::parameters::ParameterType::SPEED:
        case mako::parameters::ParameterType::DISTANCE:
        case mako::parameters::ParameterType::ANGLE:
        case mako::parameters::ParameterType::TIME: {
            double_spin_ = new QDoubleSpinBox(this);
            double_spin_->setDecimals(param_def_.decimal_places);
            
            if (std::holds_alternative<double>(param_def_.min_value)) {
                double_spin_->setMinimum(std::get<double>(param_def_.min_value));
            }
            if (std::holds_alternative<double>(param_def_.max_value)) {
                double_spin_->setMaximum(std::get<double>(param_def_.max_value));
            }
            if (std::holds_alternative<double>(param_def_.default_value)) {
                double_spin_->setValue(std::get<double>(param_def_.default_value));
            }
            
            connect(double_spin_, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
                    this, &ParameterControl::onControlValueChanged);
            
            control_widget_ = double_spin_;
            break;
        }
        
        case mako::parameters::ParameterType::INTEGER: {
            int_spin_ = new QSpinBox(this);
            
            if (std::holds_alternative<int>(param_def_.min_value)) {
                int_spin_->setMinimum(std::get<int>(param_def_.min_value));
            }
            if (std::holds_alternative<int>(param_def_.max_value)) {
                int_spin_->setMaximum(std::get<int>(param_def_.max_value));
            }
            if (std::holds_alternative<int>(param_def_.default_value)) {
                int_spin_->setValue(std::get<int>(param_def_.default_value));
            }
            
            connect(int_spin_, QOverload<int>::of(&QSpinBox::valueChanged),
                    this, &ParameterControl::onControlValueChanged);
            
            control_widget_ = int_spin_;
            break;
        }
        
        case mako::parameters::ParameterType::BOOLEAN: {
            checkbox_ = new QCheckBox(this);
            
            if (std::holds_alternative<bool>(param_def_.default_value)) {
                checkbox_->setChecked(std::get<bool>(param_def_.default_value));
            }
            
            connect(checkbox_, &QCheckBox::toggled,
                    this, &ParameterControl::onControlValueChanged);
            
            control_widget_ = checkbox_;
            break;
        }
        
        case mako::parameters::ParameterType::ENUM: {
            combo_box_ = new QComboBox(this);
            
            for (const auto& option : param_def_.enum_options) {
                combo_box_->addItem(QString::fromStdString(option));
            }
            
            if (std::holds_alternative<std::string>(param_def_.default_value)) {
                const std::string& default_str = std::get<std::string>(param_def_.default_value);
                int index = combo_box_->findText(QString::fromStdString(default_str));
                if (index >= 0) {
                    combo_box_->setCurrentIndex(index);
                }
            }
            
            connect(combo_box_, QOverload<const QString&>::of(&QComboBox::currentTextChanged),
                    this, &ParameterControl::onControlValueChanged);
            
            control_widget_ = combo_box_;
            break;
        }
        
        case mako::parameters::ParameterType::STRING: {
            line_edit_ = new QLineEdit(this);
            
            if (std::holds_alternative<std::string>(param_def_.default_value)) {
                line_edit_->setText(QString::fromStdString(std::get<std::string>(param_def_.default_value)));
            }
            
            connect(line_edit_, &QLineEdit::textChanged,
                    this, &ParameterControl::onControlValueChanged);
            
            control_widget_ = line_edit_;
            break;
        }
    }
    
    if (control_widget_) {
        control_widget_->setMinimumWidth(100);
        layout_->addWidget(control_widget_);
    }
}

void ParameterControl::setValue(const mako::parameters::ParameterValue& value) {
    if (double_spin_ && std::holds_alternative<double>(value)) {
        double_spin_->setValue(std::get<double>(value));
    } else if (int_spin_ && std::holds_alternative<int>(value)) {
        int_spin_->setValue(std::get<int>(value));
    } else if (checkbox_ && std::holds_alternative<bool>(value)) {
        checkbox_->setChecked(std::get<bool>(value));
    } else if (combo_box_ && std::holds_alternative<std::string>(value)) {
        QString str_value = QString::fromStdString(std::get<std::string>(value));
        int index = combo_box_->findText(str_value);
        if (index >= 0) {
            combo_box_->setCurrentIndex(index);
        }
    } else if (line_edit_ && std::holds_alternative<std::string>(value)) {
        line_edit_->setText(QString::fromStdString(std::get<std::string>(value)));
    }
}

mako::parameters::ParameterValue ParameterControl::getValue() const {
    if (double_spin_) {
        return double_spin_->value();
    } else if (int_spin_) {
        return int_spin_->value();
    } else if (checkbox_) {
        return checkbox_->isChecked();
    } else if (combo_box_) {
        return combo_box_->currentText().toStdString();
    } else if (line_edit_) {
        return line_edit_->text().toStdString();
    }
    
    return mako::parameters::ParameterValue{};
}

void ParameterControl::onControlValueChanged() {
    emit valueChanged(QString::fromStdString(param_def_.key), getValue());
}

void ParameterControl::setupTooltipAndHelp() {
    setToolTip(QString::fromStdString(param_def_.description));
    
    connect(help_button_, &QPushButton::clicked, [this]() {
        QMessageBox::information(this, 
            QString::fromStdString(param_def_.display_name),
            QString::fromStdString(param_def_.description + "\n\nDefault: " + 
                std::visit([](const auto& val) -> std::string {
                    using T = std::decay_t<decltype(val)>;
                    if constexpr (std::is_same_v<T, std::string>) {
                        return val;
                    } else if constexpr (std::is_same_v<T, bool>) {
                        return val ? "true" : "false";
                    } else {
                        return std::to_string(val);
                    }
                }, param_def_.default_value)));
    });
}

// ParameterPanelSystem implementation
ParameterPanelSystem::ParameterPanelSystem(mako::parameters::PrintParameterManager* param_manager, QWidget* parent)
    : QWidget(parent), param_manager_(param_manager) {
    
    main_layout_ = new QVBoxLayout(this);
    
    // Create search and filter section
    search_section_ = new QWidget(this);
    search_layout_ = new QHBoxLayout(search_section_);
    
    search_edit_ = new QLineEdit(this);
    search_edit_->setPlaceholderText("Search parameters...");
    search_layout_->addWidget(search_edit_);
    
    category_filter_ = new QComboBox(this);
    category_filter_->addItems({"All", "Layers", "Infill", "Supports", "Speed", "Quality", "Advanced"});
    search_layout_->addWidget(category_filter_);
    
    show_advanced_btn_ = new QPushButton("Show Advanced", this);
    show_advanced_btn_->setCheckable(true);
    search_layout_->addWidget(show_advanced_btn_);
    
    reset_to_defaults_btn_ = new QPushButton("Reset to Defaults", this);
    search_layout_->addWidget(reset_to_defaults_btn_);
    
    main_layout_->addWidget(search_section_);
    
    // Create parameter tabs
    parameter_tabs_ = new QTabWidget(this);
    main_layout_->addWidget(parameter_tabs_);
    
    // Connect signals
    connect(search_edit_, &QLineEdit::textChanged,
            this, &ParameterPanelSystem::onSearchTextChanged);
    connect(category_filter_, QOverload<const QString&>::of(&QComboBox::currentTextChanged),
            this, &ParameterPanelSystem::onCategoryFilterChanged);
    connect(show_advanced_btn_, &QPushButton::toggled,
            this, &ParameterPanelSystem::onShowAdvancedToggled);
    connect(reset_to_defaults_btn_, &QPushButton::clicked,
            this, &ParameterPanelSystem::onResetToDefaultsClicked);
    
    initializeParameterPanels();
}

void ParameterPanelSystem::initializeParameterPanels() {
    createLayersPanel();
    createInfillPanel();
    createSupportsPanel();
    createBedAdhesionPanel();
    createSpeedsPanel();
    createCoolingPanel();
    createSeamsPanel();
    createVariableLayersPanel();
    createIroningPanel();
    createModifiersPanel();
    createBridgingPanel();
    createSequencingPanel();
    createFlowCalibrationPanel();
    createPostProcessingPanel();
    createMacrosPanel();
    
    applyParameterPanelStyling();
    updateFromParameters();
}

void ParameterPanelSystem::createLayersPanel() {
    layers_scroll_ = new QScrollArea();
    layers_panel_ = new QWidget();
    layers_layout_ = new QVBoxLayout(layers_panel_);
    
    // Layer Height & Resolution
    auto layer_height_group = createParameterGroup("Layer Height & Resolution", 
        "Control print resolution and layer construction");
    addParametersToGroup(layer_height_group, {
        "layer_height", "first_layer_height", "layer_height_min", "layer_height_max",
        "adaptive_layers", "adaptive_threshold"
    });
    layers_layout_->addWidget(layer_height_group);
    
    // Layer Quality
    auto layer_quality_group = createParameterGroup("Layer Quality", 
        "Top and bottom solid layer settings");
    addParametersToGroup(layer_quality_group, {
        "top_solid_layers", "bottom_solid_layers", "top_fill_pattern_spacing",
        "monotonic_top_fill", "ensure_vertical_shell_thickness"
    });
    layers_layout_->addWidget(layer_quality_group);
    
    // First Layer Optimization
    auto first_layer_group = createParameterGroup("First Layer Optimization", 
        "Critical first layer settings for adhesion");
    addParametersToGroup(first_layer_group, {
        "first_layer_width_multiplier", "first_layer_speed_multiplier", 
        "first_layer_fan_speed", "first_layer_horizontal_expansion"
    });
    layers_layout_->addWidget(first_layer_group);
    
    layers_layout_->addStretch();
    layers_scroll_->setWidget(layers_panel_);
    layers_scroll_->setWidgetResizable(true);
    parameter_tabs_->addTab(layers_scroll_, "Layers");
}

void ParameterPanelSystem::createInfillPanel() {
    infill_scroll_ = new QScrollArea();
    infill_panel_ = new QWidget();
    infill_layout_ = new QVBoxLayout(infill_panel_);
    
    // Density & Structure
    auto density_group = createParameterGroup("Density & Structure", 
        "Internal structure and strength settings");
    addParametersToGroup(density_group, {
        "infill_density", "infill_pattern", "infill_angle", "infill_randomize_start"
    });
    infill_layout_->addWidget(density_group);
    
    // Gradual Infill
    auto gradual_group = createParameterGroup("Gradual Infill", 
        "Progressive infill density reduction");
    addParametersToGroup(gradual_group, {
        "gradual_infill", "gradual_infill_steps", "gradual_infill_density_reduction"
    });
    infill_layout_->addWidget(gradual_group);
    
    // Infill Optimization
    auto optimization_group = createParameterGroup("Infill Optimization", 
        "Advanced infill behavior and connections");
    addParametersToGroup(optimization_group, {
        "infill_before_perimeters", "infill_only_where_needed", "infill_overlap",
        "infill_connection_solid"
    });
    infill_layout_->addWidget(optimization_group);
    
    // Advanced Patterns
    auto advanced_patterns_group = createParameterGroup("Advanced Patterns", 
        "Specialized infill patterns and settings");
    addParametersToGroup(advanced_patterns_group, {
        "lightning_infill_support_angle", "adaptive_cubic_infill", "adaptive_cubic_threshold"
    });
    infill_layout_->addWidget(advanced_patterns_group);
    
    infill_layout_->addStretch();
    infill_scroll_->setWidget(infill_panel_);
    infill_scroll_->setWidgetResizable(true);
    parameter_tabs_->addTab(infill_scroll_, "Infill");
}

void ParameterPanelSystem::createSupportsPanel() {
    supports_scroll_ = new QScrollArea();
    supports_panel_ = new QWidget();
    supports_layout_ = new QVBoxLayout(supports_panel_);
    
    // Support Generation
    auto generation_group = createParameterGroup("Support Generation", 
        "Automatic support detection and placement");
    addParametersToGroup(generation_group, {
        "generate_supports", "support_type", "support_angle", "support_angle_slow",
        "support_pattern"
    });
    supports_layout_->addWidget(generation_group);
    
    // Support Structure
    auto structure_group = createParameterGroup("Support Structure", 
        "Support density and interface settings");
    addParametersToGroup(structure_group, {
        "support_density", "support_spacing", "support_interface_density",
        "support_interface_layers"
    });
    supports_layout_->addWidget(structure_group);
    
    // Support Distances
    auto distances_group = createParameterGroup("Support Distances", 
        "Gap settings between supports and model");
    addParametersToGroup(distances_group, {
        "support_z_distance", "support_xy_distance", "support_interface_z_distance",
        "support_interface_xy_distance"
    });
    supports_layout_->addWidget(distances_group);
    
    // Tree Supports
    auto tree_group = createParameterGroup("Tree Supports", 
        "Organic tree-like support structures");
    addParametersToGroup(tree_group, {
        "tree_supports", "tree_support_branch_angle", "tree_support_branch_diameter",
        "tree_support_branch_distance", "tree_support_avoid_model"
    });
    supports_layout_->addWidget(tree_group);
    
    // Advanced Options
    auto advanced_group = createParameterGroup("Advanced Support Options", 
        "Expert support configuration");
    addParametersToGroup(advanced_group, {
        "support_on_build_plate_only", "dont_support_bridges", "support_threshold",
        "support_blockers", "support_enforcers", "support_painting"
    });
    supports_layout_->addWidget(advanced_group);
    
    supports_layout_->addStretch();
    supports_scroll_->setWidget(supports_panel_);
    supports_scroll_->setWidgetResizable(true);
    parameter_tabs_->addTab(supports_scroll_, "Supports");
}

void ParameterPanelSystem::createSeamsPanel() {
    seams_scroll_ = new QScrollArea();
    seams_panel_ = new QWidget();
    seams_layout_ = new QVBoxLayout(seams_panel_);
    
    // Seam Positioning
    auto positioning_group = createParameterGroup("Seam Positioning", 
        "Control where layer seams are placed");
    addParametersToGroup(positioning_group, {
        "seam_position", "seam_angle_cost", "seam_travel_cost"
    });
    seams_layout_->addWidget(positioning_group);
    
    // Seam Scarf (Critical Quality Feature)
    auto scarf_group = createParameterGroup("Seam Scarf - Quality Enhancement", 
        "Advanced seam scarfing for invisible layer transitions");
    addParametersToGroup(scarf_group, {
        "seam_scarf_enabled", "scarf_height_transition", "scarf_width_transition",
        "scarf_speed_reduction", "scarf_layers_count", "scarf_profile", "scarf_smoothness"
    });
    seams_layout_->addWidget(scarf_group);
    
    // Seam Gap Control
    auto gap_group = createParameterGroup("Seam Gap Control", 
        "Fine-tune seam closing and cleanup");
    addParametersToGroup(gap_group, {
        "seam_gap_enabled", "seam_gap_closing_radius", "seam_wipe_distance",
        "seam_wipe_speed", "seam_wipe_inside_only"
    });
    seams_layout_->addWidget(gap_group);
    
    // Advanced Seam Features
    auto advanced_group = createParameterGroup("Advanced Seam Features", 
        "Professional seam optimization");
    addParametersToGroup(advanced_group, {
        "seam_pressure_advance", "seam_z_hop", "seam_travel_optimization",
        "seam_painting_enabled", "align_seams_across_parts"
    });
    seams_layout_->addWidget(advanced_group);
    
    seams_layout_->addStretch();
    seams_scroll_->setWidget(seams_panel_);
    seams_scroll_->setWidgetResizable(true);
    parameter_tabs_->addTab(seams_scroll_, "Seams");
}

QGroupBox* ParameterPanelSystem::createParameterGroup(const QString& title, const QString& description) {
    QGroupBox* group = new QGroupBox(title, this);
    group->setToolTip(description);
    
    QVBoxLayout* group_layout = new QVBoxLayout(group);
    
    // Add description label
    QLabel* desc_label = new QLabel(description, group);
    desc_label->setWordWrap(true);
    desc_label->setStyleSheet("color: #666; font-style: italic; margin-bottom: 8px;");
    group_layout->addWidget(desc_label);
    
    parameter_groups_[title.toStdString()] = group;
    return group;
}

void ParameterPanelSystem::addParameterToGroup(QGroupBox* group, const std::string& parameter_key) {
    const auto* param_def = param_manager_->getParameterDefinition(parameter_key);
    if (!param_def) return;
    
    ParameterControl* control = new ParameterControl(*param_def, group);
    connect(control, &ParameterControl::valueChanged,
            this, &ParameterPanelSystem::onParameterControlChanged);
    
    group->layout()->addWidget(control);
    parameter_controls_[parameter_key] = control;
}

void ParameterPanelSystem::addParametersToGroup(QGroupBox* group, const std::vector<std::string>& parameter_keys) {
    for (const auto& key : parameter_keys) {
        addParameterToGroup(group, key);
    }
}

void ParameterPanelSystem::onParameterControlChanged(const QString& parameter_key, const mako::parameters::ParameterValue& value) {
    // Update parameter manager
    param_manager_->setParameter(parameter_key.toStdString(), value);
    
    // Update parameter dependencies
    updateParameterDependencies(parameter_key);
    
    // Emit change signal
    emit parameterChanged(parameter_key, value);
}

void ParameterPanelSystem::updateFromParameters() {
    const auto& current_params = param_manager_->getCurrentParameters();
    
    // Update all parameter controls with current values
    for (auto& [key, control] : parameter_controls_) {
        auto value = param_manager_->getParameter(key);
        control->setValue(value);
    }
}

void ParameterPanelSystem::onSearchTextChanged(const QString& text) {
    current_search_filter_ = text.toStdString();
    updateParameterVisibility();
}

void ParameterPanelSystem::onCategoryFilterChanged(const QString& category) {
    current_category_filter_ = category.toStdString();
    updateParameterVisibility();
}

void ParameterPanelSystem::onShowAdvancedToggled() {
    show_advanced_parameters_ = show_advanced_btn_->isChecked();
    updateParameterVisibility();
}

void ParameterPanelSystem::onResetToDefaultsClicked() {
    int ret = QMessageBox::question(this, "Reset to Defaults",
        "Are you sure you want to reset all parameters to their default values?",
        QMessageBox::Yes | QMessageBox::No);
    
    if (ret == QMessageBox::Yes) {
        resetToDefaults();
    }
}

void ParameterPanelSystem::resetToDefaults() {
    // Reset all parameter controls to their default values
    for (auto& [key, control] : parameter_controls_) {
        const auto* param_def = param_manager_->getParameterDefinition(key);
        if (param_def) {
            control->setValue(param_def->default_value);
            param_manager_->setParameter(key, param_def->default_value);
        }
    }
    
    updateFromParameters();
}

void ParameterPanelSystem::updateParameterVisibility() {
    for (auto& [key, control] : parameter_controls_) {
        const auto* param_def = param_manager_->getParameterDefinition(key);
        if (!param_def) continue;
        
        bool visible = true;
        
        // Check advanced filter
        if (!show_advanced_parameters_ && param_def->is_advanced) {
            visible = false;
        }
        
        // Check search filter
        if (!current_search_filter_.empty() && 
            !parameterMatchesSearch(key, QString::fromStdString(current_search_filter_))) {
            visible = false;
        }
        
        // Check category filter
        if (current_category_filter_ != "All" && 
            !parameterMatchesCategory(key, QString::fromStdString(current_category_filter_))) {
            visible = false;
        }
        
        control->setVisible(visible);
    }
}

bool ParameterPanelSystem::parameterMatchesSearch(const std::string& parameter_key, const QString& search_text) const {
    const auto* param_def = param_manager_->getParameterDefinition(parameter_key);
    if (!param_def) return false;
    
    QString search_lower = search_text.toLower();
    
    return QString::fromStdString(param_def->display_name).toLower().contains(search_lower) ||
           QString::fromStdString(param_def->description).toLower().contains(search_lower) ||
           QString::fromStdString(parameter_key).toLower().contains(search_lower);
}

void ParameterPanelSystem::updateParameterDependencies(const QString& changed_parameter) {
    // This would implement parameter dependency logic
    // For example, if supports are disabled, hide support-related parameters
    
    std::string param_key = changed_parameter.toStdString();
    
    if (param_key == "generate_supports") {
        bool supports_enabled = std::get<bool>(param_manager_->getParameter("generate_supports"));
        
        // Show/hide support-related parameters
        std::vector<std::string> support_params = {
            "support_type", "support_angle", "support_density", "support_spacing",
            "support_z_distance", "support_xy_distance", "tree_supports"
        };
        
        for (const auto& support_param : support_params) {
            if (parameter_controls_.find(support_param) != parameter_controls_.end()) {
                parameter_controls_[support_param]->setEnabled(supports_enabled);
            }
        }
    }
}

void ParameterPanelSystem::applyParameterPanelStyling() {
    // Apply modern styling to all parameter panels
    setStyleSheet(R"(
        QGroupBox {
            font-weight: bold;
            border: 2px solid #cccccc;
            border-radius: 8px;
            margin-top: 12px;
            padding-top: 8px;
            background-color: #f9f9f9;
        }
        
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 10px;
            padding: 0 8px 0 8px;
            color: #2c3e50;
        }
        
        ParameterControl QLabel {
            color: #2c3e50;
            font-weight: normal;
        }
        
        QDoubleSpinBox, QSpinBox, QComboBox, QLineEdit {
            border: 1px solid #bdc3c7;
            border-radius: 4px;
            padding: 4px 8px;
            background-color: white;
        }
        
        QDoubleSpinBox:focus, QSpinBox:focus, QComboBox:focus, QLineEdit:focus {
            border-color: #3498db;
            box-shadow: 0 0 5px rgba(52, 152, 219, 0.3);
        }
        
        QCheckBox::indicator {
            width: 16px;
            height: 16px;
            border: 2px solid #bdc3c7;
            border-radius: 3px;
        }
        
        QCheckBox::indicator:checked {
            background-color: #3498db;
            border-color: #3498db;
        }
        
        QPushButton {
            background-color: #3498db;
            color: white;
            border: none;
            padding: 6px 12px;
            border-radius: 4px;
            font-weight: bold;
        }
        
        QPushButton:hover {
            background-color: #2980b9;
        }
        
        QPushButton:pressed {
            background-color: #21618c;
        }
    )");
}

// Stub implementations for remaining create methods
void ParameterPanelSystem::createBedAdhesionPanel() {
    // Similar pattern as other panels
    bed_adhesion_scroll_ = new QScrollArea();
    bed_adhesion_panel_ = new QWidget();
    bed_adhesion_layout_ = new QVBoxLayout(bed_adhesion_panel_);
    
    auto adhesion_group = createParameterGroup("Bed Adhesion", "First layer adhesion strategies");
    addParametersToGroup(adhesion_group, {
        "bed_adhesion_type", "skirt_loops", "brim_width", "raft_layers"
    });
    bed_adhesion_layout_->addWidget(adhesion_group);
    
    bed_adhesion_layout_->addStretch();
    bed_adhesion_scroll_->setWidget(bed_adhesion_panel_);
    bed_adhesion_scroll_->setWidgetResizable(true);
    parameter_tabs_->addTab(bed_adhesion_scroll_, "Bed Adhesion");
}

void ParameterPanelSystem::createSpeedsPanel() {
    speeds_scroll_ = new QScrollArea();
    speeds_panel_ = new QWidget();
    speeds_layout_ = new QVBoxLayout(speeds_panel_);
    
    auto speed_group = createParameterGroup("Print Speeds", "Speed control and optimization");
    addParametersToGroup(speed_group, {
        "print_speed", "first_layer_speed", "travel_speed", "perimeter_speed"
    });
    speeds_layout_->addWidget(speed_group);
    
    speeds_layout_->addStretch();
    speeds_scroll_->setWidget(speeds_panel_);
    speeds_scroll_->setWidgetResizable(true);
    parameter_tabs_->addTab(speeds_scroll_, "Speeds");
}

void ParameterPanelSystem::createCoolingPanel() {
    cooling_scroll_ = new QScrollArea();
    cooling_panel_ = new QWidget();
    cooling_layout_ = new QVBoxLayout(cooling_panel_);
    
    auto cooling_group = createParameterGroup("Part Cooling", "Fan control and thermal management");
    addParametersToGroup(cooling_group, {
        "cooling_enabled", "fan_speed_min", "fan_speed_max", "bridge_fan_speed"
    });
    cooling_layout_->addWidget(cooling_group);
    
    cooling_layout_->addStretch();
    cooling_scroll_->setWidget(cooling_panel_);
    cooling_scroll_->setWidgetResizable(true);
    parameter_tabs_->addTab(cooling_scroll_, "Cooling");
}

// Continue with remaining panel implementations...
void ParameterPanelSystem::createVariableLayersPanel() {
    variable_layers_scroll_ = new QScrollArea();
    variable_layers_panel_ = new QWidget();
    variable_layers_layout_ = new QVBoxLayout(variable_layers_panel_);
    
    auto vlh_group = createParameterGroup("Variable Layer Height", "Manual quality control");
    addParametersToGroup(vlh_group, {
        "variable_layer_height_enabled", "vlh_painting_enabled", "smooth_layer_height", "detailed_layer_height"
    });
    variable_layers_layout_->addWidget(vlh_group);
    
    variable_layers_layout_->addStretch();
    variable_layers_scroll_->setWidget(variable_layers_panel_);
    variable_layers_scroll_->setWidgetResizable(true);
    parameter_tabs_->addTab(variable_layers_scroll_, "Variable Layers");
}

void ParameterPanelSystem::createIroningPanel() {
    ironing_scroll_ = new QScrollArea();
    ironing_panel_ = new QWidget();
    ironing_layout_ = new QVBoxLayout(ironing_panel_);
    
    auto ironing_group = createParameterGroup("Ironing", "Mirror finish top surface processing");
    addParametersToGroup(ironing_group, {
        "ironing_enabled", "ironing_type", "ironing_pattern", "ironing_flow_rate"
    });
    ironing_layout_->addWidget(ironing_group);
    
    ironing_layout_->addStretch();
    ironing_scroll_->setWidget(ironing_panel_);
    ironing_scroll_->setWidgetResizable(true);
    parameter_tabs_->addTab(ironing_scroll_, "Ironing");
}

void ParameterPanelSystem::createModifiersPanel() {
    modifiers_scroll_ = new QScrollArea();
    modifiers_panel_ = new QWidget();
    modifiers_layout_ = new QVBoxLayout(modifiers_panel_);
    
    auto modifier_group = createParameterGroup("Modifier Meshes", "Per-region setting overrides");
    addParametersToGroup(modifier_group, {
        "modifier_meshes_enabled", "modifier_painting_enabled", "modifier_smooth_transitions"
    });
    modifiers_layout_->addWidget(modifier_group);
    
    modifiers_layout_->addStretch();
    modifiers_scroll_->setWidget(modifiers_panel_);
    modifiers_scroll_->setWidgetResizable(true);
    parameter_tabs_->addTab(modifiers_scroll_, "Modifiers");
}

void ParameterPanelSystem::createBridgingPanel() {
    bridging_scroll_ = new QScrollArea();
    bridging_panel_ = new QWidget();
    bridging_layout_ = new QVBoxLayout(bridging_panel_);
    
    auto bridge_group = createParameterGroup("Advanced Bridging", "Bridge detection and control");
    addParametersToGroup(bridge_group, {
        "bridge_detection_enabled", "optimize_bridge_direction", "bridge_flow_multiplier"
    });
    bridging_layout_->addWidget(bridge_group);
    
    bridging_layout_->addStretch();
    bridging_scroll_->setWidget(bridging_panel_);
    bridging_scroll_->setWidgetResizable(true);
    parameter_tabs_->addTab(bridging_scroll_, "Bridging");
}

void ParameterPanelSystem::createSequencingPanel() {
    sequencing_scroll_ = new QScrollArea();
    sequencing_panel_ = new QWidget();
    sequencing_layout_ = new QVBoxLayout(sequencing_panel_);
    
    auto seq_group = createParameterGroup("Print Sequencing", "Build order and collision avoidance");
    addParametersToGroup(seq_group, {
        "print_sequence", "optimize_print_order", "collision_detection"
    });
    sequencing_layout_->addWidget(seq_group);
    
    sequencing_layout_->addStretch();
    sequencing_scroll_->setWidget(sequencing_panel_);
    sequencing_scroll_->setWidgetResizable(true);
    parameter_tabs_->addTab(sequencing_scroll_, "Sequencing");
}

void ParameterPanelSystem::createFlowCalibrationPanel() {
    flow_calibration_scroll_ = new QScrollArea();
    flow_calibration_panel_ = new QWidget();
    flow_calibration_layout_ = new QVBoxLayout(flow_calibration_panel_);
    
    auto flow_group = createParameterGroup("Flow Calibration", "Automatic extrusion optimization");
    addParametersToGroup(flow_group, {
        "auto_flow_calibration", "generate_calibration_tower", "calibrate_pressure_advance"
    });
    flow_calibration_layout_->addWidget(flow_group);
    
    flow_calibration_layout_->addStretch();
    flow_calibration_scroll_->setWidget(flow_calibration_panel_);
    flow_calibration_scroll_->setWidgetResizable(true);
    parameter_tabs_->addTab(flow_calibration_scroll_, "Flow Calibration");
}

void ParameterPanelSystem::createPostProcessingPanel() {
    post_processing_scroll_ = new QScrollArea();
    post_processing_panel_ = new QWidget();
    post_processing_layout_ = new QVBoxLayout(post_processing_panel_);
    
    auto post_group = createParameterGroup("Post-Processing", "G-code modification and external tools");
    addParametersToGroup(post_group, {
        "post_processing_enabled", "enable_gcode_substitutions", "auto_upload_to_octoprint"
    });
    post_processing_layout_->addWidget(post_group);
    
    post_processing_layout_->addStretch();
    post_processing_scroll_->setWidget(post_processing_panel_);
    post_processing_scroll_->setWidgetResizable(true);
    parameter_tabs_->addTab(post_processing_scroll_, "Post-Processing");
}

void ParameterPanelSystem::createMacrosPanel() {
    macros_scroll_ = new QScrollArea();
    macros_panel_ = new QWidget();
    macros_layout_ = new QVBoxLayout(macros_panel_);
    
    auto macro_group = createParameterGroup("Machine Macros", "G-code customization and printer control");
    addParametersToGroup(macro_group, {
        "enable_variable_substitution"
    });
    macros_layout_->addWidget(macro_group);
    
    macros_layout_->addStretch();
    macros_scroll_->setWidget(macros_panel_);
    macros_scroll_->setWidgetResizable(true);
    parameter_tabs_->addTab(macros_scroll_, "Macros");
}

} // namespace gui
} // namespace mako

#include "parameter_panel_system.moc"