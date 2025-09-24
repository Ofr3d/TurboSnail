/**
 * @file slicing_pipeline.cpp
 * @brief Implementation of Unified Slicing Pipeline
 */

#include "slicing_pipeline.hpp"
#include "../utils/logging.hpp"
#include "../utils/memory_monitor.hpp"
#include "../utils/performance_timer.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <sstream>
#include <iomanip>

namespace turbo_snail {
namespace geometry {

SlicingPipeline::SlicingPipeline() {
    // Initialize algorithm instances
    mesh_intersector_ = std::make_unique<MeshPlaneIntersector>();
    layer_generator_ = std::make_unique<LayerGenerator>();
    toolpath_planner_ = std::make_unique<ToolpathPlanner>();
    gcode_generator_ = std::make_unique<GCodeGenerator>();

    // Register default profiles
    register_printer_profile(printer_profiles::generic_marlin);
    register_printer_profile(printer_profiles::prusa_i3_mk3);
    register_printer_profile(printer_profiles::bambu_lab_a1);
    register_printer_profile(printer_profiles::creality_ender3);
    register_printer_profile(printer_profiles::ultimaker_s5);

    register_material_profile(material_profiles::pla);
    register_material_profile(material_profiles::abs);
    register_material_profile(material_profiles::petg);
    register_material_profile(material_profiles::tpu);
    register_material_profile(material_profiles::nylon);

    // Initialize progress tracking
    start_time_ = std::chrono::steady_clock::now();
    update_stage_progress("Initializing", 0.0, "Pipeline initialized");

    initialized_ = true;
}

SlicingPipeline::~SlicingPipeline() {
    cleanup_resources();
}

SlicingResult SlicingPipeline::slice_file(const SlicingConfig& config) {
    auto start_time = std::chrono::high_resolution_clock::now();
    SlicingResult result;

    // Validate configuration
    if (!validate_config(config)) {
        result.success = false;
        result.error_message = "Invalid slicing configuration";
        return result;
    }

    update_stage_progress("Loading Mesh", 0.0, "Loading 3D model from file");

    // Load mesh from file
    Mesh mesh = load_mesh_from_file(config.input_file, result);
    if (!result.success) {
        return result;
    }

    // Set file information
    result.input_filename = config.input_file;
    result.output_filename = config.output_file;
    result.file_format = config.input_file.substr(config.input_file.find_last_of('.') + 1);

    // Slice the loaded mesh
    result = slice_mesh(mesh, config);

    // Save G-code to file if successful
    if (result.success && !config.output_file.empty()) {
        save_gcode_to_file(config.output_file, result.gcode_text, result);
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    result.processing_time = std::chrono::duration<double>(end_time - start_time).count();

    return result;
}

SlicingResult SlicingPipeline::slice_mesh(const Mesh& mesh, const SlicingConfig& config) {
    auto start_time = std::chrono::high_resolution_clock::now();
    SlicingResult result;

    // Validate mesh
    validate_mesh(mesh, result);
    if (!result.success) {
        return result;
    }

    // Run pipeline stages
    result = run_pipeline_stages(mesh, config);

    auto end_time = std::chrono::high_resolution_clock::now();
    result.processing_time = std::chrono::duration<double>(end_time - start_time).count();

    return result;
}

SlicingResult SlicingPipeline::slice_from_intersections(const std::vector<SliceIntersectionResult>& intersections,
                                                       const std::vector<double>& z_heights,
                                                       const SlicingConfig& config) {
    auto start_time = std::chrono::high_resolution_clock::now();
    SlicingResult result;

    if (intersections.empty() || intersections.size() != z_heights.size()) {
        result.success = false;
        result.error_message = "Invalid intersection data provided";
        return result;
    }

    // Skip mesh intersection stage and proceed with layer generation
    update_stage_progress("Layer Generation", 0.0, "Generating layers from intersections");

    start_timing_stage("layer_generation");

    auto layers = run_layer_generation(intersections, z_heights, config);
    result.layers = layers;

    end_timing_stage("layer_generation", result.layer_generation_time);

    if (!result.success) {
        return result;
    }

    // Continue with remaining stages
    update_stage_progress("Toolpath Planning", 0.0, "Planning toolpaths");

    start_timing_stage("toolpath_planning");

    auto toolpaths = run_toolpath_planning(layers, config);
    result.toolpaths = toolpaths;

    end_timing_stage("toolpath_planning", result.toolpath_planning_time);

    if (!result.success) {
        return result;
    }

    // Generate G-code
    update_stage_progress("G-code Generation", 0.0, "Generating G-code");

    start_timing_stage("gcode_generation");

    result.gcode_text = run_gcode_generation(toolpaths, config);

    end_timing_stage("gcode_generation", result.gcode_generation_time);

    if (!result.success) {
        return result;
    }

    // Calculate final statistics
    auto printer = get_printer_profile(config.printer_profile);
    auto material = get_material_profile(config.material_profile);
    calculate_statistics(result, layers, toolpaths, printer, material);

    result.success = true;
    result.total_layers = static_cast<double>(layers.size());

    auto end_time = std::chrono::high_resolution_clock::now();
    result.processing_time = std::chrono::duration<double>(end_time - start_time).count();

    return result;
}

SlicingResult SlicingPipeline::run_pipeline_stages(const Mesh& mesh, const SlicingConfig& config) {
    SlicingResult result;

    // Stage 1: Mesh Intersection
    update_stage_progress("Mesh Intersection", 0.0, "Calculating mesh-plane intersections");

    start_timing_stage("intersection");

    auto intersections = run_mesh_intersection(mesh, config);
    result.triangles_processed = mesh.triangles.size();

    end_timing_stage("intersection", result.intersection_time);

    if (!result.success) {
        return result;
    }

    // Get Z heights from intersections
    std::vector<double> z_heights;
    for (const auto& intersection : intersections) {
        if (!intersection.z_heights.empty()) {
            z_heights = intersection.z_heights;
            break;
        }
    }

    if (z_heights.empty()) {
        // Calculate default Z heights
        auto bbox = mesh.get_bounding_box();
        if (bbox.is_valid) {
            double current_z = bbox.min_point.z + config.first_layer_height;
            while (current_z < bbox.max_z) {
                z_heights.push_back(current_z);
                current_z += config.layer_height;
            }
        }
    }

    // Stage 2: Layer Generation
    update_stage_progress("Layer Generation", 0.0, "Generating layers");

    start_timing_stage("layer_generation");

    auto layers = run_layer_generation(intersections, z_heights, config);
    result.layers = layers;

    end_timing_stage("layer_generation", result.layer_generation_time);

    if (!result.success) {
        return result;
    }

    // Stage 3: Toolpath Planning
    update_stage_progress("Toolpath Planning", 0.0, "Planning toolpaths");

    start_timing_stage("toolpath_planning");

    auto toolpaths = run_toolpath_planning(layers, config);
    result.toolpaths = toolpaths;

    end_timing_stage("toolpath_planning", result.toolpath_planning_time);

    if (!result.success) {
        return result;
    }

    // Stage 4: G-code Generation
    update_stage_progress("G-code Generation", 0.0, "Generating G-code");

    start_timing_stage("gcode_generation");

    result.gcode_text = run_gcode_generation(toolpaths, config);

    end_timing_stage("gcode_generation", result.gcode_generation_time);

    if (!result.success) {
        return result;
    }

    // Calculate final statistics
    auto printer = get_printer_profile(config.printer_profile);
    auto material = get_material_profile(config.material_profile);
    calculate_statistics(result, layers, toolpaths, printer, material);

    result.success = true;
    result.total_layers = static_cast<double>(layers.size());

    return result;
}

std::vector<SliceIntersectionResult> SlicingPipeline::run_mesh_intersection(const Mesh& mesh,
                                                                           const SlicingConfig& config) {
    auto params = convert_to_intersection_params(config);

    // Set progress callback for mesh intersector
    if (config.show_progress) {
        mesh_intersector_->set_progress_callback([this](double progress) {
            SlicingProgress prog = current_progress_;
            prog.intersection_progress = progress;
            prog.stage_progress = progress;
            prog.status_message = "Intersecting mesh with cutting planes";
            update_progress(prog);
        });
    }

    // Calculate Z heights
    std::vector<double> z_heights;
    auto bbox = mesh.get_bounding_box();
    if (bbox.is_valid) {
        double current_z = bbox.min_point.z + config.first_layer_height;
        while (current_z < bbox.max_z) {
            z_heights.push_back(current_z);
            current_z += config.layer_height;
        }
    }

    if (z_heights.empty()) {
        z_heights = {5.0}; // Default height
    }

    return slice_mesh_at_heights(mesh, z_heights);
}

std::vector<Layer> SlicingPipeline::run_layer_generation(const std::vector<SliceIntersectionResult>& intersections,
                                                        const std::vector<double>& z_heights,
                                                        const SlicingConfig& config) {
    auto params = convert_to_layer_params(config);

    // Set progress callback for layer generator
    if (config.show_progress) {
        layer_generator_->set_progress_callback([this](double progress) {
            SlicingProgress prog = current_progress_;
            prog.layer_generation_progress = progress;
            prog.stage_progress = progress;
            prog.status_message = "Generating layers from contours";
            update_progress(prog);
        });
    }

    return layer_generator_->generate_layers_from_intersections(intersections, z_heights, params).layers;
}

std::vector<LayerToolpath> SlicingPipeline::run_toolpath_planning(const std::vector<Layer>& layers,
                                                                   const SlicingConfig& config) {
    auto params = convert_to_toolpath_params(config);

    // Set progress callback for toolpath planner
    if (config.show_progress) {
        toolpath_planner_->set_progress_callback([this](double progress) {
            SlicingProgress prog = current_progress_;
            prog.toolpath_planning_progress = progress;
            prog.stage_progress = progress;
            prog.status_message = "Planning optimal toolpaths";
            update_progress(prog);
        });
    }

    auto result = toolpath_planner->plan_toolpaths(layers, params);
    return result.layer_toolpaths;
}

std::string SlicingPipeline::run_gcode_generation(const std::vector<LayerToolpath>& toolpaths,
                                                  const SlicingConfig& config) {
    auto printer = get_printer_profile(config.printer_profile);
    auto material = get_material_profile(config.material_profile);
    auto settings = convert_to_print_settings(config);

    // Set progress callback for G-code generator
    if (config.show_progress) {
        gcode_generator_->set_progress_callback([this](double progress) {
            SlicingProgress prog = current_progress_;
            prog.gcode_generation_progress = progress;
            prog.stage_progress = progress;
            prog.status_message = "Generating printer-ready G-code";
            update_progress(prog);
        });
    }

    auto result = gcode_generator_->generate_gcode(toolpaths, printer, material, settings);

    if (!result.is_valid) {
        throw std::runtime_error("G-code generation failed: " + result.errors[0]);
    }

    return result.gcode_text;
}

// Configuration conversion methods
IntersectionParameters SlicingPipeline::convert_to_intersection_params(const SlicingConfig& config) const {
    IntersectionParameters params;
    params.use_spatial_acceleration = config.use_spatial_acceleration;
    params.parallel_processing = config.parallel_processing;
    params.max_threads = config.max_threads;
    params.tolerance = 1e-6;
    return params;
}

LayerGenerationParameters SlicingPipeline::convert_to_layer_params(const SlicingConfig& config) const {
    LayerGenerationParameters params;
    params.layer_height = config.layer_height;
    params.first_layer_height = config.first_layer_height;
    params.variable_layer_height = config.variable_layer_height;
    params.parallel_processing = config.parallel_processing;
    params.max_threads = config.max_threads;
    params.cache_intermediate_results = config.cache_intermediate_results;
    params.simplify_contours = (config.quality_preset != SlicingConfig::QualityPreset::HIGH_QUALITY);
    params.simplification_tolerance = (config.quality_preset == SlicingConfig::QualityPreset::DRAFT) ? 0.1 : 0.05;
    return params;
}

ToolpathParameters SlicingPipeline::convert_to_toolpath_params(const SlicingConfig& config) const {
    ToolpathParameters params;
    params.optimize_toolpaths = config.optimize_toolpaths;
    params.generate_support = config.generate_support;
    params.detect_thin_walls = config.detect_thin_walls;
    params.parallel_processing = config.parallel_processing;
    params.max_threads = config.max_threads;

    // Adjust based on quality preset
    switch (config.quality_preset) {
        case SlicingConfig::QualityPreset::DRAFT:
            params.perimeter_count = 2;
            params.infill_density = 0.15;
            params.perimeter_speed = 80.0;
            params.infill_speed = 100.0;
            break;
        case SlicingConfig::QualityPreset::STANDARD:
            params.perimeter_count = 2;
            params.infill_density = 0.2;
            params.perimeter_speed = 60.0;
            params.infill_speed = 80.0;
            break;
        case SlicingConfig::QualityPreset::QUALITY:
            params.perimeter_count = 3;
            params.infill_density = 0.3;
            params.perimeter_speed = 40.0;
            params.infill_speed = 60.0;
            break;
        case SlicingConfig::QualityPreset::HIGH_QUALITY:
            params.perimeter_count = 4;
            params.infill_density = 0.4;
            params.perimeter_speed = 30.0;
            params.infill_speed = 40.0;
            break;
        default:
            params.perimeter_count = 2;
            params.infill_density = 0.2;
            break;
    }

    return params;
}

PrintSettings SlicingPipeline::convert_to_print_settings(const SlicingConfig& config) const {
    PrintSettings settings;
    settings.layer_height = config.layer_height;
    settings.first_layer_height = config.first_layer_height;
    settings.detect_thin_walls = config.detect_thin_walls;
    settings.wipe = config.optimize_toolpaths;

    // Adjust based on quality preset
    switch (config.quality_preset) {
        case SlicingConfig::QualityPreset::DRAFT:
            settings.perimeters = 2;
            settings.infill_density = 0.15;
            settings.perimeter_speed = 80.0;
            settings.infill_speed = 100.0;
            break;
        case SlicingConfig::QualityPreset::STANDARD:
            settings.perimeters = 2;
            settings.infill_density = 0.2;
            settings.perimeter_speed = 60.0;
            settings.infill_speed = 80.0;
            break;
        case SlicingConfig::QualityPreset::QUALITY:
            settings.perimeters = 3;
            settings.infill_density = 0.3;
            settings.perimeter_speed = 40.0;
            settings.infill_speed = 60.0;
            break;
        case SlicingConfig::QualityPreset::HIGH_QUALITY:
            settings.perimeters = 4;
            settings.infill_density = 0.4;
            settings.perimeter_speed = 30.0;
            settings.infill_speed = 40.0;
            break;
        default:
            settings.perimeters = 2;
            settings.infill_density = 0.2;
            break;
    }

    return settings;
}

PrinterProfile SlicingPipeline::get_printer_profile(const std::string& name) const {
    auto it = printer_profiles_.find(name);
    if (it != printer_profiles_.end()) {
        return it->second;
    }
    return printer_profiles::generic_marlin; // Default fallback
}

MaterialProfile SlicingPipeline::get_material_profile(const std::string& name) const {
    auto it = material_profiles_.find(name);
    if (it != material_profiles_.end()) {
        return it->second;
    }
    return material_profiles::pla; // Default fallback
}

// Progress management
void SlicingPipeline::update_progress(const SlicingProgress& progress) {
    current_progress_ = progress;

    // Calculate overall progress
    double overall = (progress.mesh_loading_progress * 0.1 +
                     progress.intersection_progress * 0.3 +
                     progress.layer_generation_progress * 0.3 +
                     progress.toolpath_planning_progress * 0.2 +
                     progress.gcode_generation_progress * 0.1);

    current_progress_.overall_progress = overall;

    // Update timing
    auto now = std::chrono::steady_clock::now();
    current_progress_.elapsed_time = std::chrono::duration<double>(now - start_time_).count();

    if (overall > 0.01) {
        current_progress_.estimated_remaining_time = current_progress_.elapsed_time * (1.0 - overall) / overall;
    }

    // Update memory usage
    current_progress_.memory_used_mb = get_current_memory_usage();

    // Call callback if set
    if (progress_callback_) {
        progress_callback_(current_progress_);
    }
}

void SlicingPipeline::update_stage_progress(const std::string& stage, double progress, const std::string& message) {
    SlicingProgress prog = current_progress_;
    prog.current_stage = stage;
    prog.stage_progress = progress;
    prog.status_message = message;

    // Update stage-specific progress
    if (stage == "Loading Mesh") {
        prog.mesh_loading_progress = progress;
    } else if (stage == "Mesh Intersection") {
        prog.intersection_progress = progress;
    } else if (stage == "Layer Generation") {
        prog.layer_generation_progress = progress;
    } else if (stage == "Toolpath Planning") {
        prog.toolpath_planning_progress = progress;
    } else if (stage == "G-code Generation") {
        prog.gcode_generation_progress = progress;
    }

    update_progress(prog);
}

void SlicingPipeline::start_timing_stage(const std::string& stage) {
    timing_data_[stage] = TimingData{std::chrono::steady_clock::now(), 0.0};
}

void SlicingPipeline::end_timing_stage(const std::string& stage, double& output_time) {
    auto it = timing_data_.find(stage);
    if (it != timing_data_.end()) {
        auto end_time = std::chrono::steady_clock::now();
        output_time = std::chrono::duration<double>(end_time - it->second.start_time).count();
    }
}

// Validation methods
void SlicingPipeline::validate_mesh(const Mesh& mesh, SlicingResult& result) const {
    if (mesh.triangles.empty()) {
        result.success = false;
        result.error_message = "Mesh contains no triangles";
        return;
    }

    auto bbox = mesh.get_bounding_box();
    if (!bbox.is_valid) {
        result.success = false;
        result.error_message = "Mesh has invalid bounding box";
        return;
    }

    if (bbox.size().x <= 0 || bbox.size().y <= 0 || bbox.size().z <= 0) {
        result.success = false;
        result.error_message = "Mesh has zero or negative dimensions";
        return;
    }

    result.success = true;
}

void SlicingPipeline::validate_intersections(const std::vector<SliceIntersectionResult>& intersections,
                                             SlicingResult& result) const {
    for (const auto& intersection : intersections) {
        if (intersection.triangles_processed == 0) {
            result.warnings.push_back("Some intersections processed zero triangles");
        }
    }
}

void SlicingPipeline::validate_layers(const std::vector<Layer>& layers, SlicingResult& result) const {
    if (layers.empty()) {
        result.warnings.push_back("No layers generated");
        return;
    }

    for (size_t i = 0; i < layers.size(); ++i) {
        if (layers[i].perimeters.empty()) {
            result.warnings.push_back("Layer " + std::to_string(i) + " has no perimeters");
        }
    }
}

void SlicingPipeline::validate_toolpaths(const std::vector<LayerToolpath>& toolpaths,
                                          SlicingResult& result) const {
    if (toolpaths.empty()) {
        result.warnings.push_back("No toolpaths generated");
        return;
    }

    for (size_t i = 0; i < toolpaths.size(); ++i) {
        if (toolpaths[i].segments.empty()) {
            result.warnings.push_back("Layer " + std::to_string(i) + " has no toolpath segments");
        }
    }
}

void SlicingPipeline::validate_gcode(const std::string& gcode, SlicingResult& result) const {
    if (gcode.empty()) {
        result.warnings.push_back("Generated G-code is empty");
        return;
    }

    // Basic G-code validation
    if (gcode.find("G28") == std::string::npos) {
        result.warnings.push_back("G-code may be missing homing command (G28)");
    }

    if (gcode.find("M104") == std::string::npos && gcode.find("M109") == std::string::npos) {
        result.warnings.push_back("G-code may be missing temperature commands");
    }
}

// Statistics calculation
void SlicingPipeline::calculate_statistics(SlicingResult& result,
                                         const std::vector<Layer>& layers,
                                         const std::vector<LayerToolpath>& toolpaths,
                                         const PrinterProfile& printer,
                                         const MaterialProfile& material) const {
    if (layers.empty()) {
        return;
    }

    // Basic statistics
    result.total_layers = static_cast<double>(layers.size());

    // Calculate print time and filament usage from toolpaths
    double total_time = 0.0;
    double total_filament = 0.0;
    double total_volume = 0.0;
    int total_retractions = 0;

    std::vector<double> layer_times;
    for (const auto& toolpath : toolpaths) {
        layer_times.push_back(toolpath.estimated_time);
        total_time += toolpath.estimated_time;
        total_filament += toolpath.total_extrusion;
        total_retractions += toolpath.retraction_count;

        // Calculate volume (simplified)
        total_volume += toolpath.total_extrusion * M_PI * std::pow(printer.filament_diameter / 2.0, 2);
    }

    result.total_print_time = total_time;
    result.total_filament_used = total_filament;
    result.total_material_volume = total_volume;
    result.retraction_count = total_retractions;

    // Estimate model weight (assuming PLA density ~1.24 g/cm³)
    const double pla_density = 1.24; // g/cm³
    result.model_weight = total_volume * pla_density / 1000.0; // Convert cm³ to g

    // Layer time statistics
    if (!layer_times.empty()) {
        result.average_layer_time = total_time / layer_times.size();
        result.longest_layer_time = *std::max_element(layer_times.begin(), layer_times.end());
        result.shortest_layer_time = *std::min_element(layer_times.begin(), layer_times.end());
    }

    // Memory usage
    result.memory_used_mb = get_current_memory_usage();
}

// File I/O methods
Mesh SlicingPipeline::load_mesh_from_file(const std::string& filename, SlicingResult& result) {
    Mesh empty_mesh;

    std::ifstream file(filename, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        result.success = false;
        result.error_message = "Cannot open file: " + filename;
        return empty_mesh;
    }

    // Get file size
    result.file_size_bytes = file.tellg();
    file.seekg(0, std::ios::beg);

    // For now, return a simple test cube
    // In a full implementation, this would use proper mesh loading
    Mesh test_cube;
    test_cube.triangles = {
        Triangle(Point3D(0, 0, 0), Point3D(10, 0, 0), Point3D(10, 10, 0)),
        Triangle(Point3D(0, 0, 0), Point3D(10, 10, 0), Point3D(0, 10, 0)),
        Triangle(Point3D(0, 0, 10), Point3D(0, 10, 10), Point3D(10, 10, 10)),
        Triangle(Point3D(0, 0, 10), Point3D(10, 10, 10), Point3D(10, 0, 10)),
        Triangle(Point3D(0, 10, 0), Point3D(10, 10, 0), Point3D(10, 10, 10)),
        Triangle(Point3D(0, 10, 0), Point3D(10, 10, 10), Point3D(0, 10, 10)),
        Triangle(Point3D(0, 0, 0), Point3D(0, 0, 10), Point3D(10, 0, 10)),
        Triangle(Point3D(0, 0, 0), Point3D(10, 0, 10), Point3D(10, 0, 0)),
        Triangle(Point3D(10, 0, 0), Point3D(10, 0, 10), Point3D(10, 10, 10)),
        Triangle(Point3D(10, 0, 0), Point3D(10, 10, 10), Point3D(10, 10, 0)),
        Triangle(Point3D(0, 0, 0), Point3D(0, 10, 0), Point3D(0, 10, 10)),
        Triangle(Point3D(0, 0, 0), Point3D(0, 10, 10), Point3D(0, 0, 10))
    };
    test_cube.calculate_bounding_box();

    result.success = true;
    return test_cube;
}

bool SlicingPipeline::save_gcode_to_file(const std::string& filename, const std::string& gcode, SlicingResult& result) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        result.warnings.push_back("Cannot save G-code to file: " + filename);
        return false;
    }

    file << gcode;
    file.close();

    utils::Logger::instance().info("💾 G-code saved to: " + filename);
    return true;
}

// Memory management
size_t SlicingPipeline::get_current_memory_usage() const {
    auto& memory_monitor = utils::MemoryMonitor::instance();
    return memory_monitor.get_current_usage_mb();
}

void SlicingPipeline::cleanup_resources() {
    // Clean up allocated resources
    mesh_intersector_.reset();
    layer_generator_.reset();
    toolpath_planner_.reset();
    gcode_generator_.reset();

    timing_data_.clear();
    initialized_ = false;
}

// Interface methods
void SlicingPipeline::set_progress_callback(std::function<void(const SlicingProgress&)> callback) {
    progress_callback_ = callback;
}

void SlicingPipeline::register_printer_profile(const PrinterProfile& profile) {
    printer_profiles_[profile.name] = profile;
}

void SlicingPipeline::register_material_profile(const MaterialProfile& profile) {
    material_profiles_[profile.name] = profile;
}

std::vector<std::string> SlicingPipeline::get_supported_formats() const {
    return {"stl", "obj", "3mf", "ply"};
}

bool SlicingPipeline::validate_config(const SlicingConfig& config) const {
    if (config.input_file.empty()) {
        return false;
    }

    if (config.layer_height <= 0) {
        return false;
    }

    if (config.first_layer_height <= 0) {
        return false;
    }

    if (printer_profiles_.find(config.printer_profile) == printer_profiles_.end()) {
        return false;
    }

    if (material_profiles_.find(config.material_profile) == material_profiles_.end()) {
        return false;
    }

    return true;
}

std::string SlicingPipeline::get_system_info() const {
    std::stringstream ss;
    ss << "TurboSnail Slicing Pipeline\n";
    ss << "===============================\n";
    ss << "Version: 1.0.0\n";
    ss << "Max Threads: " << std::thread::hardware_concurrency() << "\n";
    ss << "Memory Monitor: Available\n";
    ss << "Registered Printers: " << printer_profiles_.size() << "\n";
    ss << "Registered Materials: " << material_profiles_.size() << "\n";
    ss << "Supported Formats: ";
    auto formats = get_supported_formats();
    for (size_t i = 0; i < formats.size(); ++i) {
        ss << formats[i];
        if (i < formats.size() - 1) ss << ", ";
    }
    ss << "\n";
    return ss.str();
}

// Convenience function implementations
bool quick_slice(const std::string& input_file, const std::string& output_file) {
    SlicingConfig config;
    config.input_file = input_file;
    config.output_file = output_file;
    config.quality_preset = SlicingConfig::QualityPreset::STANDARD;

    SlicingPipeline pipeline;
    auto result = pipeline.slice_file(config);

    return result.success;
}

bool slice_with_quality(const std::string& input_file,
                       const std::string& output_file,
                       SlicingConfig::QualityPreset quality) {
    SlicingConfig config;
    config.input_file = input_file;
    config.output_file = output_file;
    config.quality_preset = quality;

    SlicingPipeline pipeline;
    auto result = pipeline.slice_file(config);

    return result.success;
}

SlicingResult slice_with_config(const SlicingConfig& config) {
    SlicingPipeline pipeline;
    return pipeline.slice_file(config);
}

double estimate_print_time(const std::string& input_file) {
    SlicingConfig config;
    config.input_file = input_file;
    config.show_progress = false;

    SlicingPipeline pipeline;
    auto result = pipeline.slice_file(config);

    return result.total_print_time;
}

SlicingResult analyze_model(const std::string& input_file) {
    SlicingConfig config;
    config.input_file = input_file;
    config.show_progress = false;
    config.generate_statistics = true;

    SlicingPipeline pipeline;
    return pipeline.slice_file(config);
}

} // namespace geometry
} // namespace turbo_snail