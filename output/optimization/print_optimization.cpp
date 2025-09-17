#include "print_optimization.hpp"
#include <algorithm>
#include <numeric>
#include <random>
#include <cmath>
#include <fstream>
#include <sstream>

namespace TurboSnail {

// Performance optimization: Static default profile definition
const PrintOptimizer::PrinterProfile PrintOptimizer::kDefaultProfile = []() {
    PrintOptimizer::PrinterProfile profile;
    profile.capabilities = {
        {"color", "true"},
        {"duplex", "true"},
        {"high_quality", "true"},
        {"max_resolution", "1200"}
    };
    profile.ink_costs = {
        {"black", 0.05},
        {"cyan", 0.08},
        {"magenta", 0.08},
        {"yellow", 0.08}
    };
    profile.paper_costs = {
        {"A4", 0.01},
        {"A3", 0.02},
        {"Letter", 0.01}
    };
    profile.supported_resolutions = {150, 300, 600, 1200};
    profile.supported_color_modes = {
        ColorMode::COLOR,
        ColorMode::GRAYSCALE,
        ColorMode::MONOCHROME
    };
    profile.last_updated = std::chrono::system_clock::now();
    return profile;
}();

PrintOptimizer::PrintOptimizer() = default;
PrintOptimizer::~PrintOptimizer() {
    stop_optimization();
}

bool PrintOptimizer::initialize() {
    std::unique_lock<std::shared_mutex> lock(optimization_mutex_);

    // Initialize default weights
    weights_.quality = 0.5;
    weights_.speed = 0.3;
    weights_.cost = 0.2;

    // Load existing printer profiles
    load_printer_profiles();

    return true;
}

bool PrintOptimizer::start_optimization() {
    std::unique_lock<std::shared_mutex> lock(optimization_mutex_);

    if (is_running_) {
        return true;
    }

    is_running_ = true;
    optimization_thread_ = std::thread(&PrintOptimizer::optimization_worker, this);

    return true;
}

bool PrintOptimizer::stop_optimization() {
    std::unique_lock<std::shared_mutex> lock(optimization_mutex_);

    if (!is_running_) {
        return true;
    }

    is_running_ = false;
    if (optimization_thread_.joinable()) {
        optimization_thread_.join();
    }

    save_printer_profiles();
    return true;
}

// Performance optimization: Efficient profile lookup
const PrintOptimizer::PrinterProfile& PrintOptimizer::get_profile(const std::string& printer_id) const {
    std::unique_lock<std::shared_mutex> lock(optimization_mutex_);

    auto it = printer_profiles_.find(printer_id);
    return it != printer_profiles_.end() ? it->second : kDefaultProfile;
}

OptimizationSuggestion PrintOptimizer::optimize_for_print(
    const std::vector<PageContent>& pages,
    const PrintParameters& user_params,
    OptimizationType optimization_type) {

    std::unique_lock<std::shared_mutex> lock(optimization_mutex_);

    // Analyze page content for better optimization
    std::vector<PageContent> analyzed_pages;
    analyzed_pages.reserve(pages.size());
    for (const auto& page : pages) {
        analyzed_pages.push_back(analyze_page_content(page));
    }

    // Get printer profile efficiently using static default
    std::string printer_id = "default";
    const auto& profile = get_profile(printer_id);

    // Generate optimization based on type
    OptimizationSuggestion suggestion;
    switch (optimization_type) {
        case OptimizationType::QUALITY:
            suggestion = optimize_for_quality(analyzed_pages, user_params);
            break;
        case OptimizationType::SPEED:
            suggestion = optimize_for_speed(analyzed_pages, user_params);
            break;
        case OptimizationType::COST:
            suggestion = optimize_for_cost(analyzed_pages, user_params);
            break;
        case OptimizationType::BALANCED:
            suggestion = optimize_balanced(analyzed_pages, user_params);
            break;
    }

    // Calculate metrics for the suggestion
    suggestion.metrics = calculate_metrics_internal(analyzed_pages, suggestion.optimized_params, profile);
    suggestion.reasoning = generate_reasoning(suggestion);
    suggestion.benefits = identify_benefits(user_params, suggestion.optimized_params);
    suggestion.tradeoffs = identify_tradeoffs(user_params, suggestion.optimized_params);

    return suggestion;
}

std::vector<OptimizationSuggestion> PrintOptimizer::get_multiple_suggestions(
    const std::vector<PageContent>& pages,
    const PrintParameters& user_params) {

    std::vector<OptimizationSuggestion> suggestions;

    suggestions.push_back(optimize_for_print(pages, user_params, OptimizationType::QUALITY));
    suggestions.push_back(optimize_for_print(pages, user_params, OptimizationType::SPEED));
    suggestions.push_back(optimize_for_print(pages, user_params, OptimizationType::COST));
    suggestions.push_back(optimize_for_print(pages, user_params, OptimizationType::BALANCED));

    // Sort by improvement score
    std::sort(suggestions.begin(), suggestions.end(),
              [](const OptimizationSuggestion& a, const OptimizationSuggestion& b) {
                  return a.improvement_score > b.improvement_score;
              });

    return suggestions;
}

OptimizationMetrics PrintOptimizer::calculate_metrics(
    const std::vector<PageContent>& pages,
    const PrintParameters& params) {

    std::unique_lock<std::shared_mutex> lock(optimization_mutex_);

    auto profile_it = printer_profiles_.find("default");
    if (profile_it == printer_profiles_.end()) {
        return OptimizationMetrics{};
    }

    return calculate_metrics_internal(pages, params, profile_it->second);
}

void PrintOptimizer::set_optimization_preferences(
    OptimizationType type,
    double quality_weight,
    double speed_weight,
    double cost_weight) {

    std::unique_lock<std::shared_mutex> lock(optimization_mutex_);

    current_optimization_type_ = type;
    weights_.quality = quality_weight;
    weights_.speed = speed_weight;
    weights_.cost = cost_weight;

    // Normalize weights
    double total = weights_.quality + weights_.speed + weights_.cost;
    if (total > 0) {
        weights_.quality /= total;
        weights_.speed /= total;
        weights_.cost /= total;
    }
}

void PrintOptimizer::add_printer_profile(
    const std::string& printer_id,
    const std::map<std::string, std::string>& capabilities,
    const std::map<std::string, double>& costs) {

    std::unique_lock<std::shared_mutex> lock(optimization_mutex_);

    PrinterProfile profile;
    profile.capabilities = capabilities;
    profile.ink_costs = costs;
    profile.last_updated = std::chrono::system_clock::now();

    printer_profiles_[printer_id] = profile;
}

void PrintOptimizer::update_ink_usage_data(
    const std::string& printer_id,
    const std::map<std::string, double>& usage_data) {

    std::unique_lock<std::shared_mutex> lock(optimization_mutex_);

    update_profile_from_usage(printer_id, usage_data);
}

std::string PrintOptimizer::generate_optimization_report(const OptimizationSuggestion& suggestion) {
    std::stringstream report;

    report << "Print Optimization Report\n";
    report << "==========================\n\n";

    report << "Optimization Type: " << static_cast<int>(current_optimization_type_) << "\n";
    report << "Improvement Score: " << suggestion.improvement_score << "\n\n";

    report << "Optimized Parameters:\n";
    report << "  Resolution: " << suggestion.optimized_params.resolution_dpi << " DPI\n";
    report << "  Color Mode: " << static_cast<int>(suggestion.optimized_params.color_mode) << "\n";
    report << "  Quality: " << static_cast<int>(suggestion.optimized_params.quality) << "\n";
    report << "  Duplex: " << (suggestion.optimized_params.duplex ? "Yes" : "No") << "\n";
    report << "  Copies: " << suggestion.optimized_params.copies << "\n\n";

    report << "Estimated Metrics:\n";
    report << "  Time: " << suggestion.metrics.estimated_time_seconds << " seconds\n";
    report << "  Cost: $" << suggestion.metrics.estimated_cost << "\n";
    report << "  Ink Coverage: " << suggestion.metrics.estimated_ink_coverage_percent << "%\n";
    report << "  Quality Score: " << suggestion.metrics.quality_score << "\n";
    report << "  Efficiency Score: " << suggestion.metrics.efficiency_score << "\n\n";

    report << "Reasoning:\n" << suggestion.reasoning << "\n\n";

    report << "Benefits:\n";
    for (const auto& benefit : suggestion.benefits) {
        report << "  - " << benefit << "\n";
    }

    report << "\nTradeoffs:\n";
    for (const auto& tradeoff : suggestion.tradeoffs) {
        report << "  - " << tradeoff << "\n";
    }

    return report.str();
}

std::vector<std::string> PrintOptimizer::get_optimization_tips(const std::vector<PageContent>& pages) {
    std::vector<std::string> tips;

    // Analyze content patterns
    bool has_text_heavy = false;
    bool has_images = false;
    bool has_photos = false;

    for (const auto& page : pages) {
        if (page.is_text_heavy) has_text_heavy = true;
        if (page.image_coverage_percent > 0) has_images = true;
        if (page.is_photo) has_photos = true;
    }

    // Generate tips based on content
    if (has_text_heavy) {
        tips.push_back("For text-heavy documents, consider using grayscale or monochrome to save ink");
        tips.push_back("Draft quality is often sufficient for text documents");
    }

    if (has_images) {
        tips.push_back("For documents with images, use 300-600 DPI for good quality");
        tips.push_back("Consider color mode only if images contain important color information");
    }

    if (has_photos) {
        tips.push_back("For photos, use high quality (600-1200 DPI) and color mode");
        tips.push_back("Photo paper may improve output quality significantly");
    }

    // General tips
    tips.push_back("Enable duplex printing for multi-page documents to save paper");
    tips.push_back("Use print preview to avoid unnecessary pages");
    tips.push_back("Consider scaling to fit page to avoid clipping content");

    return tips;
}

void PrintOptimizer::optimization_worker() {
    while (is_running_) {
        {
            std::unique_lock<std::shared_mutex> lock(optimization_mutex_);

            // Periodic optimization tasks
            profile_updater();
        }

        std::this_thread::sleep_for(optimization_interval_);
    }
}

void PrintOptimizer::profile_updater() {
    auto now = std::chrono::system_clock::now();

    for (auto& [printer_id, profile] : printer_profiles_) {
        auto time_since_update = now - profile.last_updated;
        if (time_since_update > profile_update_interval_) {
            // Update profile with learned patterns
            // This could involve machine learning or statistical analysis
            profile.last_updated = now;
        }
    }
}

PageContent PrintOptimizer::analyze_page_content(const PageContent& page) {
    PageContent analyzed = page;

    // Calculate content complexity
    analyzed.text_coverage_percent = calculate_content_complexity(page);

    // Determine if page is text-heavy
    analyzed.is_text_heavy = analyzed.text_coverage_percent > 70.0;

    // Determine if page contains photos
    analyzed.is_photo = page.content_type == "IMAGE" &&
                      (page.image_coverage_percent > 50.0 && page.text_coverage_percent < 20.0);

    // Determine if page is graphic-heavy
    analyzed.is_graphic = !analyzed.is_text_heavy && !analyzed.is_photo &&
                         page.image_coverage_percent > 30.0;

    return analyzed;
}

double PrintOptimizer::calculate_content_complexity(const PageContent& page) {
    double complexity = 0.0;

    // Text content complexity
    if (!page.text_content.empty()) {
        complexity += 50.0; // Base text contribution
        // Add complexity for longer text
        complexity += std::min(page.text_content.length() / 100.0, 30.0);
    }

    // Image content complexity
    if (page.image_coverage_percent > 0) {
        complexity += page.image_coverage_percent * 0.8;
    }

    return std::min(complexity, 100.0);
}

double PrintOptimizer::calculate_ink_coverage(const PageContent& page, const PrintParameters& params) {
    double coverage = 0.0;

    if (params.color_mode == ColorMode::MONOCHROME) {
        // Only black ink
        coverage = page.text_coverage_percent * 0.1 + page.image_coverage_percent * 0.3;
    } else if (params.color_mode == ColorMode::GRAYSCALE) {
        // Grayscale uses less color ink
        coverage = page.text_coverage_percent * 0.15 + page.image_coverage_percent * 0.4;
    } else {
        // Full color
        coverage = page.text_coverage_percent * 0.2 + page.image_coverage_percent * 0.6;

        if (page.is_photo) {
            coverage *= 1.5; // Photos use more ink
        }
    }

    // Adjust for resolution
    double resolution_factor = params.resolution_dpi / 300.0;
    coverage *= std::sqrt(resolution_factor);

    return std::min(coverage, 100.0);
}

OptimizationSuggestion PrintOptimizer::optimize_for_quality(
    const std::vector<PageContent>& pages,
    const PrintParameters& user_params) {

    OptimizationSuggestion suggestion;
    suggestion.optimized_params = user_params;

    // Maximize resolution
    suggestion.optimized_params.resolution_dpi = 1200;
    suggestion.optimized_params.quality = PrintQuality::MAXIMUM;

    // Use best color mode
    bool has_color_content = false;
    for (const auto& page : pages) {
        if (page.image_coverage_percent > 0 || page.is_photo) {
            has_color_content = true;
            break;
        }
    }

    if (has_color_content) {
        suggestion.optimized_params.color_mode = ColorMode::COLOR;
    } else {
        suggestion.optimized_params.color_mode = ColorMode::GRAYSCALE;
    }

    suggestion.optimized_params.fit_to_page = true;
    suggestion.optimized_params.auto_rotate = true;

    return suggestion;
}

OptimizationSuggestion PrintOptimizer::optimize_for_speed(
    const std::vector<PageContent>& pages,
    const PrintParameters& user_params) {

    OptimizationSuggestion suggestion;
    suggestion.optimized_params = user_params;

    // Minimize resolution for speed
    suggestion.optimized_params.resolution_dpi = 150;
    suggestion.optimized_params.quality = PrintQuality::DRAFT;

    // Use fastest color mode
    suggestion.optimized_params.color_mode = ColorMode::MONOCHROME;

    // Disable time-consuming features
    suggestion.optimized_params.fit_to_page = false;
    suggestion.optimized_params.auto_rotate = false;
    suggestion.optimized_params.duplex = false;

    return suggestion;
}

OptimizationSuggestion PrintOptimizer::optimize_for_cost(
    const std::vector<PageContent>& pages,
    const PrintParameters& user_params) {

    OptimizationSuggestion suggestion;
    suggestion.optimized_params = user_params;

    // Use efficient resolution
    suggestion.optimized_params.resolution_dpi = 300;
    suggestion.optimized_params.quality = PrintQuality::NORMAL;

    // Save ink with monochrome
    suggestion.optimized_params.color_mode = ColorMode::MONOCHROME;

    // Save paper with duplex
    suggestion.optimized_params.duplex = true;

    // Optimize other settings
    suggestion.optimized_params.fit_to_page = true;
    suggestion.optimized_params.auto_rotate = true;

    return suggestion;
}

OptimizationSuggestion PrintOptimizer::optimize_balanced(
    const std::vector<PageContent>& pages,
    const PrintParameters& user_params) {

    OptimizationSuggestion suggestion;
    suggestion.optimized_params = user_params;

    // Analyze content to make balanced decisions
    bool has_photos = false;
    bool is_text_heavy = true;

    for (const auto& page : pages) {
        if (page.is_photo) has_photos = true;
        if (!page.is_text_heavy) is_text_heavy = false;
    }

    // Balanced resolution
    if (has_photos) {
        suggestion.optimized_params.resolution_dpi = 600;
        suggestion.optimized_params.quality = PrintQuality::HIGH;
    } else {
        suggestion.optimized_params.resolution_dpi = 300;
        suggestion.optimized_params.quality = PrintQuality::NORMAL;
    }

    // Balanced color mode
    if (has_photos) {
        suggestion.optimized_params.color_mode = ColorMode::COLOR;
    } else if (is_text_heavy) {
        suggestion.optimized_params.color_mode = ColorMode::GRAYSCALE;
    } else {
        suggestion.optimized_params.color_mode = ColorMode::MONOCHROME;
    }

    // Enable efficient features
    suggestion.optimized_params.duplex = pages.size() > 1;
    suggestion.optimized_params.fit_to_page = true;
    suggestion.optimized_params.auto_rotate = true;

    return suggestion;
}

double PrintOptimizer::estimate_print_time(
    const std::vector<PageContent>& pages,
    const PrintParameters& params,
    const PrinterProfile& profile) {

    double base_time_per_page = 5.0; // Base time in seconds

    // Adjust for resolution
    double resolution_factor = params.resolution_dpi / 300.0;
    base_time_per_page *= std::pow(resolution_factor, 0.5);

    // Adjust for quality
    switch (params.quality) {
        case PrintQuality::DRAFT: base_time_per_page *= 0.5; break;
        case PrintQuality::NORMAL: base_time_per_page *= 1.0; break;
        case PrintQuality::HIGH: base_time_per_page *= 1.5; break;
        case PrintQuality::PHOTO: base_time_per_page *= 2.0; break;
        case PrintQuality::MAXIMUM: base_time_per_page *= 3.0; break;
    }

    // Adjust for color mode
    if (params.color_mode == ColorMode::COLOR) {
        base_time_per_page *= 1.3;
    }

    // Calculate total time
    double total_time = base_time_per_page * pages.size() * params.copies;

    // Add duplex time
    if (params.duplex && pages.size() > 1) {
        total_time *= 1.1; // 10% overhead for duplex
    }

    return total_time;
}

double PrintOptimizer::estimate_print_cost(
    const std::vector<PageContent>& pages,
    const PrintParameters& params,
    const PrinterProfile& profile) {

    double total_cost = 0.0;

    // Calculate ink cost
    double total_ink_coverage = 0.0;
    for (const auto& page : pages) {
        total_ink_coverage += calculate_ink_coverage(page, params);
    }

    double avg_ink_coverage = total_ink_coverage / pages.size();
    double ink_cost_per_page = 0.0;

    if (params.color_mode == ColorMode::MONOCHROME) {
        ink_cost_per_page = (avg_ink_coverage / 100.0) * profile.ink_costs["black"];
    } else {
        // Estimate color ink usage
        ink_cost_per_page = (avg_ink_coverage / 100.0) *
                           (profile.ink_costs["black"] +
                            profile.ink_costs["cyan"] +
                            profile.ink_costs["magenta"] +
                            profile.ink_costs["yellow"]) / 4.0;
    }

    // Add paper cost
    double paper_cost_per_page = 0.01; // Default paper cost
    auto paper_it = profile.paper_costs.find(params.paper_size);
    if (paper_it != profile.paper_costs.end()) {
        paper_cost_per_page = paper_it->second;
    }

    // Calculate total cost
    total_cost = (ink_cost_per_page + paper_cost_per_page) * pages.size() * params.copies;

    return total_cost;
}

void PrintOptimizer::load_printer_profiles() {
    // Implementation would load from persistent storage
    // For now, we'll use the default profile created earlier
}

void PrintOptimizer::save_printer_profiles() {
    // Implementation would save to persistent storage
}

void PrintOptimizer::update_profile_from_usage(
    const std::string& printer_id,
    const std::map<std::string, double>& usage_data) {

    auto it = printer_profiles_.find(printer_id);
    if (it != printer_profiles_.end()) {
        // Update profile with actual usage data
        // This could involve machine learning to improve predictions
        it->second.last_updated = std::chrono::system_clock::now();
    }
}

std::string PrintOptimizer::generate_reasoning(const OptimizationSuggestion& suggestion) {
    std::stringstream reasoning;

    reasoning << "Optimization selected based on ";

    switch (current_optimization_type_) {
        case OptimizationType::QUALITY:
            reasoning << "maximum quality requirements";
            break;
        case OptimizationType::SPEED:
            reasoning << "fastest printing speed";
            break;
        case OptimizationType::COST:
            reasoning << "cost efficiency";
            break;
        case OptimizationType::BALANCED:
            reasoning << "balanced approach considering quality, speed, and cost";
            break;
    }

    reasoning << ". The parameters are optimized to ";

    if (suggestion.optimized_params.resolution_dpi > 600) {
        reasoning << "provide high-resolution output ";
    } else if (suggestion.optimized_params.resolution_dpi < 300) {
        reasoning << "minimize processing time ";
    } else {
        reasoning << "balance quality and speed ";
    }

    if (suggestion.optimized_params.color_mode == ColorMode::MONOCHROME) {
        reasoning << "while conserving ink usage";
    } else {
        reasoning << "while maintaining color accuracy";
    }

    return reasoning.str();
}

std::vector<std::string> PrintOptimizer::identify_benefits(
    const PrintParameters& original,
    const PrintParameters& optimized) {

    std::vector<std::string> benefits;

    if (optimized.resolution_dpi > original.resolution_dpi) {
        benefits.push_back("Higher resolution for better print quality");
    } else if (optimized.resolution_dpi < original.resolution_dpi) {
        benefits.push_back("Lower resolution for faster printing");
    }

    if (optimized.color_mode == ColorMode::MONOCHROME && original.color_mode != ColorMode::MONOCHROME) {
        benefits.push_back("Reduced ink consumption with monochrome printing");
    }

    if (optimized.duplex && !original.duplex) {
        benefits.push_back("Paper savings with duplex printing");
    }

    if (optimized.quality == PrintQuality::DRAFT && original.quality != PrintQuality::DRAFT) {
        benefits.push_back("Faster printing with draft quality");
    }

    return benefits;
}

std::vector<std::string> PrintOptimizer::identify_tradeoffs(
    const PrintParameters& original,
    const PrintParameters& optimized) {

    std::vector<std::string> tradeoffs;

    if (optimized.resolution_dpi < original.resolution_dpi) {
        tradeoffs.push_back("Slightly reduced print quality");
    }

    if (optimized.color_mode == ColorMode::MONOCHROME && original.color_mode != ColorMode::MONOCHROME) {
        tradeoffs.push_back("Loss of color information");
    }

    if (!optimized.duplex && original.duplex) {
        tradeoffs.push_back("Increased paper usage");
    }

    if (optimized.quality == PrintQuality::DRAFT && original.quality != PrintQuality::DRAFT) {
        tradeoffs.push_back("Reduced print quality for speed");
    }

    return tradeoffs;
}

}