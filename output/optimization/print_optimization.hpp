#pragma once

#include <vector>
#include <string>
#include <memory>
#include <map>
#include <unordered_map>
#include <chrono>
#include <mutex>
#include <atomic>
#include <thread>
#include <condition_variable>
#include <algorithm>
#include <cmath>
#include <queue>
#include <variant>

namespace TurboSnail {

enum class OptimizationType {
    QUALITY,
    SPEED,
    COST,
    BALANCED
};

enum class ColorMode {
    COLOR,
    GRAYSCALE,
    MONOCHROME,
    AUTOMATIC
};

enum class PrintQuality {
    DRAFT,
    NORMAL,
    HIGH,
    PHOTO,
    MAXIMUM
};

struct PrintParameters {
    int resolution_dpi{300};
    ColorMode color_mode{ColorMode::AUTOMATIC};
    PrintQuality quality{PrintQuality::NORMAL};
    bool duplex{false};
    bool collate{true};
    int copies{1};
    std::string paper_size{"A4"};
    std::string paper_type{"PLAIN"};
    std::string orientation{"PORTRAIT"};
    int brightness{100};
    int contrast{100};
    bool fit_to_page{true};
    bool auto_rotate{true};
    std::map<std::string, std::string> custom_settings;
};

struct OptimizationMetrics {
    double estimated_time_seconds{0.0};
    double estimated_cost{0.0};
    double estimated_ink_coverage_percent{0.0};
    double estimated_paper_usage{0.0};
    double quality_score{0.0};
    double efficiency_score{0.0};
    double environmental_impact{0.0};
};

struct PageContent {
    int width_pixels{0};
    int height_pixels{0};
    std::string content_type{"IMAGE"};
    std::vector<uint8_t> image_data;
    std::string text_content;
    double text_coverage_percent{0.0};
    double image_coverage_percent{0.0};
    bool is_photo{false};
    bool is_text_heavy{false};
    bool is_graphic{false};
};

struct OptimizationSuggestion {
    PrintParameters optimized_params;
    OptimizationMetrics metrics;
    std::string reasoning;
    double improvement_score{0.0};
    std::vector<std::string> benefits;
    std::vector<std::string> tradeoffs;
};

class PrintOptimizer {
public:
    PrintOptimizer();
    ~PrintOptimizer();

private:
    // Performance optimization: Static default profile to avoid recreation
    static const PrinterProfile kDefaultProfile;

    // Performance optimization: Helper method for efficient profile lookup
    const PrinterProfile& get_profile(const std::string& printer_id) const;

    bool initialize();
    bool start_optimization();
    bool stop_optimization();

    OptimizationSuggestion optimize_for_print(const std::vector<PageContent>& pages,
                                              const PrintParameters& user_params,
                                              OptimizationType optimization_type = OptimizationType::BALANCED);

    std::vector<OptimizationSuggestion> get_multiple_suggestions(const std::vector<PageContent>& pages,
                                                                const PrintParameters& user_params);

    OptimizationMetrics calculate_metrics(const std::vector<PageContent>& pages,
                                        const PrintParameters& params);

    void set_optimization_preferences(OptimizationType type, double quality_weight = 0.5,
                                    double speed_weight = 0.3, double cost_weight = 0.2);

    void add_printer_profile(const std::string& printer_id,
                            const std::map<std::string, std::string>& capabilities,
                            const std::map<std::string, double>& costs);

    void update_ink_usage_data(const std::string& printer_id,
                              const std::map<std::string, double>& usage_data);

    std::string generate_optimization_report(const OptimizationSuggestion& suggestion);
    std::vector<std::string> get_optimization_tips(const std::vector<PageContent>& pages);

private:
    struct PrinterProfile {
        std::map<std::string, std::string> capabilities;
        std::map<std::string, double> ink_costs;
        std::map<std::string, double> paper_costs;
        std::map<std::string, double> performance_metrics;
        std::vector<int> supported_resolutions;
        std::vector<ColorMode> supported_color_modes;
        std::chrono::system_clock::time_point last_updated;
    };

    struct OptimizationWeights {
        double quality{0.5};
        double speed{0.3};
        double cost{0.2};
    };

    mutable std::shared_mutex optimization_mutex_;
    std::atomic<bool> is_running_{false};
    std::thread optimization_thread_;

    std::unordered_map<std::string, PrinterProfile> printer_profiles_;
    OptimizationWeights weights_;
    OptimizationType current_optimization_type_{OptimizationType::BALANCED};

    std::chrono::seconds optimization_interval_{60};
    std::chrono::hours profile_update_interval_{24};

    void optimization_worker();
    void profile_updater();

    OptimizationSuggestion optimize_for_quality(const std::vector<PageContent>& pages,
                                              const PrintParameters& user_params);

    OptimizationSuggestion optimize_for_speed(const std::vector<PageContent>& pages,
                                            const PrintParameters& user_params);

    OptimizationSuggestion optimize_for_cost(const std::vector<PageContent>& pages,
                                           const PrintParameters& user_params);

    OptimizationSuggestion optimize_balanced(const std::vector<PageContent>& pages,
                                           const PrintParameters& user_params);

    PageContent analyze_page_content(const PageContent& page);
    double calculate_content_complexity(const PageContent& page);
    double calculate_ink_coverage(const PageContent& page, const PrintParameters& params);

    double estimate_print_time(const std::vector<PageContent>& pages,
                             const PrintParameters& params,
                             const PrinterProfile& profile);

    double estimate_print_cost(const std::vector<PageContent>& pages,
                             const PrintParameters& params,
                             const PrinterProfile& profile);

    double estimate_quality_score(const std::vector<PageContent>& pages,
                                const PrintParameters& params,
                                const PrinterProfile& profile);

    PrintParameters suggest_optimal_parameters(const std::vector<PageContent>& pages,
                                             const PrintParameters& user_params,
                                             OptimizationType type);

    std::vector<PrintParameters> generate_parameter_variants(const PrintParameters& base_params);

    OptimizationMetrics calculate_metrics_internal(const std::vector<PageContent>& pages,
                                                const PrintParameters& params,
                                                const PrinterProfile& profile);

    double calculate_efficiency_score(const OptimizationMetrics& metrics);
    double calculate_environmental_impact(const OptimizationMetrics& metrics);

    std::string generate_reasoning(const OptimizationSuggestion& suggestion);
    std::vector<std::string> identify_benefits(const PrintParameters& original,
                                             const PrintParameters& optimized);
    std::vector<std::string> identify_tradeoffs(const PrintParameters& original,
                                              const PrintParameters& optimized);

    void load_printer_profiles();
    void save_printer_profiles();
    void update_profile_from_usage(const std::string& printer_id,
                                 const std::map<std::string, double>& usage_data);

    bool is_parameter_combination_valid(const PrintParameters& params,
                                       const PrinterProfile& profile);

    double calculate_improvement_score(const OptimizationMetrics& original,
                                     const OptimizationMetrics& optimized);
};

}