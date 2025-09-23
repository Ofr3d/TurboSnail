/**
 * @file settings_controller.hpp
 * @brief Settings management and configuration
 *
 * Manages all print settings, model transforms, quality presets,
 * and provides a clean interface for the GUI.
 */

#pragma once

#include <string>
#include <functional>

namespace turbo_snail {
namespace gui {

/**
 * @brief Quality preset types
 */
enum class QualityPreset {
    DRAFT,
    STANDARD,
    FINE
};

/**
 * @brief Infill pattern types
 */
enum class InfillPattern {
    GRID,
    LINES,
    HONEYCOMB,
    GYROID
};

/**
 * @brief Settings controller class
 *
 * Manages all configuration settings for the slicer application,
 * including print parameters, model transforms, and quality presets.
 */
class SettingsController {
public:
    SettingsController();
    ~SettingsController();

    // Prevent copying
    SettingsController(const SettingsController&) = delete;
    SettingsController& operator=(const SettingsController&) = delete;

    // Quality and layer settings
    QualityPreset get_quality_preset() const { return quality_preset_; }
    void set_quality_preset(QualityPreset preset) { quality_preset_ = preset; }

    float get_layer_height() const { return layer_height_; }
    void set_layer_height(float height) { layer_height_ = height; }

    int get_shell_thickness() const { return shell_thickness_; }
    void set_shell_thickness(int thickness) { shell_thickness_ = thickness; }

    // Infill settings
    float get_infill_density() const { return infill_density_; }
    void set_infill_density(float density) { infill_density_ = density; }

    InfillPattern get_infill_pattern() const { return infill_pattern_; }
    void set_infill_pattern(InfillPattern pattern) { infill_pattern_ = pattern; }

    // Support settings
    bool is_support_enabled() const { return support_enabled_; }
    void set_support_enabled(bool enabled) { support_enabled_ = enabled; }

    // Speed settings
    float get_print_speed() const { return print_speed_; }
    void set_print_speed(float speed) { print_speed_ = speed; }

    float get_retraction_distance() const { return retraction_distance_; }
    void set_retraction_distance(float distance) { retraction_distance_ = distance; }

    float get_retraction_speed() const { return retraction_speed_; }
    void set_retraction_speed(float speed) { retraction_speed_ = speed; }

    float get_prime_amount() const { return prime_amount_; }
    void set_prime_amount(float amount) { prime_amount_ = amount; }

    // Temperature settings
    float get_nozzle_temperature() const { return nozzle_temperature_; }
    void set_nozzle_temperature(float temp) { nozzle_temperature_ = temp; }

    float get_bed_temperature() const { return bed_temperature_; }
    void set_bed_temperature(float temp) { bed_temperature_ = temp; }

    float get_fan_speed() const { return fan_speed_; }
    void set_fan_speed(float speed) { fan_speed_ = speed; }

    // Model transform
    struct Vec3 {
        float x, y, z;
        Vec3(float x = 0, float y = 0, float z = 0) : x(x), y(y), z(z) {}
    };

    Vec3 get_model_position() const { return model_position_; }
    void set_model_position(float x, float y, float z) {
        model_position_ = Vec3(x, y, z);
    }

    Vec3 get_model_rotation() const { return model_rotation_; }
    void set_model_rotation(float x, float y, float z) {
        model_rotation_ = Vec3(x, y, z);
    }

    Vec3 get_model_scale() const { return model_scale_; }
    void set_model_scale(float x, float y, float z) {
        model_scale_ = Vec3(x, y, z);
    }

    // Bed settings
    Vec3 get_bed_size() const { return bed_size_; }
    void set_bed_size(float width, float depth) {
        bed_size_ = Vec3(width, depth, bed_size_.z);
    }

    // Preset management
    void load_quality_preset(QualityPreset preset);
    std::string get_preset_name(QualityPreset preset) const;
    QualityPreset get_preset_from_name(const std::string& name) const;

    // Transform operations
    void reset_transform();
    void center_model();
    void auto_scale_to_bed();

    // Settings validation
    bool validate_settings() const;
    std::vector<std::string> get_validation_errors() const;

    // Export settings for slicing
    struct PrintSettings {
        float layer_height;
        float nozzle_diameter;
        float print_speed;
        float infill_density;
        int shell_thickness;
        InfillPattern infill_pattern;
        bool support_enabled;
        float nozzle_temperature;
        float bed_temperature;
        float fan_speed;
        float retraction_distance;
        float retraction_speed;
        float prime_amount;
    };

    PrintSettings get_print_settings() const;
    void apply_print_settings(const PrintSettings& settings);

    // Serialization
    bool save_to_file(const std::string& filename) const;
    bool load_from_file(const std::string& filename);

    // Error handling
    void set_error_callback(std::function<void(const std::string&)> callback) {
        error_callback_ = callback;
    }

private:
    // Quality and layer settings
    QualityPreset quality_preset_;
    float layer_height_;
    int shell_thickness_;

    // Infill settings
    float infill_density_;
    InfillPattern infill_pattern_;

    // Support settings
    bool support_enabled_;

    // Speed settings
    float print_speed_;
    float retraction_distance_;
    float retraction_speed_;
    float prime_amount_;

    // Temperature settings
    float nozzle_temperature_;
    float bed_temperature_;
    float fan_speed_;

    // Model transform
    Vec3 model_position_;
    Vec3 model_rotation_;
    Vec3 model_scale_;

    // Bed settings
    Vec3 bed_size_;
    float nozzle_diameter_;

    // Callbacks
    std::function<void(const std::string&)> error_callback_;

    // Helper functions
    void initialize_defaults();
    void initialize_preset_values(QualityPreset preset);
    void report_error(const std::string& error);
    bool validate_value_range(float value, float min, float max, const std::string& name) const;
};

} // namespace gui
} // namespace turbo_snail