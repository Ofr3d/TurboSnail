/**
 * @file batch_processor.hpp
 * @brief Batch Processing System for Multiple 3D Models
 * 
 * This system allows users to:
 * - Load multiple models simultaneously
 * - Apply different settings to different models
 * - Process multiple models in sequence
 * - Queue management for batch operations
 * - Progress tracking for batch jobs
 */

#pragma once

#include <vector>
#include <string>
#include <memory>
#include <functional>
#include <chrono>
#include <queue>
#include <mutex>
#include <thread>
#include <atomic>
#include <imgui.h>

namespace turbo_snail {
namespace gui {
namespace batch {

// ═══════════════════════════════════════════════════════════════════════════
// Batch Job Definitions
// ═══════════════════════════════════════════════════════════════════════════

enum class JobStatus {
    PENDING,     // Waiting to be processed
    PROCESSING,  // Currently being processed
    COMPLETED,   // Successfully completed
    FAILED,      // Failed with error
    CANCELLED    // Cancelled by user
};

enum class JobType {
    SLICE_ONLY,         // Just generate G-code
    SLICE_AND_EXPORT,   // Generate G-code and save to file
    ANALYZE_ONLY,       // Analyze model (orientations, supports, etc.)
    VALIDATE_ONLY       // Check model for errors
};

struct BatchJobSettings {
    // Print settings
    float layer_height = 0.2f;
    int perimeter_count = 3;
    float infill_density = 20.0f;
    bool enable_supports = false;
    
    // Output settings
    std::string output_directory;
    std::string output_filename_pattern = "{model_name}.gcode";  // Variables: {model_name}, {timestamp}, {preset}
    bool overwrite_existing = false;
    
    // Processing options
    bool auto_orient = false;
    bool auto_supports = false;
    bool validate_before_slice = true;
    
    // Performance
    int thread_count = 1;
    bool use_gpu_acceleration = false;
};

struct BatchJob {
    // Job identification
    std::string id;
    std::string model_path;
    std::string model_name;
    JobType type = JobType::SLICE_AND_EXPORT;
    JobStatus status = JobStatus::PENDING;
    
    // Settings specific to this job
    BatchJobSettings settings;
    
    // Progress tracking
    float progress = 0.0f;        // 0.0 to 1.0
    std::string current_step;
    std::chrono::system_clock::time_point started_at;
    std::chrono::system_clock::time_point completed_at;
    std::chrono::seconds estimated_time_remaining{0};
    
    // Results
    std::string output_path;
    std::string error_message;
    size_t output_lines = 0;      // G-code lines generated
    std::chrono::seconds processing_time{0};
    
    // Model info
    size_t triangle_count = 0;
    float model_volume = 0.0f;
    bool has_errors = false;
    std::vector<std::string> warnings;
};

// ═══════════════════════════════════════════════════════════════════════════
// Batch Queue Manager
// ═══════════════════════════════════════════════════════════════════════════

class BatchQueue {
public:
    BatchQueue();
    ~BatchQueue();
    
    // Job management
    std::string add_job(const std::string& model_path, JobType type, const BatchJobSettings& settings);
    void remove_job(const std::string& job_id);
    void clear_completed_jobs();
    void clear_all_jobs();
    
    // Queue operations
    void start_processing();
    void pause_processing();
    void stop_processing();
    bool is_processing() const { return is_running_; }
    
    // Access
    std::vector<BatchJob>& get_jobs() { return jobs_; }
    const std::vector<BatchJob>& get_jobs() const { return jobs_; }
    BatchJob* get_job(const std::string& job_id);
    
    // Statistics
    size_t get_pending_count() const;
    size_t get_completed_count() const;
    size_t get_failed_count() const;
    float get_overall_progress() const;
    
    // Events
    void set_job_started_callback(std::function<void(const std::string&)> callback) {
        on_job_started_ = callback;
    }
    void set_job_progress_callback(std::function<void(const std::string&, float, const std::string&)> callback) {
        on_job_progress_ = callback;
    }
    void set_job_completed_callback(std::function<void(const std::string&, bool)> callback) {
        on_job_completed_ = callback;
    }
    void set_all_completed_callback(std::function<void()> callback) {
        on_all_completed_ = callback;
    }
    
private:
    std::vector<BatchJob> jobs_;
    std::atomic<bool> is_running_{false};
    std::atomic<bool> should_stop_{false};
    std::thread processing_thread_;
    std::mutex jobs_mutex_;
    
    // Callbacks
    std::function<void(const std::string&)> on_job_started_;
    std::function<void(const std::string&, float, const std::string&)> on_job_progress_;
    std::function<void(const std::string&, bool)> on_job_completed_;
    std::function<void()> on_all_completed_;
    
    // Processing
    void processing_worker();
    bool process_job(BatchJob& job);
    void update_job_progress(BatchJob& job, float progress, const std::string& step);
    
    // Utilities
    std::string generate_job_id();
    std::string resolve_output_path(const BatchJob& job);
};

// ═══════════════════════════════════════════════════════════════════════════
// Batch Processor UI
// ═══════════════════════════════════════════════════════════════════════════

class BatchProcessorUI {
public:
    BatchProcessorUI();
    ~BatchProcessorUI();
    
    // Main rendering
    void render();
    void render_as_window(bool* open = nullptr);
    void render_compact_view();  // For sidebar integration
    
    // Integration
    void set_batch_queue(std::shared_ptr<BatchQueue> queue) { batch_queue_ = queue; }
    void add_model_to_batch(const std::string& model_path);
    
    // Configuration
    BatchJobSettings& get_default_settings() { return default_settings_; }
    
private:
    std::shared_ptr<BatchQueue> batch_queue_;
    BatchJobSettings default_settings_;
    
    // UI State
    bool show_settings_panel_ = true;
    bool show_job_details_ = true;
    bool auto_scroll_to_current_ = true;
    int selected_job_index_ = -1;
    
    // Filtering and sorting
    std::string filter_text_;
    int sort_column_ = 0;  // 0=name, 1=status, 2=progress, 3=time
    bool sort_ascending_ = true;
    bool show_completed_ = true;
    bool show_failed_ = true;
    bool show_pending_ = true;
    
    // Rendering methods
    void render_toolbar();
    void render_settings_panel();
    void render_job_list();
    void render_job_details();
    void render_statistics();
    void render_job_item(BatchJob& job, int index);
    void render_job_context_menu(BatchJob& job);
    
    // Actions
    void add_files_dialog();
    void add_folder_dialog();
    void export_results();
    void save_batch_settings();
    void load_batch_settings();
    
    // Utilities
    std::vector<BatchJob*> get_filtered_jobs();
    const char* get_status_icon(JobStatus status);
    ImVec4 get_status_color(JobStatus status);
    std::string format_duration(std::chrono::seconds duration);
    std::string format_file_size(size_t bytes);
};

// ═══════════════════════════════════════════════════════════════════════════
// Batch Templates System
// ═══════════════════════════════════════════════════════════════════════════

struct BatchTemplate {
    std::string name;
    std::string description;
    std::string category;
    BatchJobSettings settings;
    JobType default_job_type = JobType::SLICE_AND_EXPORT;
    
    // Template metadata
    std::chrono::system_clock::time_point created;
    bool is_built_in = false;
    bool is_favorite = false;
};

class BatchTemplateManager {
public:
    BatchTemplateManager();
    
    // Template management
    void add_template(const BatchTemplate& templ);
    void remove_template(const std::string& name);
    void update_template(const std::string& name, const BatchTemplate& templ);
    
    // Access
    std::vector<BatchTemplate> get_templates() const { return templates_; }
    std::vector<BatchTemplate> get_templates_by_category(const std::string& category) const;
    BatchTemplate* get_template(const std::string& name);
    
    // UI
    void render_template_selector(BatchJobSettings& settings);
    void render_template_manager();
    
    // Persistence
    void save_templates(const std::string& config_path);
    void load_templates(const std::string& config_path);
    
private:
    std::vector<BatchTemplate> templates_;
    
    void create_default_templates();
    void sort_templates();
};

// ═══════════════════════════════════════════════════════════════════════════
// Smart Batch Suggestions
// ═══════════════════════════════════════════════════════════════════════════

class BatchSuggestionEngine {
public:
    struct Suggestion {
        std::string title;
        std::string description;
        std::function<void()> apply_action;
        float confidence = 1.0f;  // 0.0 to 1.0
    };
    
    // Analysis
    std::vector<Suggestion> analyze_batch(const std::vector<BatchJob>& jobs);
    std::vector<Suggestion> analyze_model_files(const std::vector<std::string>& file_paths);
    
    // UI
    void render_suggestions(const std::vector<Suggestion>& suggestions);
    
private:
    // Analysis helpers
    bool all_same_file_type(const std::vector<std::string>& paths);
    bool models_need_supports(const std::vector<std::string>& paths);
    bool models_have_errors(const std::vector<std::string>& paths);
    std::string suggest_output_pattern(const std::vector<std::string>& paths);
};

// ═══════════════════════════════════════════════════════════════════════════
// Integration with Main Application
// ═══════════════════════════════════════════════════════════════════════════

class BatchProcessorIntegration {
public:
    BatchProcessorIntegration();
    
    // Initialize with main application components
    void initialize(/* main app components */);
    
    // Integration points
    void integrate_with_sidebar();
    void integrate_with_file_menu();
    void integrate_with_recent_files();
    
    // Batch operations
    void add_current_model_to_batch();
    void create_batch_from_recent_files();
    void create_batch_from_folder();
    
    // Access to components
    BatchQueue& get_queue() { return *batch_queue_; }
    BatchProcessorUI& get_ui() { return *batch_ui_; }
    BatchTemplateManager& get_templates() { return *template_manager_; }
    
private:
    std::unique_ptr<BatchQueue> batch_queue_;
    std::unique_ptr<BatchProcessorUI> batch_ui_;
    std::unique_ptr<BatchTemplateManager> template_manager_;
    std::unique_ptr<BatchSuggestionEngine> suggestion_engine_;
    
    // Integration state
    bool show_batch_window_ = false;
    bool show_compact_view_ = false;
};

} // namespace batch
} // namespace gui
} // namespace turbo_snail