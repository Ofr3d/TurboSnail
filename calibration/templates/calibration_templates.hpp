#pragma once

#include "../calibration_system.hpp"
#include <map>
#include <vector>
#include <string>

namespace turbo_snail::calibration::templates {

// Template categories
enum class TemplateCategory {
    QUICK,           // Quick and simple calibrations
    STANDARD,        // Standard comprehensive calibrations
    PRECISION,       // High-precision calibrations
    PROFESSIONAL,    // Professional-grade calibrations
    AUTOMATED,       // Fully automated calibrations
    CUSTOM           // User-defined templates
};

// Template difficulty levels
enum class DifficultyLevel {
    BEGINNER,        // Suitable for beginners
    INTERMEDIATE,    // Requires some experience
    ADVANCED,        // Requires technical knowledge
    EXPERT           // For expert users
};

// Time estimates for calibrations
struct TimeEstimate {
    int minimum_minutes;
    int typical_minutes;
    int maximum_minutes;
    std::string description;
};

// Template metadata
struct TemplateMetadata {
    std::string id;
    std::string name;
    std::string description;
    TemplateCategory category;
    DifficultyLevel difficulty;
    TimeEstimate time_estimate;
    std::vector<std::string> supported_printer_types;
    std::vector<std::string> required_capabilities;
    std::vector<std::string> prerequisites;
    std::string author;
    std::string version;
    std::string last_updated;
    double user_rating;
    int usage_count;
    bool is_recommended;
    std::vector<std::string> tags;
};

// Calibration template
class CalibrationTemplate {
public:
    CalibrationTemplate(const TemplateMetadata& metadata);
    virtual ~CalibrationTemplate() = default;

    // Template information
    const TemplateMetadata& get_metadata() const;
    std::string get_id() const;
    std::string get_name() const;
    std::string get_description() const;
    TemplateCategory get_category() const;
    DifficultyLevel get_difficulty() const;
    TimeEstimate get_time_estimate() const;

    // Template validation
    bool is_compatible_with_printer(const std::string& printer_model) const;
    bool has_required_capabilities(const std::vector<std::string>& capabilities) const;
    bool meets_prerequisites(const std::map<std::string, bool>& prerequisites) const;

    // Parameter generation
    virtual CalibrationParameters generate_parameters(
        const std::map<std::string, std::string>& user_preferences = {}) const = 0;

    // Template execution
    virtual std::vector<CalibrationType> get_calibration_sequence() const = 0;
    virtual bool supports_parallel_execution() const = 0;
    virtual bool requires_user_supervision() const = 0;

    // Recommendations
    virtual std::vector<std::string> get_preparation_instructions() const = 0;
    virtual std::vector<std::string> get_safety_warnings() const = 0;
    virtual std::vector<std::string> get_troubleshooting_tips() const = 0;

    // Results interpretation
    virtual std::string interpret_results(const std::vector<CalibrationResult>& results) const = 0;
    virtual bool are_results_satisfactory(const std::vector<CalibrationResult>& results) const = 0;

protected:
    TemplateMetadata metadata_;

    // Helper methods
    void add_tag(const std::string& tag);
    void add_supported_printer(const std::string& printer_model);
    void add_required_capability(const std::string& capability);
    void add_prerequisite(const std::string& prerequisite);
    void update_metadata(const std::string& key, const std::string& value);
};

// Pre-defined calibration templates

// Quick bed leveling template
class QuickBedLevelingTemplate : public CalibrationTemplate {
public:
    QuickBedLevelingTemplate();

    CalibrationParameters generate_parameters(
        const std::map<std::string, std::string>& user_preferences = {}) const override;

    std::vector<CalibrationType> get_calibration_sequence() const override;
    bool supports_parallel_execution() const override;
    bool requires_user_supervision() const override;

    std::vector<std::string> get_preparation_instructions() const override;
    std::vector<std::string> get_safety_warnings() const override;
    std::vector<std::string> get_troubleshooting_tips() const override;

    std::string interpret_results(const std::vector<CalibrationResult>& results) const override;
    bool are_results_satisfactory(const std::vector<CalibrationResult>& results) const override;
};

// Comprehensive system calibration template
class ComprehensiveSystemTemplate : public CalibrationTemplate {
public:
    ComprehensiveSystemTemplate();

    CalibrationParameters generate_parameters(
        const std::map<std::string, std::string>& user_preferences = {}) const override;

    std::vector<CalibrationType> get_calibration_sequence() const override;
    bool supports_parallel_execution() const override;
    bool requires_user_supervision() const override;

    std::vector<std::string> get_preparation_instructions() const override;
    std::vector<std::string> get_safety_warnings() const override;
    std::vector<std::string> get_troubleshooting_tips() const override;

    std::string interpret_results(const std::vector<CalibrationResult>& results) const override;
    bool are_results_satisfactory(const std::vector<CalibrationResult>& results) const override;
};

// Professional extruder optimization template
class ProfessionalExtruderTemplate : public CalibrationTemplate {
public:
    ProfessionalExtruderTemplate();

    CalibrationParameters generate_parameters(
        const std::map<std::string, std::string>& user_preferences = {}) const override;

    std::vector<CalibrationType> get_calibration_sequence() const override;
    bool supports_parallel_execution() const override;
    bool requires_user_supervision() const override;

    std::vector<std::string> get_preparation_instructions() const override;
    std::vector<std::string> get_safety_warnings() const override;
    std::vector<std::string> get_troubleshooting_tips() const override;

    std::string interpret_results(const std::vector<CalibrationResult>& results) const override;
    bool are_results_satisfactory(const std::vector<CalibrationResult>& results) const override;
};

// Advanced vibration calibration template
class AdvancedVibrationTemplate : public CalibrationTemplate {
public:
    AdvancedVibrationTemplate();

    CalibrationParameters generate_parameters(
        const std::map<std::string, std::string>& user_preferences = {}) const override;

    std::vector<CalibrationType> get_calibration_sequence() const override;
    bool supports_parallel_execution() const override;
    bool requires_user_supervision() const override;

    std::vector<std::string> get_preparation_instructions() const override;
    std::vector<std::string> get_safety_warnings() const override;
    std::vector<std::string> get_troubleshooting_tips() const override;

    std::string interpret_results(const std::vector<CalibrationResult>& results) const override;
    bool are_results_satisfactory(const std::vector<CalibrationResult>& results) const override;
};

// Multi-material calibration template
class MultiMaterialTemplate : public CalibrationTemplate {
public:
    MultiMaterialTemplate();

    CalibrationParameters generate_parameters(
        const std::map<std::string, std::string>& user_preferences = {}) const override;

    std::vector<CalibrationType> get_calibration_sequence() const override;
    bool supports_parallel_execution() const override;
    bool requires_user_supervision() const override;

    std::vector<std::string> get_preparation_instructions() const override;
    std::vector<std::string> get_safety_warnings() const override;
    std::vector<std::string> get_troubleshooting_tips() const override;

    std::string interpret_results(const std::vector<CalibrationResult>& results) const override;
    bool are_results_satisfactory(const std::vector<CalibrationResult>& results) const override;
};

// Automated maintenance template
class AutomatedMaintenanceTemplate : public CalibrationTemplate {
public:
    AutomatedMaintenanceTemplate();

    CalibrationParameters generate_parameters(
        const std::map<std::string, std::string>& user_preferences = {}) const override;

    std::vector<CalibrationType> get_calibration_sequence() const override;
    bool supports_parallel_execution() const override;
    bool requires_user_supervision() const override;

    std::vector<std::string> get_preparation_instructions() const override;
    std::vector<std::string> get_safety_warnings() const override;
    std::vector<std::string> get_troubleshooting_tips() const override;

    std::string interpret_results(const std::vector<CalibrationResult>& results) const override;
    bool are_results_satisfactory(const std::vector<CalibrationResult>& results) const override;
};

// Template manager
class TemplateManager {
public:
    static TemplateManager& instance();

    // Template registration
    bool register_template(std::unique_ptr<CalibrationTemplate> template_ptr);
    bool unregister_template(const std::string& template_id);
    std::vector<std::string> get_registered_template_ids() const;

    // Template retrieval
    std::shared_ptr<CalibrationTemplate> get_template(const std::string& template_id) const;
    std::vector<std::shared_ptr<CalibrationTemplate>> get_all_templates() const;
    std::vector<std::shared_ptr<CalibrationTemplate>> get_templates_by_category(TemplateCategory category) const;
    std::vector<std::shared_ptr<CalibrationTemplate>> get_templates_by_difficulty(DifficultyLevel difficulty) const;
    std::vector<std::shared_ptr<CalibrationTemplate>> get_recommended_templates() const;

    // Template search and filtering
    std::vector<std::shared_ptr<CalibrationTemplate>> search_templates(
        const std::string& query,
        const std::map<std::string, std::string>& filters = {}) const;

    std::vector<std::shared_ptr<CalibrationTemplate>> get_compatible_templates(
        const std::string& printer_model,
        const std::vector<std::string>& capabilities) const;

    // Template usage tracking
    bool record_template_usage(const std::string& template_id, const std::string& workflow_id);
    bool rate_template(const std::string& template_id, double rating);
    std::map<std::string, double> get_template_usage_statistics() const;
    std::vector<std::string> get_most_popular_templates(int count = 10) const;

    // Template management
    bool save_template_to_file(const std::string& template_id, const std::string& filepath) const;
    bool load_template_from_file(const std::string& filepath);
    bool create_custom_template(const TemplateMetadata& metadata,
                               const std::function<CalibrationParameters(const std::map<std::string, std::string>&)>& param_generator,
                               const std::function<std::vector<CalibrationType>()>& sequence_generator);

    // Template validation
    bool validate_template(const std::string& template_id) const;
    std::vector<std::string> get_template_issues(const std::string& template_id) const;
    bool is_template_deprecated(const std::string& template_id) const;

    // Template recommendations
    std::vector<std::shared_ptr<CalibrationTemplate>> get_recommended_templates_for_user(
        const std::string& user_id,
        const std::string& printer_model,
        const std::vector<std::string>& capabilities,
        const std::vector<CalibrationResult>& recent_results) const;

    // Template updates
    bool check_for_template_updates();
    bool update_template(const std::string& template_id);
    std::vector<std::string> get_available_updates() const;

private:
    TemplateManager() = default;

    // Template storage
    std::map<std::string, std::shared_ptr<CalibrationTemplate>> templates_;
    std::map<std::string, TemplateMetadata> template_metadata_;

    // Usage statistics
    struct TemplateUsage {
        std::string template_id;
        std::string workflow_id;
        std::chrono::system_clock::time_point usage_time;
        bool completed_successfully;
        double user_rating;
    };

    std::vector<TemplateUsage> usage_history_;
    std::map<std::string, int> usage_counts_;
    std::map<std::string, double> template_ratings_;

    // Helper methods
    void initialize_default_templates();
    void load_template_metadata();
    void save_template_metadata() const;
    void update_usage_statistics(const std::string& template_id);

    // Recommendation algorithm
    double calculate_template_relevance(const std::shared_ptr<CalibrationTemplate>& template_ptr,
                                       const std::string& printer_model,
                                       const std::vector<std::string>& capabilities,
                                       const std::vector<CalibrationResult>& recent_results) const;

    // Validation helpers
    bool validate_template_structure(const std::shared_ptr<CalibrationTemplate>& template_ptr) const;
    bool validate_template_parameters(const std::shared_ptr<CalibrationTemplate>& template_ptr) const;
    bool validate_template_sequence(const std::shared_ptr<CalibrationTemplate>& template_ptr) const;
};

// Template factory
class TemplateFactory {
public:
    static std::unique_ptr<CalibrationTemplate> create_template(TemplateCategory category,
                                                               const std::string& subtype = "");

    static std::vector<std::unique_ptr<CalibrationTemplate>> create_default_templates();
    static std::unique_ptr<CalibrationTemplate> create_custom_template(
        const TemplateMetadata& metadata,
        const std::function<CalibrationParameters(const std::map<std::string, std::string>&)>& param_generator,
        const std::function<std::vector<CalibrationType>()>& sequence_generator);
};

// Quick template creation functions
std::shared_ptr<CalibrationTemplate> create_quick_calibration_template(CalibrationType type);
std::shared_ptr<CalibrationTemplate> create_printer_specific_template(const std::string& printer_model);
std::shared_ptr<CalibrationTemplate> create_material_specific_template(const std::string& material_type);

} // namespace turbo_snail::calibration::templates