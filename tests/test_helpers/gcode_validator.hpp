/**
 * @file gcode_validator.hpp
 * @brief Header for G-code validation utilities
 */

#ifndef TURBOSNAIL_GCODE_VALIDATOR_HPP
#define TURBOSNAIL_GCODE_VALIDATOR_HPP

#include <string>
#include <vector>
#include <map>

namespace turbo_snail {
namespace testing {

// G-code validation parameters
struct GCodeValidationParams {
    bool require_extrusion = true;
    bool require_temperature_control = true;
    bool require_proper_header = true;
    bool require_proper_footer = true;
    double max_coordinate_range = 300.0;  // mm
    double max_temperature = 300.0;        // Celsius
    double max_feed_rate = 200.0;          // mm/s
    double min_feed_rate = 1.0;            // mm/s
};

// G-code validation result
struct GCodeValidationResult {
    std::string filename;
    bool is_valid;
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
    int total_lines;
    int movement_commands;
    int extrusion_commands;
    int temperature_commands;
    int layer_change_commands;
    int retraction_commands;
    int fan_commands;
    bool has_proper_header;
    bool has_proper_footer;
    bool has_temperature_control;
    bool has_extrusion;
    bool has_movement;
    double estimated_print_time;      // seconds
    double estimated_filament_usage;  // mm
};

// G-code comparison result
struct GCodeComparisonResult {
    bool are_similar;
    bool file1_valid;
    bool file2_valid;
    int file1_lines;
    int file2_lines;
    int file1_movement_commands;
    int file2_movement_commands;
    std::vector<std::string> differences;
};

// G-code optimization suggestion
struct GCodeOptimizationSuggestion {
    std::string title;
    std::string description;
    std::string priority;  // "High", "Medium", "Low"
};

// Main G-code validation function
GCodeValidationResult validate_gcode_file(const std::string& filename, const GCodeValidationParams& params = {});

// G-code comparison functions
GCodeComparisonResult compare_gcode_files(const std::string& file1, const std::string& file2);

// G-code optimization analysis
std::vector<GCodeOptimizationSuggestion> suggest_gcode_optimizations(const std::string& filename);

// Utility functions
std::vector<std::string> parse_gcode_commands(const std::string& filename);
std::map<std::string, int> count_gcode_commands(const std::string& filename);
bool validate_gcode_command_format(const std::string& command);
bool is_gcode_comment(const std::string& line);
std::string extract_gcode_command(const std::string& line);

// Validation macros
#define ASSERT_VALID_GCODE(filename) \
    do { \
        auto result = turbo_snail::testing::validate_gcode_file(filename); \
        ASSERT_TRUE(result.is_valid) << "G-code file is not valid: " << filename; \
    } while(0)

#define ASSERT_VALID_GCODE_WITH_PARAMS(filename, params) \
    do { \
        auto result = turbo_snail::testing::validate_gcode_file(filename, params); \
        ASSERT_TRUE(result.is_valid) << "G-code file is not valid: " << filename; \
    } while(0)

#define EXPECT_GCODE_HAS_MOVEMENT(filename) \
    do { \
        auto result = turbo_snail::testing::validate_gcode_file(filename); \
        EXPECT_TRUE(result.has_movement) << "G-code file has no movement commands: " << filename; \
    } while(0)

#define EXPECT_GCODE_HAS_EXTRUSION(filename) \
    do { \
        auto result = turbo_snail::testing::validate_gcode_file(filename); \
        EXPECT_TRUE(result.has_extrusion) << "G-code file has no extrusion commands: " << filename; \
    } while(0)

#define EXPECT_GCODE_HAS_TEMPERATURE(filename) \
    do { \
        auto result = turbo_snail::testing::validate_gcode_file(filename); \
        EXPECT_TRUE(result.has_temperature_control) << "G-code file has no temperature commands: " << filename; \
    } while(0)

#define EXPECT_GCODE_LINE_COUNT(filename, expected_lines, tolerance_percent) \
    do { \
        auto result = turbo_snail::testing::validate_gcode_file(filename); \
        int tolerance = static_cast<int>(expected_lines * tolerance_percent / 100.0); \
        EXPECT_NEAR(result.total_lines, expected_lines, tolerance) \
            << "G-code file line count mismatch: " << filename; \
    } while(0)

// Predefined validation parameter sets
namespace gcode_validation {
    const GCodeValidationParams DEFAULT_PARAMS = {
        true,   // require_extrusion
        true,   // require_temperature_control
        true,   // require_proper_header
        true,   // require_proper_footer
        300.0,  // max_coordinate_range
        300.0,  // max_temperature
        200.0,  // max_feed_rate
        1.0     // min_feed_rate
    };

    const GCodeValidationParams RELAXED_PARAMS = {
        false,  // require_extrusion
        false,  // require_temperature_control
        false,  // require_proper_header
        false,  // require_proper_footer
        300.0,  // max_coordinate_range
        300.0,  // max_temperature
        200.0,  // max_feed_rate
        1.0     // min_feed_rate
    };

    const GCodeValidationParams STRICT_PARAMS = {
        true,   // require_extrusion
        true,   // require_temperature_control
        true,   // require_proper_header
        true,   // require_proper_footer
        200.0,  // max_coordinate_range
        250.0,  // max_temperature
        150.0,  // max_feed_rate
        5.0     // min_feed_rate
    };
}

} // namespace testing
} // namespace turbo_snail

#endif // TURBOSNAIL_GCODE_VALIDATOR_HPP