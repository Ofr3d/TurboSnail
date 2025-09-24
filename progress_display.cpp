/**
 * @file progress_display.cpp
 * @brief Implementation of progress display component
 */

#include "progress_display.hpp"
#include <imgui.h>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <thread>

#include "utils/logging.hpp"

namespace turbo_snail {

ProgressDisplay::ProgressDisplay()
    : is_active_(false), is_completed_(false), is_cancelled_(false),
      detailed_logging_(false), show_cancellation_button_(true),
      progress_update_interval_(0.1) {

    initialize_default_stages();
}

ProgressDisplay::~ProgressDisplay() {
    // Cleanup handled automatically
}

void ProgressDisplay::initialize(bool enable_detailed_logging) {
    detailed_logging_ = enable_detailed_logging;
    auto& logger = utils::Logger::instance();
    logger.info("⏱️ ProgressDisplay initialized");
}

void ProgressDisplay::initialize_default_stages() {
    stage_info_ = {
        {ProgressStage::FILE_LOADING, "Loading File", "Reading and parsing 3D model file", 0.2},
        {ProgressStage::MESH_PROCESSING, "Processing Mesh", "Analyzing and optimizing mesh geometry", 0.1},
        {ProgressStage::SLICE_PREPARATION, "Preparing Slice", "Setting up slicing parameters", 0.05},
        {ProgressStage::LAYER_GENERATION, "Generating Layers", "Creating slice layers", 0.3},
        {ProgressStage::INFILL_GENERATION, "Generating Infill", "Creating internal infill patterns", 0.2},
        {ProgressStage::SUPPORT_GENERATION, "Generating Supports", "Creating support structures", 0.1},
        {ProgressStage::GCODE_GENERATION, "Generating G-code", "Converting to printer commands", 0.05},
        {ProgressStage::EXPORTING, "Exporting", "Saving results to file", 0.05}
    };
}

void ProgressDisplay::start_operation(const std::string& operation_name, size_t total_items) {
    is_active_ = true;
    is_completed_ = false;
    is_cancelled_ = false;

    current_operation_name_ = operation_name;
    start_time_ = std::chrono::steady_clock::now();
    last_progress_update_ = start_time_;

    progress_info_.stage = ProgressStage::IDLE;
    progress_info_.progress = 0.0;
    progress_info_.current_task = "Starting " + operation_name;
    progress_info_.status_message = "Initializing...";
    progress_info_.error_message.clear();
    progress_info_.items_processed = 0;
    progress_info_.total_items = total_items;
    progress_info_.elapsed_time = 0.0;
    progress_info_.estimated_remaining = 0.0;

    if (detailed_logging_) {
        auto& logger = utils::Logger::instance();
        logger.info("🚀 Starting operation: " + operation_name);
        if (total_items > 0) {
            logger.info("   Total items: " + std::to_string(total_items));
        }
    }

    if (progress_callback_) {
        progress_callback_(progress_info_);
    }
}

void ProgressDisplay::update_progress(ProgressStage stage, double progress, const std::string& message) {
    if (!is_active_ || is_cancelled_) return;

    auto now = std::chrono::steady_clock::now();
    auto time_since_last_update = std::chrono::duration<double>(now - last_progress_update_).count();

    // Throttle progress updates to avoid excessive logging
    if (time_since_last_update < progress_update_interval_ && progress < 1.0) {
        return;
    }

    progress_info_.stage = stage;
    progress_info_.progress = std::clamp(progress, 0.0, 1.0);

    if (!message.empty()) {
        progress_info_.status_message = message;
    } else {
        progress_info_.status_message = get_stage_description(stage);
    }

    progress_info_.current_task = get_stage_name(stage);

    // Update timing
    progress_info_.elapsed_time = std::chrono::duration<double>(now - start_time_).count();

    // Estimate remaining time
    if (progress > 0.0 && progress < 1.0) {
        double total_estimated_time = progress_info_.elapsed_time / progress;
        progress_info_.estimated_remaining = total_estimated_time - progress_info_.elapsed_time;
    } else {
        progress_info_.estimated_remaining = 0.0;
    }

    last_progress_update_ = now;

    if (detailed_logging_) {
        log_progress(progress_info_);
    }

    if (progress_callback_) {
        progress_callback_(progress_info_);
    }
}

void ProgressDisplay::update_item_count(size_t items_processed) {
    if (!is_active_ || is_cancelled_) return;

    progress_info_.items_processed = items_processed;

    // Calculate progress based on item count if total is known
    if (progress_info_.total_items > 0) {
        double item_progress = static_cast<double>(items_processed) / static_cast<double>(progress_info_.total_items);
        update_progress(progress_info_.stage, item_progress);
    }
}

void ProgressDisplay::set_status_message(const std::string& message) {
    if (!is_active_ || is_cancelled_) return;

    progress_info_.status_message = message;

    if (detailed_logging_) {
        auto& logger = utils::Logger::instance();
        logger.info("📝 Status: " + message);
    }
}

void ProgressDisplay::set_error(const std::string& message) {
    progress_info_.error_message = message;
    progress_info_.stage = ProgressStage::ERROR;
    progress_info_.status_message = "Error: " + message;

    if (detailed_logging_) {
        auto& logger = utils::Logger::instance();
        logger.error("❌ Progress error: " + message);
    }

    if (progress_callback_) {
        progress_callback_(progress_info_);
    }
}

void ProgressDisplay::complete_operation(bool success) {
    if (!is_active_) return;

    is_active_ = false;
    is_completed_ = success;
    is_cancelled_ = false;

    auto now = std::chrono::steady_clock::now();
    progress_info_.elapsed_time = std::chrono::duration<double>(now - start_time_).count();

    if (success) {
        progress_info_.stage = ProgressStage::COMPLETED;
        progress_info_.progress = 1.0;
        progress_info_.status_message = "Operation completed successfully";
        progress_info_.estimated_remaining = 0.0;
    } else {
        progress_info_.stage = ProgressStage::ERROR;
        progress_info_.status_message = "Operation failed";
    }

    if (detailed_logging_) {
        auto& logger = utils::Logger::instance();
        if (success) {
            logger.info("✅ Operation completed successfully in " + format_time(progress_info_.elapsed_time));
        } else {
            logger.error("❌ Operation failed after " + format_time(progress_info_.elapsed_time));
        }
    }

    if (progress_callback_) {
        progress_callback_(progress_info_);
    }
}

void ProgressDisplay::cancel_operation() {
    if (!is_active_ || is_cancelled_) return;

    is_cancelled_ = true;
    is_active_ = false;
    is_completed_ = false;

    progress_info_.stage = ProgressStage::ERROR;
    progress_info_.status_message = "Operation cancelled by user";
    progress_info_.error_message = "Operation cancelled";

    if (detailed_logging_) {
        auto& logger = utils::Logger::instance();
        logger.info("⚠️ Operation cancelled by user after " + format_time(progress_info_.elapsed_time));
    }

    if (cancel_callback_) {
        cancel_callback_();
    }

    if (progress_callback_) {
        progress_callback_(progress_info_);
    }
}

void ProgressDisplay::render(float width, float height, bool force_show) {
    if (!force_show && !is_active_ && !is_completed_ && progress_info_.error_message.empty()) {
        return; // Don't show if not active and no errors
    }

    ImGui::BeginChild("ProgressDisplay", ImVec2(width, height), true);

    // Header
    if (is_active_) {
        ImGui::Text("🔄 %s", current_operation_name_.c_str());
    } else if (is_completed_) {
        ImGui::Text("✅ %s", current_operation_name_.c_str());
    } else if (is_cancelled_) {
        ImGui::Text("❌ %s", current_operation_name_.c_str());
    } else if (!progress_info_.error_message.empty()) {
        ImGui::Text("⚠️ Error");
    } else {
        ImGui::Text("⏱️ Progress");
    }

    ImGui::Separator();

    // Progress bar
    if (is_active_ || is_completed_) {
        double progress = calculate_overall_progress();
        ImVec2 progress_size = ImVec2(width - 20, 20);

        ImGui::ProgressBar(progress, progress_size, "");
        ImGui::SameLine();
        ImGui::Text("%.1f%%", progress * 100.0);
    }

    // Current task and status
    if (!progress_info_.current_task.empty()) {
        ImGui::Text("Task: %s", progress_info_.current_task.c_str());
    }

    if (!progress_info_.status_message.empty()) {
        ImGui::Text("Status: %s", progress_info_.status_message.c_str());
    }

    // Item count if available
    if (progress_info_.total_items > 0) {
        ImGui::Text("Items: %zu / %zu", progress_info_.items_processed, progress_info_.total_items);
    }

    // Timing information
    if (progress_info_.elapsed_time > 0.0) {
        ImGui::Text("Elapsed: %s", get_elapsed_time_string().c_str());

        if (is_active_ && progress_info_.estimated_remaining > 0.0) {
            ImGui::Text("Remaining: %s", get_time_remaining_string().c_str());
        }
    }

    // Error message
    if (!progress_info_.error_message.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.3f, 0.3f, 1.0f));
        ImGui::Text("Error: %s", progress_info_.error_message.c_str());
        ImGui::PopStyleColor();
    }

    // Cancel button
    if (is_active_ && show_cancellation_button_) {
        ImGui::Separator();
        if (ImGui::Button("❌ Cancel", ImVec2(100, 30))) {
            cancel_operation();
        }
    }

    // Completion message
    if (is_completed_) {
        ImGui::Separator();
        ImGui::Text("✅ Operation completed successfully!");
        ImGui::Text("Total time: %s", get_elapsed_time_string().c_str());

        if (progress_info_.total_items > 0) {
            double items_per_second = static_cast<double>(progress_info_.total_items) / progress_info_.elapsed_time;
            ImGui::Text("Speed: %.1f items/second", items_per_second);
        }
    }

    ImGui::EndChild();
}

double ProgressDisplay::calculate_overall_progress() const {
    if (progress_info_.progress >= 1.0) return 1.0;

    // Get weight of current stage
    double current_stage_weight = 0.0;
    double accumulated_weight = 0.0;

    for (const auto& stage_info : stage_info_) {
        if (stage_info.stage == progress_info_.stage) {
            current_stage_weight = stage_info.weight;
            break;
        }
        accumulated_weight += stage_info.weight;
    }

    // Calculate weighted progress
    double weighted_progress = accumulated_weight + (current_stage_weight * progress_info_.progress);

    // Normalize by total weight
    double total_weight = 0.0;
    for (const auto& stage_info : stage_info_) {
        total_weight += stage_info.weight;
    }

    if (total_weight > 0.0) {
        return weighted_progress / total_weight;
    }

    return progress_info_.progress;
}

std::string ProgressDisplay::format_time(double seconds) const {
    int hours = static_cast<int>(seconds) / 3600;
    int minutes = (static_cast<int>(seconds) % 3600) / 60;
    int secs = static_cast<int>(seconds) % 60;

    std::ostringstream oss;
    if (hours > 0) {
        oss << hours << "h ";
    }
    if (minutes > 0 || hours > 0) {
        oss << minutes << "m ";
    }
    oss << secs << "s";

    return oss.str();
}

std::string ProgressDisplay::get_stage_name(ProgressStage stage) const {
    for (const auto& info : stage_info_) {
        if (info.stage == stage) {
            return info.name;
        }
    }
    return "Unknown";
}

std::string ProgressDisplay::get_stage_description(ProgressStage stage) const {
    for (const auto& info : stage_info_) {
        if (info.stage == stage) {
            return info.description;
        }
    }
    return "Processing...";
}

void ProgressDisplay::log_progress(const ProgressInfo& progress) {
    auto& logger = utils::Logger::instance();
    std::string stage_name = get_stage_name(progress.stage);
    double overall_progress = calculate_overall_progress() * 100.0;

    logger.info("📊 Progress: %.1f%% | Stage: %s | %s",
                overall_progress, stage_name.c_str(), progress.status_message.c_str());

    if (progress.total_items > 0) {
        logger.info("   Items: %zu/%zu | Elapsed: %s | Remaining: %s",
                    progress.items_processed, progress.total_items,
                    get_elapsed_time_string().c_str(),
                    get_time_remaining_string().c_str());
    }
}

std::string ProgressDisplay::get_time_remaining_string() const {
    return format_time(progress_info_.estimated_remaining);
}

std::string ProgressDisplay::get_elapsed_time_string() const {
    return format_time(progress_info_.elapsed_time);
}

void ProgressDisplay::add_custom_stage(const ProgressStageInfo& stage_info) {
    stage_info_.push_back(stage_info);
}

std::unique_ptr<ProgressDisplay> create_progress_display() {
    return std::make_unique<ProgressDisplay>();
}

} // namespace turbo_snail