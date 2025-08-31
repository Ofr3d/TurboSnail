#pragma once

#include "mode_manager.hpp"
#include "../printers/printer_database.hpp"
#include <string>
#include <vector>
#include <memory>
#include <functional>

namespace mako {
namespace ui {

/**
 * @brief Simple mode UI components and widgets
 * 
 * This provides a beginner-friendly interface with only essential settings
 * organized in an intuitive workflow.
 */
class SimpleUI {
public:
    /**
     * @brief Simple UI layout configuration
     */
    struct SimpleUIConfig {
        bool show_tooltips = true;
        bool show_estimated_time = true;
        bool show_estimated_material = true;
        bool enable_quick_settings = true;
        bool show_quality_preview = true;
        std::string default_theme = "light";
    };

    /**
     * @brief Constructor
     * @param mode_manager Reference to mode manager
     * @param config UI configuration
     */
    SimpleUI(std::shared_ptr<ModeManager> mode_manager, 
            const SimpleUIConfig& config = SimpleUIConfig{});

    /**
     * @brief Initialize simple UI
     * @return true if initialization successful
     */
    bool initialize();

    /**
     * @brief Render simple mode interface
     */
    void render();

    /**
     * @brief Handle user input events
     * @param event_type Type of input event
     * @param event_data Event data
     * @return true if event was handled
     */
    bool handle_input_event(const std::string& event_type, const std::any& event_data);

    // Main UI sections

    /**
     * @brief Render printer selection section
     */
    void render_printer_selection();

    /**
     * @brief Render material selection section
     */
    void render_material_selection();

    /**
     * @brief Render quality preset section
     */
    void render_quality_selection();

    /**
     * @brief Render basic print settings
     */
    void render_print_settings();

    /**
     * @brief Render AI optimization toggle
     */
    void render_ai_optimization();

    /**
     * @brief Render print preview and estimates
     */
    void render_print_preview();

    /**
     * @brief Render action buttons (slice, print, export)
     */
    void render_action_buttons();

    // Quick settings shortcuts

    /**
     * @brief Render quick settings panel
     */
    void render_quick_settings();

    /**
     * @brief Show speed vs quality slider
     */
    void render_speed_quality_slider();

    /**
     * @brief Show strength vs speed slider
     */
    void render_strength_speed_slider();

    /**
     * @brief Show material usage slider
     */
    void render_material_usage_slider();

    // Helper widgets

    /**
     * @brief Render a material card widget
     * @param material_name Name of the material
     * @param is_selected Whether this material is currently selected
     */
    void render_material_card(const std::string& material_name, bool is_selected);

    /**
     * @brief Render a printer card widget
     * @param printer_profile Printer profile to display
     * @param is_selected Whether this printer is currently selected
     */
    void render_printer_card(const printers::PrinterProfile& printer_profile, bool is_selected);

    /**
     * @brief Render quality preset card
     * @param preset Quality preset to display
     * @param is_selected Whether this preset is currently selected
     */
    void render_quality_card(QualityPreset preset, bool is_selected);

    /**
     * @brief Render tooltip for UI element
     * @param element_id ID of the UI element
     * @param tooltip_text Tooltip text to display
     */
    void render_tooltip(const std::string& element_id, const std::string& tooltip_text);

    /**
     * @brief Render progress indicator for slicing/processing
     * @param progress Progress value (0.0 to 1.0)
     * @param status_message Current status message
     */
    void render_progress_indicator(double progress, const std::string& status_message);

    // Print estimation display

    /**
     * @brief Calculate and display estimated print time
     * @return Estimated print time in hours
     */
    double calculate_estimated_print_time();

    /**
     * @brief Calculate and display estimated material usage
     * @return Estimated material usage in grams
     */
    double calculate_estimated_material_usage();

    /**
     * @brief Calculate and display estimated print cost
     * @return Estimated print cost in USD
     */
    double calculate_estimated_print_cost();

    /**
     * @brief Render print estimates panel
     */
    void render_print_estimates();

    // Preset management for simple mode

    /**
     * @brief Get available material presets
     * @return List of material names
     */
    std::vector<std::string> get_available_materials() const;

    /**
     * @brief Get material description and properties
     * @param material_name Name of the material
     * @return Human-readable material description
     */
    std::string get_material_description(const std::string& material_name) const;

    /**
     * @brief Get material recommended settings
     * @param material_name Name of the material
     * @return Map of recommended settings for the material
     */
    std::unordered_map<std::string, std::string> get_material_recommendations(
        const std::string& material_name) const;

    // User guidance and tutorials

    /**
     * @brief Show first-time user tutorial
     */
    void show_tutorial();

    /**
     * @brief Show contextual help for current step
     */
    void show_contextual_help();

    /**
     * @brief Show troubleshooting tips based on current settings
     */
    void show_troubleshooting_tips();

    /**
     * @brief Check if user needs guidance
     * @return true if guidance should be shown
     */
    bool should_show_guidance() const;

    // Smart defaults and recommendations

    /**
     * @brief Apply smart defaults based on model analysis
     * @param model_analysis Results from model analysis
     */
    void apply_smart_defaults(const geometry::ModelAnalysis& model_analysis);

    /**
     * @brief Get AI recommendations for current model
     * @return List of AI-generated recommendations
     */
    std::vector<std::string> get_ai_recommendations() const;

    /**
     * @brief Apply AI recommendation
     * @param recommendation_id ID of the recommendation to apply
     */
    void apply_ai_recommendation(const std::string& recommendation_id);

    // Settings validation in simple mode

    /**
     * @brief Validate current simple settings
     * @return Validation result with any warnings or errors
     */
    SettingsValidator::ValidationResult validate_current_settings() const;

    /**
     * @brief Show validation results to user
     * @param result Validation result to display
     */
    void show_validation_results(const SettingsValidator::ValidationResult& result);

    /**
     * @brief Check if settings are ready for slicing
     * @return true if all required settings are valid
     */
    bool is_ready_to_slice() const;

    // Event callbacks

    /**
     * @brief Callback for when settings change
     */
    using SettingsChangedCallback = std::function<void()>;

    /**
     * @brief Callback for when slicing is requested
     */
    using SliceRequestCallback = std::function<void()>;

    /**
     * @brief Callback for when mode switch is requested
     */
    using ModeSwitchCallback = std::function<void(InterfaceMode target_mode)>;

    /**
     * @brief Set settings changed callback
     * @param callback Callback to call when settings change
     */
    void set_settings_changed_callback(SettingsChangedCallback callback);

    /**
     * @brief Set slice request callback
     * @param callback Callback to call when slicing is requested
     */
    void set_slice_request_callback(SliceRequestCallback callback);

    /**
     * @brief Set mode switch callback
     * @param callback Callback to call when mode switch is requested
     */
    void set_mode_switch_callback(ModeSwitchCallback callback);

private:
    std::shared_ptr<ModeManager> mode_manager_;
    SimpleUIConfig config_;

    // UI state
    bool show_tutorial_ = false;
    bool show_tooltips_ = true;
    std::string current_tooltip_element_;
    std::string current_tooltip_text_;
    
    // Print estimates cache
    mutable double cached_print_time_ = 0.0;
    mutable double cached_material_usage_ = 0.0;
    mutable double cached_print_cost_ = 0.0;
    mutable bool estimates_dirty_ = true;

    // Callbacks
    SettingsChangedCallback settings_changed_callback_;
    SliceRequestCallback slice_request_callback_;
    ModeSwitchCallback mode_switch_callback_;

    // Helper methods
    void update_print_estimates() const;
    void handle_material_selection(const std::string& material);
    void handle_printer_selection(const std::string& printer);
    void handle_quality_selection(QualityPreset preset);
    void handle_infill_change(int percentage);
    void handle_supports_toggle(bool enable);
    void handle_ai_toggle(bool enable);
    
    // UI rendering helpers
    void render_section_header(const std::string& title, const std::string& icon = "");
    void render_setting_row(const std::string& label, const std::string& value, 
                           const std::string& tooltip = "");
    void render_icon_button(const std::string& icon, const std::string& text,
                           std::function<void()> callback);
    void render_toggle_switch(const std::string& label, bool& value,
                             const std::string& tooltip = "");

    // Material database helpers
    std::vector<std::string> get_popular_materials() const;
    std::vector<std::string> get_advanced_materials() const;
    bool is_material_beginner_friendly(const std::string& material) const;

    // Printer database helpers  
    std::vector<printers::PrinterProfile> get_popular_printers() const;
    std::vector<printers::PrinterProfile> get_printers_by_category(const std::string& category) const;
    bool is_printer_beginner_friendly(const printers::PrinterProfile& profile) const;

    // Smart recommendations engine
    void analyze_current_settings();
    std::vector<std::string> generate_optimization_suggestions() const;
    std::vector<std::string> generate_troubleshooting_suggestions() const;
    void cache_ai_recommendations();

    // Tutorial system
    struct TutorialStep {
        std::string title;
        std::string description;
        std::string target_element;
        std::function<bool()> completion_check;
    };
    
    std::vector<TutorialStep> tutorial_steps_;
    int current_tutorial_step_ = 0;
    void initialize_tutorial_steps();
    void advance_tutorial();
    bool is_tutorial_step_complete(int step) const;
};

/**
 * @brief Simple mode theme system
 */
class SimpleThemeManager {
public:
    struct SimpleTheme {
        std::string name;
        
        // Color scheme
        std::string primary_color = "#2196F3";
        std::string secondary_color = "#FFC107";
        std::string background_color = "#FFFFFF";
        std::string text_color = "#212121";
        std::string accent_color = "#4CAF50";
        std::string warning_color = "#FF5722";
        std::string error_color = "#F44336";
        
        // Typography
        std::string font_family = "Segoe UI";
        int base_font_size = 14;
        
        // Layout
        int panel_padding = 16;
        int element_spacing = 8;
        int border_radius = 4;
        
        // Card styles
        std::string card_background = "#F5F5F5";
        std::string card_border = "#E0E0E0";
        std::string selected_card_border = "#2196F3";
    };

    /**
     * @brief Get available themes
     * @return List of available theme names
     */
    std::vector<std::string> get_available_themes() const;

    /**
     * @brief Load theme by name
     * @param theme_name Name of theme to load
     * @return Theme configuration
     */
    SimpleTheme load_theme(const std::string& theme_name) const;

    /**
     * @brief Apply theme to UI
     * @param theme Theme to apply
     */
    void apply_theme(const SimpleTheme& theme);

    /**
     * @brief Create custom theme
     * @param name Theme name
     * @param base_theme Base theme to modify
     * @return Custom theme configuration
     */
    SimpleTheme create_custom_theme(const std::string& name, const SimpleTheme& base_theme) const;

private:
    std::unordered_map<std::string, SimpleTheme> built_in_themes_;
    void initialize_built_in_themes();
};

/**
 * @brief Simple mode input validation
 */
class SimpleInputValidator {
public:
    /**
     * @brief Validation severity levels
     */
    enum class ValidationSeverity {
        INFO,
        WARNING,
        ERROR,
        CRITICAL
    };

    /**
     * @brief Validation message
     */
    struct ValidationMessage {
        ValidationSeverity severity;
        std::string message;
        std::string suggested_action;
    };

    /**
     * @brief Validate material selection
     * @param material_name Selected material
     * @param printer_profile Selected printer
     * @return Validation messages
     */
    std::vector<ValidationMessage> validate_material_selection(
        const std::string& material_name,
        const printers::PrinterProfile& printer_profile) const;

    /**
     * @brief Validate quality preset selection
     * @param preset Selected quality preset
     * @param model_complexity Model complexity score
     * @return Validation messages
     */
    std::vector<ValidationMessage> validate_quality_selection(
        QualityPreset preset,
        double model_complexity) const;

    /**
     * @brief Validate infill settings
     * @param infill_percentage Infill percentage
     * @param material Material type
     * @return Validation messages
     */
    std::vector<ValidationMessage> validate_infill_settings(
        int infill_percentage,
        const std::string& material) const;

    /**
     * @brief Get comprehensive validation for all settings
     * @param settings Current simple mode settings
     * @return All validation messages
     */
    std::vector<ValidationMessage> validate_all_settings(
        const SimpleModeSettings& settings) const;

private:
    bool is_material_printer_compatible(const std::string& material,
                                      const printers::PrinterProfile& printer) const;
    bool is_quality_appropriate_for_complexity(QualityPreset preset, 
                                             double complexity) const;
    ValidationSeverity get_temperature_safety_level(const std::string& material, 
                                                  const printers::PrinterProfile& printer) const;
};

} // namespace ui
} // namespace mako