/**
 * @file settings_controller.cpp
 * @brief Implementation of SettingsController class
 */

#include "settings_controller.hpp"
#include "../utils/logging.hpp"

#include <fstream>
#include <sstream>
#include <iomanip>

namespace turbo_snail {
namespace gui {

SettingsController::SettingsController() {
    initialize_defaults();
    initialize_preset_values(QualityPreset::STANDARD);
}

SettingsController::~SettingsController() {
    // Cleanup if needed
}

void SettingsController::initialize_defaults() {
    quality_preset_ = QualityPreset::STANDARD;
    layer_height_ = 0.2f;
    shell_thickness_ = 2;
    infill_density_ = 20.0f;
    infill_pattern_ = InfillPattern::GRID;
    support_enabled_ = false;
    print_speed_ = 50.0f;
    retraction_distance_ = 0.8f;
    retraction_speed_ = 35.0f;
    prime_amount_ = 0.4f;
    nozzle_temperature_ = 200.0f;
    bed_temperature_ = 60.0f;
    fan_speed_ = 100.0f;
    nozzle_diameter_ = 0.4f;

    // Default model transform
    model_position_ = Vec3(110.0f, 110.0f, 0.0f);  // Center of default bed
    model_rotation_ = Vec3(0.0f, 0.0f, 0.0f);
    model_scale_ = Vec3(1.0f, 1.0f, 1.0f);

    // Default bed size (Ender 3)
    bed_size_ = Vec3(220.0f, 220.0f, 250.0f);
}

void SettingsController::initialize_preset_values(QualityPreset preset) {
    switch (preset) {
        case QualityPreset::DRAFT:
            layer_height_ = 0.3f;
            shell_thickness_ = 2;
            infill_density_ = 15.0f;
            print_speed_ = 80.0f;
            nozzle_temperature_ = 210.0f;
            bed_temperature_ = 60.0f;
            break;

        case QualityPreset::STANDARD:
            layer_height_ = 0.2f;
            shell_thickness_ = 3;
            infill_density_ = 20.0f;
            print_speed_ = 50.0f;
            nozzle_temperature_ = 200.0f;
            bed_temperature_ = 60.0f;
            break;

        case QualityPreset::FINE:
            layer_height_ = 0.1f;
            shell_thickness_ = 4;
            infill_density_ = 25.0f;
            print_speed_ = 30.0f;
            nozzle_temperature_ = 195.0f;
            bed_temperature_ = 60.0f;
            break;
    }

    quality_preset_ = preset;
}

void SettingsController::load_quality_preset(QualityPreset preset) {
    QualityPreset old_preset = quality_preset_;
    initialize_preset_values(preset);

    utils::Logger::instance().info("⚙️  Loaded quality preset: {} (was {})",
                                 get_preset_name(preset), get_preset_name(old_preset));
}

std::string SettingsController::get_preset_name(QualityPreset preset) const {
    switch (preset) {
        case QualityPreset::DRAFT: return "Draft";
        case QualityPreset::STANDARD: return "Standard";
        case QualityPreset::FINE: return "Fine";
        default: return "Unknown";
    }
}

QualityPreset SettingsController::get_preset_from_name(const std::string& name) const {
    if (name == "Draft") return QualityPreset::DRAFT;
    if (name == "Standard") return QualityPreset::STANDARD;
    if (name == "Fine") return QualityPreset::FINE;
    return QualityPreset::STANDARD;
}

void SettingsController::reset_transform() {
    model_position_ = Vec3(110.0f, 110.0f, 0.0f);
    model_rotation_ = Vec3(0.0f, 0.0f, 0.0f);
    model_scale_ = Vec3(1.0f, 1.0f, 1.0f);

    utils::Logger::instance().info("🔄 Model transform reset to defaults");
}

void SettingsController::center_model() {
    // Center on the bed
    model_position_.x = bed_size_.x / 2.0f;
    model_position_.y = bed_size_.y / 2.0f;

    utils::Logger::instance().info("🎯 Model centered on bed at ({:.1f}, {:.1f})",
                                 model_position_.x, model_position_.y);
}

void SettingsController::auto_scale_to_bed() {
    // Auto-scale would require model dimensions
    // For now, just reset to 100% scale
    model_scale_ = Vec3(1.0f, 1.0f, 1.0f);

    utils::Logger::instance().info("📏 Model scale reset to 100%");
}

bool SettingsController::validate_settings() const {
    return get_validation_errors().empty();
}

std::vector<std::string> SettingsController::get_validation_errors() const {
    std::vector<std::string> errors;

    // Validate ranges
    if (!validate_value_range(layer_height_, 0.05f, 0.5f, "Layer height")) {
        errors.push_back("Layer height must be between 0.05 and 0.5 mm");
    }

    if (!validate_value_range(infill_density_, 0.0f, 100.0f, "Infill density")) {
        errors.push_back("Infill density must be between 0 and 100%");
    }

    if (!validate_value_range(print_speed_, 10.0f, 150.0f, "Print speed")) {
        errors.push_back("Print speed must be between 10 and 150 mm/s");
    }

    if (!validate_value_range(nozzle_temperature_, 150.0f, 300.0f, "Nozzle temperature")) {
        errors.push_back("Nozzle temperature must be between 150 and 300°C");
    }

    if (!validate_value_range(bed_temperature_, 20.0f, 120.0f, "Bed temperature")) {
        errors.push_back("Bed temperature must be between 20 and 120°C");
    }

    if (!validate_value_range(fan_speed_, 0.0f, 100.0f, "Fan speed")) {
        errors.push_back("Fan speed must be between 0 and 100%");
    }

    // Validate shell thickness
    if (shell_thickness_ < 1 || shell_thickness_ > 10) {
        errors.push_back("Shell thickness must be between 1 and 10 layers");
    }

    // Validate nozzle diameter vs layer height
    if (layer_height_ > nozzle_diameter_ * 0.8f) {
        errors.push_back("Layer height should not exceed 80% of nozzle diameter");
    }

    // Validate bed size
    if (bed_size_.x < 100.0f || bed_size_.x > 400.0f) {
        errors.push_back("Bed width should be between 100 and 400 mm");
    }

    if (bed_size_.y < 100.0f || bed_size_.y > 400.0f) {
        errors.push_back("Bed depth should be between 100 and 400 mm");
    }

    // Validate model position within bed bounds
    if (model_position_.x < 0.0f || model_position_.x > bed_size_.x) {
        errors.push_back("Model X position must be within bed bounds");
    }

    if (model_position_.y < 0.0f || model_position_.y > bed_size_.y) {
        errors.push_back("Model Y position must be within bed bounds");
    }

    // Validate model scale
    if (model_scale_.x <= 0.0f || model_scale_.y <= 0.0f || model_scale_.z <= 0.0f) {
        errors.push_back("Model scale must be positive");
    }

    return errors;
}

SettingsController::PrintSettings SettingsController::get_print_settings() const {
    PrintSettings settings;

    settings.layer_height = layer_height_;
    settings.nozzle_diameter = nozzle_diameter_;
    settings.print_speed = print_speed_;
    settings.infill_density = infill_density_;
    settings.shell_thickness = shell_thickness_;
    settings.infill_pattern = infill_pattern_;
    settings.support_enabled = support_enabled_;
    settings.nozzle_temperature = nozzle_temperature_;
    settings.bed_temperature = bed_temperature_;
    settings.fan_speed = fan_speed_;
    settings.retraction_distance = retraction_distance_;
    settings.retraction_speed = retraction_speed_;
    settings.prime_amount = prime_amount_;

    return settings;
}

void SettingsController::apply_print_settings(const PrintSettings& settings) {
    layer_height_ = settings.layer_height;
    nozzle_diameter_ = settings.nozzle_diameter;
    print_speed_ = settings.print_speed;
    infill_density_ = settings.infill_density;
    shell_thickness_ = settings.shell_thickness;
    infill_pattern_ = settings.infill_pattern;
    support_enabled_ = settings.support_enabled;
    nozzle_temperature_ = settings.nozzle_temperature;
    bed_temperature_ = settings.bed_temperature;
    fan_speed_ = settings.fan_speed;
    retraction_distance_ = settings.retraction_distance;
    retraction_speed_ = settings.retraction_speed;
    prime_amount_ = settings.prime_amount;

    utils::Logger::instance().info("⚙️  Print settings applied from external source");
}

bool SettingsController::save_to_file(const std::string& filename) const {
    try {
        std::ofstream file(filename);
        if (!file.is_open()) {
            report_error("Failed to open settings file for writing: " + filename);
            return false;
        }

        file << "# TurboSnail Settings Configuration\n";
        file << "# Generated automatically\n\n";

        file << "[Quality Settings]\n";
        file << "quality_preset=" << static_cast<int>(quality_preset_) << "\n";
        file << "layer_height=" << std::fixed << std::setprecision(3) << layer_height_ << "\n";
        file << "shell_thickness=" << shell_thickness_ << "\n";

        file << "\n[Infill Settings]\n";
        file << "infill_density=" << std::fixed << std::setprecision(1) << infill_density_ << "\n";
        file << "infill_pattern=" << static_cast<int>(infill_pattern_) << "\n";
        file << "support_enabled=" << (support_enabled_ ? "true" : "false") << "\n";

        file << "\n[Speed Settings]\n";
        file << "print_speed=" << std::fixed << std::setprecision(1) << print_speed_ << "\n";
        file << "retraction_distance=" << std::fixed << std::setprecision(2) << retraction_distance_ << "\n";
        file << "retraction_speed=" << std::fixed << std::setprecision(1) << retraction_speed_ << "\n";
        file << "prime_amount=" << std::fixed << std::setprecision(2) << prime_amount_ << "\n";

        file << "\n[Temperature Settings]\n";
        file << "nozzle_temperature=" << std::fixed << std::setprecision(1) << nozzle_temperature_ << "\n";
        file << "bed_temperature=" << std::fixed << std::setprecision(1) << bed_temperature_ << "\n";
        file << "fan_speed=" << std::fixed << std::setprecision(1) << fan_speed_ << "\n";

        file << "\n[Bed Settings]\n";
        file << "bed_width=" << std::fixed << std::setprecision(1) << bed_size_.x << "\n";
        file << "bed_depth=" << std::fixed << std::setprecision(1) << bed_size_.y << "\n";
        file << "bed_height=" << std::fixed << std::setprecision(1) << bed_size_.z << "\n";
        file << "nozzle_diameter=" << std::fixed << std::setprecision(2) << nozzle_diameter_ << "\n";

        file.close();
        utils::Logger::instance().info("💾 Settings saved to: {}", filename);
        return true;

    } catch (const std::exception& e) {
        report_error("Failed to save settings: " + std::string(e.what()));
        return false;
    }
}

bool SettingsController::load_from_file(const std::string& filename) {
    try {
        std::ifstream file(filename);
        if (!file.is_open()) {
            report_error("Failed to open settings file for reading: " + filename);
            return false;
        }

        std::string line;
        std::string current_section;

        while (std::getline(file, line)) {
            // Skip comments and empty lines
            if (line.empty() || line[0] == '#') {
                continue;
            }

            // Handle section headers
            if (line[0] == '[' && line[line.length() - 1] == ']') {
                current_section = line.substr(1, line.length() - 2);
                continue;
            }

            // Parse key-value pairs
            size_t equal_pos = line.find('=');
            if (equal_pos != std::string::npos) {
                std::string key = line.substr(0, equal_pos);
                std::string value = line.substr(equal_pos + 1);

                // Parse based on section
                if (current_section == "Quality Settings") {
                    if (key == "quality_preset") {
                        quality_preset_ = static_cast<QualityPreset>(std::stoi(value));
                    } else if (key == "layer_height") {
                        layer_height_ = std::stof(value);
                    } else if (key == "shell_thickness") {
                        shell_thickness_ = std::stoi(value);
                    }
                } else if (current_section == "Infill Settings") {
                    if (key == "infill_density") {
                        infill_density_ = std::stof(value);
                    } else if (key == "infill_pattern") {
                        infill_pattern_ = static_cast<InfillPattern>(std::stoi(value));
                    } else if (key == "support_enabled") {
                        support_enabled_ = (value == "true");
                    }
                } else if (current_section == "Speed Settings") {
                    if (key == "print_speed") {
                        print_speed_ = std::stof(value);
                    } else if (key == "retraction_distance") {
                        retraction_distance_ = std::stof(value);
                    } else if (key == "retraction_speed") {
                        retraction_speed_ = std::stof(value);
                    } else if (key == "prime_amount") {
                        prime_amount_ = std::stof(value);
                    }
                } else if (current_section == "Temperature Settings") {
                    if (key == "nozzle_temperature") {
                        nozzle_temperature_ = std::stof(value);
                    } else if (key == "bed_temperature") {
                        bed_temperature_ = std::stof(value);
                    } else if (key == "fan_speed") {
                        fan_speed_ = std::stof(value);
                    }
                } else if (current_section == "Bed Settings") {
                    if (key == "bed_width") {
                        bed_size_.x = std::stof(value);
                    } else if (key == "bed_depth") {
                        bed_size_.y = std::stof(value);
                    } else if (key == "bed_height") {
                        bed_size_.z = std::stof(value);
                    } else if (key == "nozzle_diameter") {
                        nozzle_diameter_ = std::stof(value);
                    }
                }
            }
        }

        file.close();
        utils::Logger::instance().info("📂 Settings loaded from: {}", filename);
        return true;

    } catch (const std::exception& e) {
        report_error("Failed to load settings: " + std::string(e.what()));
        return false;
    }
}

bool SettingsController::validate_value_range(float value, float min, float max, const std::string& name) const {
    return value >= min && value <= max;
}

void SettingsController::report_error(const std::string& error) {
    utils::Logger::instance().error("❌ {}", error);

    if (error_callback_) {
        error_callback_(error);
    }
}

} // namespace gui
} // namespace turbo_snail