/**
 * @file parameter_validation_test_framework.hpp
 * @brief Comprehensive parameter validation and physics constraint testing framework
 *
 * This framework provides thorough validation for all slicing parameters, including
 * physical constraints, material limitations, and printer capabilities. It ensures
 * that all parameter combinations are physically possible and safe to use.
 */

#pragma once

#include <gtest/gtest.h>
#include "test_helpers.hpp"
#include "config/gcode/print_config.hpp"
#include "config/presets/orcaslicer_preset_database.hpp"
#include <vector>
#include <map>
#include <cmath>
#include <string>
#include <memory>
#include <limits>

namespace turbo_snail {
namespace testing {

/**
 * @brief Parameter validation result structure
 */
struct ParameterValidationResult {
    std::string parameter_name;
    double parameter_value;
    bool is_valid;
    std::string error_message;
    std::string warning_message;
    std::string constraint_type;
    double min_value;
    double max_value;
    double recommended_value;
    std::vector<std::string> validation_rules;

    ParameterValidationResult() : parameter_value(0), is_valid(false),
                                 min_value(0), max_value(0), recommended_value(0) {}
};

/**
 * @brief Physics constraint validation result
 */
struct PhysicsConstraintResult {
    std::string constraint_name;
    bool is_satisfied;
    double actual_value;
    double required_value;
    double tolerance;
    std::string description;
    std::vector<std::string> implications;
    std::string recommendation;

    PhysicsConstraintResult() : is_satisfied(false), actual_value(0),
                               required_value(0), tolerance(0) {}
};

/**
 * @brief Material property structure
 */
struct MaterialProperties {
    std::string name;
    std::string type;
    double min_temp;
    double max_temp;
    double glass_transition_temp;
    double bed_temp_min;
    double bed_temp_max;
    double density;
    double tensile_strength;
    double flexural_strength;
    double impact_strength;
    double thermal_expansion;
    double thermal_conductivity;
    double max_speed;
    double min_speed;
    double max_retraction_distance;
    double max_volumetric_flow;
    double cooling_rate;
    double shrinkage_rate;

    MaterialProperties() : min_temp(0), max_temp(0), glass_transition_temp(0),
                          bed_temp_min(0), bed_temp_max(0), density(0),
                          tensile_strength(0), flexural_strength(0), impact_strength(0),
                          thermal_expansion(0), thermal_conductivity(0),
                          max_speed(0), min_speed(0), max_retraction_distance(0),
                          max_volumetric_flow(0), cooling_rate(0), shrinkage_rate(0) {}
};

/**
 * @brief Printer capability structure
 */
struct PrinterCapabilities {
    std::string name;
    double max_nozzle_temp;
    double max_bed_temp;
    double max_print_speed;
    double max_acceleration;
    double max_jerk;
    double max_volumetric_flow;
    double min_layer_height;
    double max_layer_height;
    double build_volume_x;
    double build_volume_y;
    double build_volume_z;
    std::vector<double> supported_nozzle_diameters;
    bool support_multi_material;
    bool support_direct_drive;
    bool support_bowden_tube;
    bool support_ibeam;
    bool support_pressure_advance;

    PrinterCapabilities() : max_nozzle_temp(0), max_bed_temp(0), max_print_speed(0),
                           max_acceleration(0), max_jerk(0), max_volumetric_flow(0),
                           min_layer_height(0), max_layer_height(0),
                           build_volume_x(0), build_volume_y(0), build_volume_z(0),
                           support_multi_material(false), support_direct_drive(false),
                           support_bowden_tube(false), support_ibeam(false),
                           support_pressure_advance(false) {}
};

/**
 * @brief Comprehensive parameter validation framework
 */
class ParameterValidationFramework {
public:
    ParameterValidationFramework();
    ~ParameterValidationFramework();

    // Material property management
    void register_material(const MaterialProperties& material);
    MaterialProperties get_material_properties(const std::string& material_name) const;
    std::vector<std::string> get_available_materials() const;

    // Printer capability management
    void register_printer(const PrinterCapabilities& printer);
    PrinterCapabilities get_printer_capabilities(const std::string& printer_name) const;
    std::vector<std::string> get_available_printers() const;

    // Parameter validation
    ParameterValidationResult validate_parameter(const std::string& parameter_name,
                                                double value,
                                                const std::string& material_name = "",
                                                const std::string& printer_name = "");

    std::vector<ParameterValidationResult> validate_config(const config::PrintConfig& config,
                                                          const std::string& material_name = "",
                                                          const std::string& printer_name = "");

    // Physics constraint validation
    PhysicsConstraintResult validate_physics_constraint(const std::string& constraint_name,
                                                       const config::PrintConfig& config,
                                                       const std::string& material_name = "");

    std::vector<PhysicsConstraintResult> validate_all_physics_constraints(const config::PrintConfig& config,
                                                                          const std::string& material_name = "");

    // Safety validation
    bool validate_safety_constraints(const config::PrintConfig& config);
    std::vector<std::string> get_safety_warnings(const config::PrintConfig& config);

    // Quality optimization
    config::PrintConfig optimize_for_quality(const config::PrintConfig& config,
                                           const std::string& material_name);

    config::PrintConfig optimize_for_speed(const config::PrintConfig& config,
                                         const std::string& material_name);

    config::PrintConfig optimize_for_strength(const config::PrintConfig& config,
                                             const std::string& material_name);

    // Compatibility checking
    bool check_material_printer_compatibility(const std::string& material_name,
                                              const std::string& printer_name);

    std::vector<std::string> get_compatibility_issues(const std::string& material_name,
                                                       const std::string& printer_name);

    // Constraint database management
    void load_constraint_database(const std::string& database_file);
    void save_constraint_database(const std::string& database_file) const;

    // Reporting
    std::string generate_validation_report(const std::vector<ParameterValidationResult>& results) const;
    std::string generate_physics_report(const std::vector<PhysicsConstraintResult>& results) const;

private:
    // Material database
    std::map<std::string, MaterialProperties> materials_;

    // Printer database
    std::map<std::string, PrinterCapabilities> printers_;

    // Constraint definitions
    struct ParameterConstraint {
        std::string name;
        double min_value;
        double max_value;
        double recommended_min;
        double recommended_max;
        std::string unit;
        std::string description;
        std::vector<std::string> validation_rules;
        std::string error_message_template;
    };

    std::map<std::string, ParameterConstraint> parameter_constraints_;

    // Physics constraint definitions
    struct PhysicsConstraint {
        std::string name;
        std::string description;
        std::function<bool(const config::PrintConfig&, const MaterialProperties&)> validator;
        std::function<double(const config::PrintConfig&, const MaterialProperties&)> calculator;
        double tolerance;
        std::vector<std::string> implications;
        std::string recommendation;
    };

    std::map<std::string, PhysicsConstraint> physics_constraints_;

    // Initialize constraint databases
    void initialize_parameter_constraints();
    void initialize_physics_constraints();
    void initialize_material_database();
    void initialize_printer_database();

    // Helper functions
    bool is_within_range(double value, double min, double max, double tolerance = 0) const;
    double calculate_volumetric_flow_rate(double line_width, double layer_height, double speed) const;
    double calculate_cooling_rate(double layer_height, double speed, double material_volume) const;
    double calculate_structural_integrity(const config::PrintConfig& config,
                                        const MaterialProperties& material) const;

    // Constraint validation helpers
    bool validate_layer_height_constraint(double layer_height, double nozzle_diameter) const;
    bool validate_temperature_constraint(double temperature, const MaterialProperties& material) const;
    bool validate_speed_constraint(double speed, const MaterialProperties& material) const;
    bool validate_retraction_constraint(double retraction_distance, const MaterialProperties& material) const;
    bool validate_volumetric_flow_constraint(double flow_rate, const MaterialProperties& material,
                                           const PrinterCapabilities& printer) const;
    bool validate_acceleration_constraint(double acceleration, double jerk, const MaterialProperties& material) const;

    // Material compatibility helpers
    bool check_temperature_compatibility(const MaterialProperties& material,
                                        const PrinterCapabilities& printer) const;
    bool check_speed_compatibility(const MaterialProperties& material,
                                   const PrinterCapabilities& printer) const;
    bool check_feature_compatibility(const MaterialProperties& material,
                                     const PrinterCapabilities& printer) const;
};

/**
 * @brief Test fixture for parameter validation
 */
class ParameterValidationTest : public ::testing::Test {
protected:
    void SetUp() override {
        validation_framework_ = std::make_unique<ParameterValidationFramework>();
        setup_test_configurations();
    }

    void TearDown() override {
        validation_framework_.reset();
    }

    void setup_test_configurations();

    std::unique_ptr<ParameterValidationFramework> validation_framework_;
    std::vector<config::PrintConfig> test_configs_;
    std::vector<std::string> test_materials_;
    std::vector<std::string> test_printers_;
};

/**
 * @brief Test fixture for physics constraints
 */
class PhysicsConstraintTest : public ::testing::Test {
protected:
    void SetUp() override {
        validation_framework_ = std::make_unique<ParameterValidationFramework>();
        setup_physics_test_cases();
    }

    void TearDown() override {
        validation_framework_.reset();
    }

    void setup_physics_test_cases();

    std::unique_ptr<ParameterValidationFramework> validation_framework_;
    std::vector<std::pair<config::PrintConfig, std::string>> physics_test_cases_;
};

/**
 * @brief Test fixture for material compatibility
 */
class MaterialCompatibilityTest : public ::testing::Test {
protected:
    void SetUp() override {
        validation_framework_ = std::make_unique<ParameterValidationFramework>();
        setup_compatibility_test_cases();
    }

    void TearDown() override {
        validation_framework_.reset();
    }

    void setup_compatibility_test_cases();

    std::unique_ptr<ParameterValidationFramework> validation_framework_;
    std::vector<std::tuple<std::string, std::string, bool>> compatibility_test_cases_;
};

// Test macros
#define TURBOSNAIL_PARAMETER_VALIDATION_TEST(test_name) \
    TEST_F(ParameterValidationTest, test_name)

#define TURBOSNAIL_PHYSICS_CONSTRAINT_TEST(test_name) \
    TEST_F(PhysicsConstraintTest, test_name)

#define TURBOSNAIL_MATERIAL_COMPATIBILITY_TEST(test_name) \
    TEST_F(MaterialCompatibilityTest, test_name)

// Custom assertions
#define ASSERT_PARAMETER_VALID(result) \
    ASSERT_TRUE(result.is_valid) << "Parameter validation failed: " << result.error_message

#define ASSERT_PARAMETER_INVALID(result, expected_error) \
    ASSERT_FALSE(result.is_valid) << "Expected parameter to be invalid, but it was valid"

#define ASSERT_PHYSICS_CONSTRAINT_SATISFIED(result) \
    ASSERT_TRUE(result.is_satisfied) << "Physics constraint not satisfied: " << result.description

#define ASSERT_PHYSICS_CONSTRAINT_VIOLATED(result) \
    ASSERT_FALSE(result.is_satisfied) << "Expected physics constraint to be violated, but it was satisfied"

#define ASSERT_MATERIAL_COMPATIBLE(material, printer) \
    ASSERT_TRUE(validation_framework_->check_material_printer_compatibility(material, printer)) \
        << "Material " << material << " should be compatible with printer " << printer

#define ASSERT_MATERIAL_INCOMPATIBLE(material, printer) \
    ASSERT_FALSE(validation_framework_->check_material_printer_compatibility(material, printer)) \
        << "Material " << material << " should be incompatible with printer " << printer

} // namespace testing
} // namespace turbo_snail