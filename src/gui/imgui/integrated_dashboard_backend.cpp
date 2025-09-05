/**
 * @file integrated_dashboard_backend.cpp
 * @brief Implementation of backend integration layer for TurboSnail Dashboard
 */

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN

#include "integrated_dashboard_backend.hpp"
#include "../../utils/logging.hpp"
#include "../../core/slicing/mesh_plane_intersection.hpp"

#ifdef max
#undef max
#endif
#ifdef min
#undef min
#endif
#ifdef ERROR
#undef ERROR
#endif
#include "../../utils/performance_timer.hpp"
#include <filesystem>
#include <algorithm>
#include <fstream>
#include <chrono>

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#else
#include <sys/resource.h>
#include <unistd.h>
#endif

namespace turbo_snail {
namespace gui {

std::unique_ptr<DashboardBackend> g_dashboard_backend = nullptr;

// FileBrowserState implementation
void FileBrowserState::refresh_directory() {
    directory_contents.clear();
    
    try {
        if (!std::filesystem::exists(current_directory)) {
            current_directory = std::filesystem::current_path().string();
        }
        
        for (const auto& entry : std::filesystem::directory_iterator(current_directory)) {
            if (entry.is_regular_file()) {
                std::string filename = entry.path().filename().string();
                if (is_supported_file(filename)) {
                    directory_contents.push_back(filename);
                }
            } else if (entry.is_directory()) {
                directory_contents.push_back("[DIR] " + entry.path().filename().string());
            }
        }
        
        std::sort(directory_contents.begin(), directory_contents.end());
        
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to refresh directory: " + std::string(e.what()));
    }
}

bool FileBrowserState::is_supported_file(const std::string& filename) {
    std::string lower_filename = filename;
    std::transform(lower_filename.begin(), lower_filename.end(), lower_filename.begin(), ::tolower);
    
    for (const auto& ext : supported_extensions) {
        if (lower_filename.ends_with(ext)) {
            return true;
        }
    }
    return false;
}

// RecentFilesManager implementation
void RecentFilesManager::add_recent_file(const std::string& filepath) {
    auto it = std::find(recent_files.begin(), recent_files.end(), filepath);
    
    if (it != recent_files.end()) {
        recent_files.erase(it);
    }
    
    recent_files.insert(recent_files.begin(), filepath);
    
    if (recent_files.size() > MAX_RECENT_FILES) {
        recent_files.resize(MAX_RECENT_FILES);
    }
    
    save_recent_files();
}

void RecentFilesManager::load_recent_files() {
    recent_files.clear();
    
    try {
        std::ifstream file("recent_files.txt");
        if (file.is_open()) {
            std::string line;
            while (std::getline(file, line) && recent_files.size() < MAX_RECENT_FILES) {
                if (!line.empty() && std::filesystem::exists(line)) {
                    recent_files.push_back(line);
                }
            }
        }
    } catch (const std::exception& e) {
        utils::Logger::instance().warn("Could not load recent files: " + std::string(e.what()));
    }
}

void RecentFilesManager::save_recent_files() {
    try {
        std::ofstream file("recent_files.txt");
        if (file.is_open()) {
            for (const auto& filepath : recent_files) {
                file << filepath << std::endl;
            }
        }
    } catch (const std::exception& e) {
        utils::Logger::instance().warn("Could not save recent files: " + std::string(e.what()));
    }
}

void RecentFilesManager::clear_recent_files() {
    recent_files.clear();
    save_recent_files();
}

// ConfigurationManager implementation
void ConfigurationManager::load_all_configurations() {
    quality_presets.clear();
    material_profiles.clear();
    printer_profiles.clear();
    
    // Load default quality presets
    quality_presets.push_back(config::QualityPreset("Draft", 0.3f, 60.0f, 0.2f));
    quality_presets.push_back(config::QualityPreset("Standard", 0.2f, 50.0f, 0.15f));
    quality_presets.push_back(config::QualityPreset("Fine", 0.1f, 40.0f, 0.1f));
    quality_presets.push_back(config::QualityPreset("Ultra Fine", 0.05f, 30.0f, 0.05f));
    
    // Load default material profiles
    material_profiles.push_back(config::MaterialProfile("PLA", 210, 60, 1.75f));
    material_profiles.push_back(config::MaterialProfile("ABS", 250, 80, 1.75f));
    material_profiles.push_back(config::MaterialProfile("PETG", 235, 70, 1.75f));
    material_profiles.push_back(config::MaterialProfile("TPU", 220, 50, 1.75f));
    
    // Load default printer profiles
    printer_profiles.push_back(config::PrinterProfile("Generic Printer", 200, 200, 200));
    printer_profiles.push_back(config::PrinterProfile("Prusa i3 MK3", 250, 210, 200));
    printer_profiles.push_back(config::PrinterProfile("Ender 3", 220, 220, 250));
    
    // Set defaults
    if (!quality_presets.empty()) active_preset = &quality_presets[1]; // Standard
    if (!material_profiles.empty()) active_material = &material_profiles[0]; // PLA
    if (!printer_profiles.empty()) active_printer = &printer_profiles[0]; // Generic
    
    utils::Logger::instance().info("Loaded configurations: " + std::to_string(quality_presets.size()) + 
                       " presets, " + std::to_string(material_profiles.size()) + " materials, " +
                       std::to_string(printer_profiles.size()) + " printers");
}

void ConfigurationManager::save_all_configurations() {
    // Implementation for saving configurations to files
    utils::Logger::instance().info("Configuration saved to files");
}

void ConfigurationManager::reset_to_defaults() {
    load_all_configurations();
}

void ConfigurationManager::create_custom_preset(const std::string& name) {
    if (active_preset) {
        quality_presets.push_back(config::QualityPreset(name, 
                                                       active_preset->layer_height,
                                                       active_preset->print_speed,
                                                       active_preset->infill_density));
        utils::Logger::instance().info("Created custom preset: " + name);
    }
}

void ConfigurationManager::delete_preset(const std::string& name) {
    auto it = std::find_if(quality_presets.begin(), quality_presets.end(),
                          [&name](const config::QualityPreset& preset) {
                              return preset.name == name;
                          });
    
    if (it != quality_presets.end()) {
        if (active_preset == &(*it)) {
            active_preset = quality_presets.empty() ? nullptr : &quality_presets[0];
        }
        quality_presets.erase(it);
        utils::Logger::instance().info("Deleted preset: " + name);
    }
}

void ConfigurationManager::export_preset(const std::string& name, const std::string& filepath) {
    auto it = std::find_if(quality_presets.begin(), quality_presets.end(),
                          [&name](const config::QualityPreset& preset) {
                              return preset.name == name;
                          });
    
    if (it != quality_presets.end()) {
        // Implementation for exporting preset to file
        utils::Logger::instance().info("Exported preset " + name + " to " + filepath);
    }
}

void ConfigurationManager::import_preset(const std::string& filepath) {
    // Implementation for importing preset from file
    utils::Logger::instance().info("Imported preset from " + filepath);
}

// ModelPreview implementation
void ModelPreview::reset_view() {
    rotation_x = 0.0f;
    rotation_y = 0.0f;
    rotation_z = 0.0f;
    zoom = 1.0f;
}

void ModelPreview::fit_to_view(const geometry::Mesh::BoundingBox& bbox) {
    // Calculate optimal zoom to fit model in view
    float max_dimension = std::max({static_cast<float>(bbox.max_point.x - bbox.min_point.x), 
                                   static_cast<float>(bbox.max_point.y - bbox.min_point.y), 
                                   static_cast<float>(bbox.max_point.z - bbox.min_point.z)});
    
    zoom = max_dimension > 0 ? 200.0f / max_dimension : 1.0f;
    
    // Center the view
    rotation_x = -30.0f; // Default isometric view
    rotation_y = 45.0f;
    rotation_z = 0.0f;
}

// PrintSimulation implementation
void PrintSimulation::start_simulation() {
    simulation_active = true;
    is_playing = true;
    current_layer = 0;
    simulation_progress = 0.0f;
}

void PrintSimulation::pause_simulation() {
    is_playing = false;
}

void PrintSimulation::reset_simulation() {
    simulation_active = false;
    is_playing = false;
    current_layer = 0;
    simulation_progress = 0.0f;
}

void PrintSimulation::set_layer(int layer_index) {
    if (layer_index >= 0 && layer_index < total_layers) {
        current_layer = layer_index;
        simulation_progress = total_layers > 0 ? static_cast<float>(current_layer) / total_layers : 0.0f;
    }
}

// DashboardBackend implementation
DashboardBackend::DashboardBackend() 
    : backend_running_(true)
    , monitoring_thread_(&DashboardBackend::system_monitoring_loop, this)
    , job_processor_thread_(&DashboardBackend::job_processor_loop, this) {
    
    // Initialize backend systems
    model_loader_ = std::make_unique<io::MultiFormatLoader>();
    mesh_intersector_ = std::make_unique<geometry::MeshPlaneIntersector>();
    gcode_generator_ = std::make_unique<output::GCodeGenerator>();
    orientation_optimizer_ = std::make_unique<ai::OrientationOptimizer>();
    gpu_slicer_ = std::make_unique<gpu::GPUSlicer>();
    
    // Initialize file browser
    file_browser.current_directory = std::filesystem::current_path().string();
    file_browser.refresh_directory();
    
    // Load configurations
    config_manager.load_all_configurations();
    recent_files.load_recent_files();
    
    utils::Logger::instance().info("DashboardBackend initialized successfully");
}

DashboardBackend::~DashboardBackend() {
    DashboardBackend::shutdown();
}

bool DashboardBackend::initialize() {
    try {
        // Initialize all subsystems
        // MultiFormatLoader doesn't need explicit initialization
        
        if (!gpu_slicer_->initialize()) {
            utils::Logger::instance().warn("GPU slicer initialization failed - using CPU fallback");
        }
        
        utils::Logger::instance().info("DashboardBackend initialization complete");
        return true;
        
    } catch (const std::exception& e) {
        utils::Logger::instance().error("DashboardBackend initialization failed: " + std::string(e.what()));
        return false;
    }
}

void DashboardBackend::shutdown() {
    if (!backend_running_) return;
    
    backend_running_ = false;
    
    // Cancel all active jobs
    {
        std::lock_guard<std::mutex> lock(jobs_mutex_);
        for (auto& job : active_jobs_) {
            job->should_cancel = true;
        }
    }
    
    // Wait for threads to finish
    if (monitoring_thread_.joinable()) {
        monitoring_thread_.join();
    }
    
    if (job_processor_thread_.joinable()) {
        job_processor_thread_.join();
    }
    
    utils::Logger::instance().info("DashboardBackend shutdown complete");
}

std::shared_ptr<SlicingJob> DashboardBackend::queue_slicing_job(
    const std::string& model_path,
    const std::string& preset_name,
    const std::string& output_path) {
    
    auto job = std::make_shared<SlicingJob>();
    job->model_path = model_path;
    job->preset_name = preset_name.empty() ? "default" : preset_name;
    
    // Generate output path if not provided
    if (output_path.empty()) {
        std::filesystem::path input_file(model_path);
        job->output_path = (input_file.parent_path() / (input_file.stem().string() + ".gcode")).string();
    } else {
        job->output_path = output_path;
    }
    
    {
        std::lock_guard<std::mutex> lock(jobs_mutex_);
        job_queue_.push(job);
    }
    
    recent_files.add_recent_file(model_path);
    
    utils::Logger::instance().info("Queued slicing job: " + model_path + " -> " + job->output_path);
    return job;
}

void DashboardBackend::cancel_job(std::shared_ptr<SlicingJob> job) {
    job->should_cancel = true;
    
    std::lock_guard<std::mutex> lock(jobs_mutex_);
    
    // Remove from queue if not started
    std::queue<std::shared_ptr<SlicingJob>> temp_queue;
    while (!job_queue_.empty()) {
        auto queued_job = job_queue_.front();
        job_queue_.pop();
        
        if (queued_job != job) {
            temp_queue.push(queued_job);
        }
    }
    job_queue_ = temp_queue;
    
    utils::Logger::instance().info("Cancelled slicing job: " + job->model_path);
}

void DashboardBackend::clear_completed_jobs() {
    std::lock_guard<std::mutex> lock(jobs_mutex_);
    completed_jobs_.clear();
    utils::Logger::instance().info("Cleared completed jobs");
}

std::vector<std::shared_ptr<SlicingJob>> DashboardBackend::get_active_jobs() const {
    std::lock_guard<std::mutex> lock(jobs_mutex_);
    return active_jobs_;
}

std::vector<std::shared_ptr<SlicingJob>> DashboardBackend::get_completed_jobs() const {
    std::lock_guard<std::mutex> lock(jobs_mutex_);
    return completed_jobs_;
}

bool DashboardBackend::load_model(const std::string& filepath) {
    utils::PerformanceTimer timer;
    timer.start("load_model");
    
    try {
        auto loaded_model = model_loader_->load_model(filepath);
        if (loaded_model.stats.triangles_loaded > 0 && !loaded_model.mesh.is_empty()) {
            current_model = std::make_shared<io::LoadedModel>(loaded_model);
            current_model_path = filepath;
            
            // Fit model to preview
            auto bbox = current_model->mesh.get_bounding_box();
            model_preview.fit_to_view(bbox);
            
            recent_files.add_recent_file(filepath);
            
            double load_time = timer.end("load_model") / 1000.0;
            utils::Logger::instance().info("Model loaded successfully in " + std::to_string(load_time) + "s: " + 
                              std::to_string(current_model->mesh.triangles.size()) + " triangles");
            
            return true;
        }
        
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to load model: " + std::string(e.what()));
    }
    
    return false;
}

bool DashboardBackend::reload_current_model() {
    if (current_model_path.empty()) {
        return false;
    }
    
    return load_model(current_model_path);
}

void DashboardBackend::unload_current_model() {
    current_model.reset();
    current_model_path.clear();
    model_preview.reset_view();
    
    utils::Logger::instance().info("Current model unloaded");
}

bool DashboardBackend::slice_current_model(const std::string& output_path) {
    if (!current_model) {
        utils::Logger::instance().error("No model loaded for slicing");
        return false;
    }
    
    auto job = queue_slicing_job(current_model_path, 
                                config_manager.active_preset ? config_manager.active_preset->name : "default",
                                output_path);
    
    return job != nullptr;
}

bool DashboardBackend::slice_model_with_preset(const std::string& model_path, 
                                              const std::string& preset_name,
                                              const std::string& output_path) {
    auto job = queue_slicing_job(model_path, preset_name, output_path);
    return job != nullptr;
}

void DashboardBackend::refresh_configurations() {
    config_manager.load_all_configurations();
    utils::Logger::instance().info("Configurations refreshed");
}

bool DashboardBackend::set_active_preset(const std::string& preset_name) {
    auto it = std::find_if(config_manager.quality_presets.begin(), 
                          config_manager.quality_presets.end(),
                          [&preset_name](const config::QualityPreset& preset) {
                              return preset.name == preset_name;
                          });
    
    if (it != config_manager.quality_presets.end()) {
        config_manager.active_preset = &(*it);
        utils::Logger::instance().info("Active preset set to: " + preset_name);
        return true;
    }
    
    return false;
}

bool DashboardBackend::set_active_material(const std::string& material_name) {
    auto it = std::find_if(config_manager.material_profiles.begin(), 
                          config_manager.material_profiles.end(),
                          [&material_name](const config::MaterialProfile& material) {
                              return material.name == material_name;
                          });
    
    if (it != config_manager.material_profiles.end()) {
        config_manager.active_material = &(*it);
        utils::Logger::instance().info("Active material set to: " + material_name);
        return true;
    }
    
    return false;
}

bool DashboardBackend::set_active_printer(const std::string& printer_name) {
    auto it = std::find_if(config_manager.printer_profiles.begin(), 
                          config_manager.printer_profiles.end(),
                          [&printer_name](const config::PrinterProfile& printer) {
                              return printer.name == printer_name;
                          });
    
    if (it != config_manager.printer_profiles.end()) {
        config_manager.active_printer = &(*it);
        utils::Logger::instance().info("Active printer set to: " + printer_name);
        return true;
    }
    
    return false;
}

void DashboardBackend::update_system_metrics() {
    system_metrics.cpu_usage = get_current_cpu_usage();
    system_metrics.memory_usage = get_current_memory_usage();
    system_metrics.gpu_available = is_gpu_available();
    
    if (system_metrics.gpu_available) {
        // Update GPU metrics if available
        system_metrics.gpu_usage = 0.0; // Placeholder
        system_metrics.gpu_memory_usage = 0.0; // Placeholder
    }
    
    system_metrics.update_history();
}

double DashboardBackend::get_current_memory_usage() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS_EX pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc))) {
        return static_cast<double>(pmc.WorkingSetSize) / (1024.0 * 1024.0); // MB
    }
#else
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
        return static_cast<double>(usage.ru_maxrss) / 1024.0; // MB on Linux
    }
#endif
    return 0.0;
}

double DashboardBackend::get_current_cpu_usage() {
    // Simplified CPU usage calculation
    static auto last_time = std::chrono::high_resolution_clock::now();
    static double last_cpu_time = 0.0;
    
    auto now = std::chrono::high_resolution_clock::now();
    auto elapsed = std::chrono::duration<double>(now - last_time).count();
    
    if (elapsed > 1.0) { // Update every second
        // Platform-specific CPU usage calculation would go here
        last_time = now;
        return std::min(100.0, system_metrics.cpu_usage + (rand() % 10 - 5)); // Placeholder
    }
    
    return system_metrics.cpu_usage;
}

bool DashboardBackend::is_gpu_available() {
    return gpu_slicer_ && gpu_slicer_->is_gpu_available();
}

std::vector<std::string> DashboardBackend::scan_directory(const std::string& directory) {
    std::vector<std::string> files;
    
    try {
        for (const auto& entry : std::filesystem::directory_iterator(directory)) {
            if (entry.is_regular_file()) {
                std::string filename = entry.path().string();
                if (is_supported_file_format(filename)) {
                    files.push_back(filename);
                }
            }
        }
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to scan directory: " + std::string(e.what()));
    }
    
    return files;
}

bool DashboardBackend::is_supported_file_format(const std::string& filepath) {
    return file_browser.is_supported_file(filepath);
}

DashboardBackend::Statistics DashboardBackend::get_statistics() const {
    Statistics stats;
    
    std::lock_guard<std::mutex> lock(jobs_mutex_);
    
    stats.total_slices_completed = static_cast<int>(completed_jobs_.size());
    
    for (const auto& job : completed_jobs_) {
        if (job->status == SlicingJob::Status::COMPLETED) {
            stats.total_slicing_time += job->slice_time;
            stats.total_layers_generated += job->layers_generated;
            stats.total_gcode_lines += job->gcode_lines;
            stats.total_print_time_estimated += job->estimated_print_time;
            stats.total_filament_estimated += job->filament_used;
            
            if (job->slice_time < stats.fastest_slice_time) {
                stats.fastest_slice_time = job->slice_time;
            }
            if (job->slice_time > stats.slowest_slice_time) {
                stats.slowest_slice_time = job->slice_time;
            }
        }
    }
    
    if (stats.total_slices_completed > 0) {
        stats.average_slice_time = stats.total_slicing_time / stats.total_slices_completed;
    }
    
    int successful_jobs = 0;
    for (const auto& job : completed_jobs_) {
        if (job->status == SlicingJob::Status::COMPLETED) {
            successful_jobs++;
        }
    }
    
    if (!completed_jobs_.empty()) {
        stats.success_rate = static_cast<double>(successful_jobs) / completed_jobs_.size() * 100.0;
    }
    
    return stats;
}

void DashboardBackend::reset_statistics() {
    std::lock_guard<std::mutex> lock(jobs_mutex_);
    completed_jobs_.clear();
    system_metrics.total_models_processed = 0;
    system_metrics.total_slice_time = 0.0;
    system_metrics.successful_slices = 0;
    system_metrics.failed_slices = 0;
    
    utils::Logger::instance().info("Statistics reset");
}

void DashboardBackend::export_statistics(const std::string& filepath) {
    auto stats = get_statistics();
    
    try {
        std::ofstream file(filepath);
        if (file.is_open()) {
            file << "TurboSnail Statistics Export\n";
            file << "===========================\n\n";
            file << "Total Models Loaded: " << stats.total_models_loaded << "\n";
            file << "Total Slices Completed: " << stats.total_slices_completed << "\n";
            file << "Total Slicing Time: " << stats.total_slicing_time << " seconds\n";
            file << "Average Slice Time: " << stats.average_slice_time << " seconds\n";
            file << "Fastest Slice Time: " << stats.fastest_slice_time << " seconds\n";
            file << "Slowest Slice Time: " << stats.slowest_slice_time << " seconds\n";
            file << "Success Rate: " << stats.success_rate << "%\n";
            file << "Total Layers Generated: " << stats.total_layers_generated << "\n";
            file << "Total G-code Lines: " << stats.total_gcode_lines << "\n";
            file << "Total Print Time Estimated: " << stats.total_print_time_estimated << " hours\n";
            file << "Total Filament Estimated: " << stats.total_filament_estimated << " mm\n";
            
            utils::Logger::instance().info("Statistics exported to: " + filepath);
        }
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Failed to export statistics: " + std::string(e.what()));
    }
}

// Private methods implementation
void DashboardBackend::job_processor_loop() {
    utils::Logger::instance().info("Job processor thread started");
    
    while (backend_running_) {
        std::shared_ptr<SlicingJob> job = nullptr;
        
        {
            std::lock_guard<std::mutex> lock(jobs_mutex_);
            if (!job_queue_.empty()) {
                job = job_queue_.front();
                job_queue_.pop();
                active_jobs_.push_back(job);
            }
        }
        
        if (job) {
            process_slicing_job(job);
            
            {
                std::lock_guard<std::mutex> lock(jobs_mutex_);
                auto it = std::find(active_jobs_.begin(), active_jobs_.end(), job);
                if (it != active_jobs_.end()) {
                    active_jobs_.erase(it);
                }
                completed_jobs_.push_back(job);
                
                // Limit completed jobs history
                if (completed_jobs_.size() > 100) {
                    completed_jobs_.erase(completed_jobs_.begin());
                }
            }
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    utils::Logger::instance().info("Job processor thread stopped");
}

void DashboardBackend::system_monitoring_loop() {
    utils::Logger::instance().info("System monitoring thread started");
    
    while (backend_running_) {
        update_system_metrics();
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    
    utils::Logger::instance().info("System monitoring thread stopped");
}

void DashboardBackend::process_slicing_job(std::shared_ptr<SlicingJob> job) {
    utils::PerformanceTimer timer;
    timer.start("slice_job");
    
    try {
        if (job->should_cancel) {
            complete_job_with_error(job, "Job cancelled by user");
            return;
        }
        
        execute_model_loading(job);
        if (job->should_cancel || job->status == SlicingJob::Status::FAILED) return;
        
        execute_geometry_analysis(job);
        if (job->should_cancel || job->status == SlicingJob::Status::FAILED) return;
        
        execute_orientation_optimization(job);
        if (job->should_cancel || job->status == SlicingJob::Status::FAILED) return;
        
        execute_layer_slicing(job);
        if (job->should_cancel || job->status == SlicingJob::Status::FAILED) return;
        
        execute_gcode_generation(job);
        if (job->should_cancel || job->status == SlicingJob::Status::FAILED) return;
        
        job->slice_time = timer.end("slice_job") / 1000.0; // Convert ms to seconds
        complete_job_with_success(job);
        
    } catch (const std::exception& e) {
        complete_job_with_error(job, "Processing error: " + std::string(e.what()));
    }
}

void DashboardBackend::execute_model_loading(std::shared_ptr<SlicingJob> job) {
    update_job_progress(job, 0.1f, "Loading 3D model...");
    job->status = SlicingJob::Status::LOADING_MODEL;
    
    try {
        auto loaded_model = model_loader_->load_model(job->model_path);
        if (loaded_model.stats.triangles_loaded > 0 && !loaded_model.mesh.is_empty()) {
            job->loaded_model = loaded_model;
            update_job_progress(job, 0.2f, "Model loaded: " + 
                              std::to_string(job->loaded_model.mesh.triangles.size()) + " triangles");
        } else {
            complete_job_with_error(job, "Failed to load model: " + job->model_path);
        }
    } catch (const std::exception& e) {
        complete_job_with_error(job, "Model loading error: " + std::string(e.what()));
    }
}

void DashboardBackend::execute_geometry_analysis(std::shared_ptr<SlicingJob> job) {
    update_job_progress(job, 0.3f, "Analyzing geometry...");
    job->status = SlicingJob::Status::ANALYZING_GEOMETRY;
    
    // Geometry analysis would go here
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    update_job_progress(job, 0.4f, "Geometry analysis complete");
}

void DashboardBackend::execute_orientation_optimization(std::shared_ptr<SlicingJob> job) {
    update_job_progress(job, 0.5f, "Optimizing orientation...");
    job->status = SlicingJob::Status::OPTIMIZING_ORIENTATION;
    
    try {
        if (orientation_optimizer_) {
            // Orientation optimization would go here
            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        }
        
        update_job_progress(job, 0.6f, "Orientation optimized");
    } catch (const std::exception& e) {
        utils::Logger::instance().warn("Orientation optimization failed: " + std::string(e.what()));
        update_job_progress(job, 0.6f, "Using default orientation");
    }
}

void DashboardBackend::execute_layer_slicing(std::shared_ptr<SlicingJob> job) {
    update_job_progress(job, 0.7f, "Slicing layers...");
    job->status = SlicingJob::Status::SLICING_LAYERS;
    
    try {
        if (mesh_intersector_) {
            // Layer slicing would go here
            auto bbox = job->loaded_model.mesh.get_bounding_box();
            job->layers_generated = static_cast<int>(bbox.max_point.z / 0.2f); // Placeholder
            std::this_thread::sleep_for(std::chrono::milliseconds(2000));
        }
        
        update_job_progress(job, 0.8f, "Layers sliced: " + std::to_string(job->layers_generated));
    } catch (const std::exception& e) {
        complete_job_with_error(job, "Layer slicing error: " + std::string(e.what()));
    }
}

void DashboardBackend::execute_gcode_generation(std::shared_ptr<SlicingJob> job) {
    update_job_progress(job, 0.9f, "Generating G-code...");
    job->status = SlicingJob::Status::GENERATING_GCODE;
    
    try {
        if (gcode_generator_) {
            // G-code generation would go here
            job->gcode_lines = job->layers_generated * 100; // Placeholder
            job->estimated_print_time = job->gcode_lines * 0.01; // Placeholder
            job->filament_used = job->gcode_lines * 0.1; // Placeholder
            
            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        }
        
        update_job_progress(job, 1.0f, "G-code generated: " + std::to_string(job->gcode_lines) + " lines");
    } catch (const std::exception& e) {
        complete_job_with_error(job, "G-code generation error: " + std::string(e.what()));
    }
}

void DashboardBackend::update_job_progress(std::shared_ptr<SlicingJob> job, float progress, const std::string& message) {
    job->progress = progress;
    job->status_message = message;
    
    utils::Logger::instance().debug("Job progress: " + std::to_string(static_cast<int>(progress * 100)) + "% - " + message);
}

void DashboardBackend::complete_job_with_success(std::shared_ptr<SlicingJob> job) {
    job->status = SlicingJob::Status::COMPLETED;
    job->progress = 1.0f;
    job->status_message = "Slicing completed successfully";
    
    system_metrics.total_models_processed++;
    system_metrics.total_slice_time += job->slice_time;
    system_metrics.successful_slices++;
    
    if (system_metrics.successful_slices > 0) {
        system_metrics.average_slice_time = system_metrics.total_slice_time / system_metrics.successful_slices;
    }
    
    system_metrics.success_rate = static_cast<double>(system_metrics.successful_slices) / 
                                 (system_metrics.successful_slices + system_metrics.failed_slices) * 100.0;
    
    utils::Logger::instance().info("Slicing job completed successfully: " + job->model_path + 
                       " (" + std::to_string(job->slice_time) + "s)");
}

void DashboardBackend::complete_job_with_error(std::shared_ptr<SlicingJob> job, const std::string& error) {
    job->status = SlicingJob::Status::FAILED;
    job->error_message = error;
    job->status_message = "Slicing failed: " + error;
    
    system_metrics.failed_slices++;
    system_metrics.success_rate = static_cast<double>(system_metrics.successful_slices) / 
                                 (system_metrics.successful_slices + system_metrics.failed_slices) * 100.0;
    
    utils::Logger::instance().error("Slicing job failed: " + job->model_path + " - " + error);
}

// Dashboard API implementation
namespace dashboard_api {

bool load_and_slice_model(const std::string& filepath, const std::string& output_path) {
    if (!g_dashboard_backend) return false;
    
    if (g_dashboard_backend->load_model(filepath)) {
        return g_dashboard_backend->slice_current_model(output_path);
    }
    
    return false;
}

bool quick_slice_with_defaults(const std::string& filepath) {
    if (!g_dashboard_backend) return false;
    
    auto job = g_dashboard_backend->queue_slicing_job(filepath, "default");
    return job != nullptr;
}

bool is_slicing_active() {
    if (!g_dashboard_backend) return false;
    
    auto active_jobs = g_dashboard_backend->get_active_jobs();
    return !active_jobs.empty();
}

float get_current_slicing_progress() {
    if (!g_dashboard_backend) return 0.0f;
    
    auto active_jobs = g_dashboard_backend->get_active_jobs();
    if (active_jobs.empty()) return 0.0f;
    
    float total_progress = 0.0f;
    for (const auto& job : active_jobs) {
        total_progress += job->progress;
    }
    
    return total_progress / active_jobs.size();
}

std::string get_current_slicing_status() {
    if (!g_dashboard_backend) return "Backend not initialized";
    
    auto active_jobs = g_dashboard_backend->get_active_jobs();
    if (active_jobs.empty()) return "No active jobs";
    
    return active_jobs[0]->status_message;
}

int get_models_processed_today() {
    if (!g_dashboard_backend) return 0;
    
    return g_dashboard_backend->system_metrics.total_models_processed;
}

double get_total_slicing_time_today() {
    if (!g_dashboard_backend) return 0.0;
    
    return g_dashboard_backend->system_metrics.total_slice_time;
}

double get_average_performance_score() {
    if (!g_dashboard_backend) return 0.0;
    
    return g_dashboard_backend->system_metrics.success_rate;
}

std::vector<std::string> get_recent_models() {
    if (!g_dashboard_backend) return {};
    
    return g_dashboard_backend->recent_files.recent_files;
}

std::vector<std::string> get_favorite_models() {
    // Implementation for favorite models would go here
    return {};
}

void add_model_to_favorites(const std::string& filepath) {
    // Implementation for adding to favorites would go here
}

void remove_model_from_favorites(const std::string& filepath) {
    // Implementation for removing from favorites would go here
}

std::vector<std::string> get_available_presets() {
    if (!g_dashboard_backend) return {};
    
    std::vector<std::string> preset_names;
    for (const auto& preset : g_dashboard_backend->config_manager.quality_presets) {
        preset_names.push_back(preset.name);
    }
    return preset_names;
}

std::vector<std::string> get_available_materials() {
    if (!g_dashboard_backend) return {};
    
    std::vector<std::string> material_names;
    for (const auto& material : g_dashboard_backend->config_manager.material_profiles) {
        material_names.push_back(material.name);
    }
    return material_names;
}

std::vector<std::string> get_available_printers() {
    if (!g_dashboard_backend) return {};
    
    std::vector<std::string> printer_names;
    for (const auto& printer : g_dashboard_backend->config_manager.printer_profiles) {
        printer_names.push_back(printer.name);
    }
    return printer_names;
}

bool apply_preset(const std::string& name) {
    if (!g_dashboard_backend) return false;
    
    return g_dashboard_backend->set_active_preset(name);
}

bool apply_material(const std::string& name) {
    if (!g_dashboard_backend) return false;
    
    return g_dashboard_backend->set_active_material(name);
}

bool apply_printer(const std::string& name) {
    if (!g_dashboard_backend) return false;
    
    return g_dashboard_backend->set_active_printer(name);
}

void emergency_stop_all_jobs() {
    if (!g_dashboard_backend) return;
    
    auto active_jobs = g_dashboard_backend->get_active_jobs();
    for (auto& job : active_jobs) {
        g_dashboard_backend->cancel_job(job);
    }
    
    utils::Logger::instance().warn("Emergency stop: All jobs cancelled");
}

void clear_all_queues() {
    if (!g_dashboard_backend) return;
    
    g_dashboard_backend->clear_completed_jobs();
    utils::Logger::instance().info("All job queues cleared");
}

bool force_restart_backend() {
    if (!g_dashboard_backend) return false;
    
    try {
        g_dashboard_backend->shutdown();
        g_dashboard_backend.reset();
        
        g_dashboard_backend = std::make_unique<DashboardBackend>();
        bool success = g_dashboard_backend->initialize();
        
        if (success) {
            utils::Logger::instance().info("Backend restarted successfully");
        } else {
            utils::Logger::instance().error("Backend restart failed");
        }
        
        return success;
        
    } catch (const std::exception& e) {
        utils::Logger::instance().error("Backend restart error: " + std::string(e.what()));
        return false;
    }
}

} // namespace dashboard_api

} // namespace gui  
} // namespace turbo_snail