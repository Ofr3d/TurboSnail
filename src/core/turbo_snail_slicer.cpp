#include "mako_slicer.hpp"
#include "geometry/mesh_analyzer.hpp"
// #include "geometry/cgal_mesh_processor.hpp"  // Temporarily disabled until Boost/CGAL fixed
#include "slicing/precision_slicer.hpp"
#include "gcode/gcode_generator.hpp"
#include "ai/orientation_optimizer.hpp"
#include <filesystem>
#include <iostream>
#include <chrono>

namespace turbo_snail {

/**
 * @brief Private implementation class (PIMPL pattern)
 * 
 * This keeps all the complex implementation details hidden from the header,
 * making the API clean and reducing compile times.
 */
class TurboSnailSlicer::Impl {
public:
    // Configuration flags
    bool verbose_enabled = false;
    bool ai_optimization_enabled = false;
    bool mesh_repair_enabled = true;
    bool multithreading_enabled = true;
    
    // Statistics tracking
    std::chrono::high_resolution_clock::time_point start_time;
    
    // Currently loaded mesh
    geometry::Mesh current_mesh;
    geometry::MeshAnalysisResult mesh_analysis;
    
    // Slicing results for G-code generation
    slicing::SlicingResult current_slicing_result;
    
    // Processing subsystems
    std::unique_ptr<geometry::CGALMeshProcessor> mesh_processor;
    std::unique_ptr<slicing::PrecisionSlicer> slicer;
    std::unique_ptr<gcode::GCodeGenerator> gcode_generator;
    std::unique_ptr<ai::OrientationOptimizer> ai_optimizer;
    
    // Initialize subsystems
    void initialize_subsystems() {
        mesh_processor = std::make_unique<geometry::CGALMeshProcessor>();
        slicer = std::make_unique<slicing::PrecisionSlicer>();
        gcode_generator = std::make_unique<gcode::GCodeGenerator>();
        ai_optimizer = std::make_unique<ai::OrientationOptimizer>();
    }
    
    void start_timing() {
        start_time = std::chrono::high_resolution_clock::now();
    }
    
    double get_elapsed_seconds() {
        auto now = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(now - start_time);
        return duration.count() / 1000.0;
    }
};

// ============================================================================
// CONSTRUCTOR & DESTRUCTOR
// ============================================================================

TurboSnailSlicer::TurboSnailSlicer() 
    : impl_(std::make_unique<Impl>())
    , logger_(utils::Logger::instance()) {
    
    logger_.info("🚀 TurboSnailSlicer initialized");
    logger_.info("Version: 1.0.0 (Production Grade)");
    
    // Log available features
    std::string features = "Features: ";
    #ifdef MAKO_HAS_ASSIMP
    features += "Assimp ";
    #endif
    #ifdef MAKO_HAS_CGAL
    features += "CGAL ";
    #endif
    #ifdef MAKO_HAS_OPENCASCADE
    features += "OpenCASCADE ";
    #endif
    #ifdef MAKO_HAS_TBB
    features += "TBB ";
    #endif
    #ifdef MAKO_HAS_EMBREE
    features += "Embree ";
    #endif
    
    logger_.info(features);
}

TurboSnailSlicer::~TurboSnailSlicer() {
    logger_.info("TurboSnailSlicer shutdown complete");
}

// ============================================================================
// MAIN API IMPLEMENTATION
// ============================================================================

SlicingResult TurboSnailSlicer::slice_file(const std::string& input_file, 
                                   const SlicingParameters& params,
                                   ProgressCallback progress_callback) {
    
    SlicingResult result;
    impl_->start_timing();
    
    logger_.info("🎯 Starting slicing process for: " + input_file);
    
    try {
        // Phase 1: Load and validate mesh (0-30%)
        report_progress(progress_callback, "Loading", 0.0, "Loading 3D model file...");
        auto load_result = load_and_validate_mesh(input_file, progress_callback);
        
        if (!load_result.success) {
            return load_result; // Early return on load failure
        }
        
        // Copy mesh information to final result
        result.triangle_count = load_result.triangle_count;
        result.input_format = load_result.input_format;
        result.model_name = load_result.model_name;
        result.mesh_is_manifold = load_result.mesh_is_manifold;
        result.mesh_is_watertight = load_result.mesh_is_watertight;
        result.mesh_issues_fixed = load_result.mesh_issues_fixed;
        
        // Phase 2: Process mesh and generate layers (30-70%)
        report_progress(progress_callback, "Slicing", 0.3, "Generating layers...");
        auto process_result = process_mesh(impl_->current_mesh, params, progress_callback);
        
        if (!process_result.success) {
            return process_result;
        }
        
        // Copy processing information
        result.layer_count = process_result.layer_count;
        result.total_height = process_result.total_height;
        result.estimated_print_time = process_result.estimated_print_time;
        result.filament_used = process_result.filament_used;
        
        // Phase 3: Generate G-code (70-100%)
        report_progress(progress_callback, "G-code Generation", 0.7, "Generating printer commands...");
        auto gcode_result = generate_gcode(params, progress_callback);
        
        if (!gcode_result.success) {
            return gcode_result;
        }
        
        // Final result assembly
        result.success = true;
        result.gcode_file = gcode_result.gcode_file;
        result.gcode_lines = gcode_result.gcode_lines;
        
        double total_time = impl_->get_elapsed_seconds();
        logger_.info("✅ Slicing completed successfully in " + std::to_string(total_time) + " seconds");
        
        report_progress(progress_callback, "Complete", 1.0, 
                       "Slicing complete! Generated " + std::to_string(result.layer_count) + " layers");
        
    } catch (const std::exception& e) {
        result.success = false;
        result.error_message = "Unexpected error during slicing: " + std::string(e.what());
        logger_.error(result.error_message);
    }
    
    return result;
}

SlicingResult TurboSnailSlicer::validate_file(const std::string& input_file) {
    SlicingResult result;
    
    logger_.info("🔍 Validating file: " + input_file);
    
    // Quick file existence check
    if (!std::filesystem::exists(input_file)) {
        result.error_message = "File does not exist: " + input_file;
        logger_.error(result.error_message);
        return result;
    }
    
    // Load file and get basic statistics
    auto read_result = io::FileReaderFactory::read_file(input_file);
    
    if (!read_result.success) {
        result.error_message = read_result.error_message;
        return result;
    }
    
    // Basic validation successful
    result.success = true;
    result.triangle_count = read_result.mesh.triangles.size();
    result.input_format = read_result.detected_format;
    result.model_name = read_result.model_name;
    
    logger_.info("✅ File validation successful: " + std::to_string(result.triangle_count) + " triangles");
    
    return result;
}

std::vector<std::string> TurboSnailSlicer::get_supported_formats() const {
    return io::FileReaderFactory::get_supported_extensions();
}

std::string TurboSnailSlicer::get_version_info() const {
    std::string version = "TurboSnailSlicer 1.0.0 (Production Grade)\\n";
    
    #ifdef MAKO_HAS_ASSIMP
    version += "- Assimp: Multi-format 3D model loading\\n";
    #endif
    #ifdef MAKO_HAS_CGAL
    version += "- CGAL: Advanced computational geometry\\n";
    #endif
    #ifdef MAKO_HAS_OPENCASCADE
    version += "- OpenCASCADE: CAD kernel for STEP support\\n";
    #endif
    #ifdef MAKO_HAS_TBB
    version += "- Intel TBB: Parallel processing\\n";
    #endif
    #ifdef MAKO_HAS_EMBREE
    version += "- Intel Embree: High-performance ray tracing\\n";
    #endif
    
    return version;
}

// ============================================================================
// CONFIGURATION METHODS
// ============================================================================

void TurboSnailSlicer::set_verbose(bool verbose) {
    impl_->verbose_enabled = verbose;
    logger_.set_level(verbose ? utils::LogLevel::DEBUG : utils::LogLevel::INFO);
}

void TurboSnailSlicer::set_log_file(const std::string& log_file) {
    // TODO: Implement log file redirection
    logger_.info("Log file setting requested: " + log_file);
}

void TurboSnailSlicer::enable_ai_optimization(bool enable) {
    impl_->ai_optimization_enabled = enable;
    logger_.info(enable ? "AI optimization enabled" : "AI optimization disabled");
}

void TurboSnailSlicer::enable_mesh_repair(bool enable) {
    impl_->mesh_repair_enabled = enable;
    logger_.info(enable ? "Mesh repair enabled" : "Mesh repair disabled");
}

void TurboSnailSlicer::enable_multithreading(bool enable) {
    impl_->multithreading_enabled = enable;
    logger_.info(enable ? "Multithreading enabled" : "Multithreading disabled");
}

// ============================================================================
// INTERNAL IMPLEMENTATION METHODS
// ============================================================================

SlicingResult TurboSnailSlicer::load_and_validate_mesh(const std::string& input_file, ProgressCallback progress) {
    SlicingResult result;
    
    // Load file
    report_progress(progress, "Loading", 0.05, "Reading file...");
    auto read_result = io::FileReaderFactory::read_file(input_file);
    
    if (!read_result.success) {
        result.error_message = read_result.error_message;
        return result;
    }
    
    impl_->current_mesh = std::move(read_result.mesh);
    result.triangle_count = impl_->current_mesh.triangles.size();
    result.input_format = read_result.detected_format;
    result.model_name = read_result.model_name;
    
    logger_.info("Loaded " + std::to_string(result.triangle_count) + " triangles");
    
    // Analyze mesh quality
    report_progress(progress, "Loading", 0.15, "Analyzing mesh quality...");
    
    geometry::MeshAnalyzer analyzer;
    impl_->mesh_analysis = analyzer.analyze(impl_->current_mesh);
    
    result.mesh_is_manifold = impl_->mesh_analysis.is_manifold;
    result.mesh_is_watertight = impl_->mesh_analysis.is_watertight;
    
    logger_.info("Mesh analysis - Manifold: " + 
                (result.mesh_is_manifold ? "Yes" : "No") + 
                ", Watertight: " + 
                (result.mesh_is_watertight ? "Yes" : "No"));
    
    // Repair mesh if needed and enabled
    if (impl_->mesh_repair_enabled && (!result.mesh_is_manifold || !result.mesh_is_watertight)) {
        report_progress(progress, "Loading", 0.25, "Repairing mesh issues...");
        
        // Initialize mesh processor if not already done
        if (!impl_->mesh_processor) {
            impl_->initialize_subsystems();
        }
        
        // Use CGAL mesh processor for repair
        geometry::CGALProcessingOptions repair_options;
        repair_options.fix_self_intersections = true;
        repair_options.remove_degenerate_faces = true;
        repair_options.merge_duplicate_vertices = true;
        repair_options.fill_holes = true;
        repair_options.orient_faces_consistently = true;
        repair_options.verbose_output = impl_->verbose_enabled;
        
        auto repair_result = impl_->mesh_processor->repair_mesh(impl_->current_mesh, repair_options);
        
        if (repair_result.success) {
            result.mesh_issues_fixed = repair_result.self_intersections_removed + 
                                     repair_result.degenerate_faces_removed + 
                                     repair_result.holes_filled;
            result.mesh_is_manifold = repair_result.final_manifold;
            result.mesh_is_watertight = repair_result.final_watertight;
            logger_.info("Mesh repair completed: " + std::to_string(result.mesh_issues_fixed) + " issues fixed");
        } else {
            logger_.warning("Mesh repair failed: " + repair_result.error_message);
            result.mesh_issues_fixed = 0;
        }
    }
    
    report_progress(progress, "Loading", 0.3, "Mesh loading complete");
    result.success = true;
    return result;
}

SlicingResult TurboSnailSlicer::process_mesh(const geometry::Mesh& mesh, const SlicingParameters& params, ProgressCallback progress) {
    SlicingResult result;
    
    // Calculate layer information
    auto bbox = mesh.get_bounding_box();
    if (!bbox.is_valid) {
        result.error_message = "Invalid mesh bounding box";
        return result;
    }
    
    double model_height = bbox.max_point.z - bbox.min_point.z;
    int layer_count = static_cast<int>(std::ceil(model_height / params.layer_height));
    
    result.layer_count = layer_count;
    result.total_height = model_height;
    
    logger_.info("Model height: " + std::to_string(model_height) + "mm");
    logger_.info("Estimated layers: " + std::to_string(layer_count));
    
    // Estimate print time (very rough)
    double volume = impl_->mesh_analysis.volume;
    double print_time_minutes = volume * 0.1; // Rough estimate
    result.estimated_print_time = print_time_minutes;
    
    // Estimate filament usage
    double filament_meters = volume * 0.001; // Very rough estimate
    result.filament_used = filament_meters;
    
    // AI orientation optimization (if enabled)
    geometry::Mesh optimized_mesh = mesh; // Copy for potential modification
    if (params.ai_optimize && impl_->ai_optimization_enabled) {
        report_progress(progress, "AI Optimization", 0.35, "Optimizing orientation...");
        
        if (!impl_->ai_optimizer) {
            impl_->initialize_subsystems();
        }
        
        // Configure AI optimization
        ai::OptimizationConfig ai_config = ai::create_optimization_config("balanced");
        if (params.printer_profile == "speed") {
            ai_config = ai::create_optimization_config("speed");
        } else if (params.printer_profile == "quality") {
            ai_config = ai::create_optimization_config("quality");
        }
        
        // Set build volume constraints (default to common printer sizes)
        ai_config.build_volume.min_point = geometry::Point3D(0, 0, 0);
        ai_config.build_volume.max_point = geometry::Point3D(220, 220, 250); // Ender 3 size
        
        // Run AI orientation optimization
        auto orientation_result = impl_->ai_optimizer->optimize_orientation(optimized_mesh, ai_config);
        
        if (orientation_result.success) {
            logger_.info("🧠 AI optimization successful - Score: " + 
                        std::to_string(orientation_result.success_probability));
            
            // Apply optimal rotation to mesh
            optimized_mesh.apply_transformation(orientation_result.optimal_rotation);
            
            // Update estimates with AI results
            if (orientation_result.estimated_print_time_hours > 0) {
                result.estimated_print_time = orientation_result.estimated_print_time_hours * 60; // Convert to minutes
            }
            
            // Log AI reasoning
            for (const auto& reason : orientation_result.reasoning) {
                logger_.debug("AI reasoning: " + reason);
            }
            
        } else {
            logger_.warning("AI optimization failed: " + orientation_result.error_message + " - using original orientation");
        }
    }
    
    // Initialize slicer if not already done
    if (!impl_->slicer) {
        impl_->initialize_subsystems();
    }
    
    // Configure slicing parameters
    slicing::SlicingParameters slicing_params;
    slicing_params.layer_height = params.layer_height;
    slicing_params.first_layer_height = params.layer_height * 1.5; // First layer 50% thicker
    slicing_params.use_parallel_processing = impl_->multithreading_enabled;
    slicing_params.verbose_output = impl_->verbose_enabled;
    
    // Progress callback for slicing
    auto slicing_progress = [&](int current_layer, int total_layers, double elapsed_seconds) {
        double progress_value = 0.3 + (0.4 * current_layer / total_layers); // 30-70% range
        report_progress(progress, "Slicing", progress_value, 
                       "Processing layer " + std::to_string(current_layer) + "/" + std::to_string(total_layers));
    };
    
    // Perform actual slicing using optimized mesh
    auto slicing_result = impl_->slicer->slice_mesh(optimized_mesh, slicing_params, slicing_progress);
    
    if (!slicing_result.success) {
        result.error_message = "Slicing failed: " + slicing_result.error_message;
        return result;
    }
    
    // Update result with slicing data
    result.layer_count = slicing_result.layers.size();
    result.total_height = slicing_result.total_height;
    
    // Store slicing result for G-code generation
    impl_->current_slicing_result = slicing_result;
    
    report_progress(progress, "Slicing", 0.7, "Layer processing complete");
    
    logger_.info("Slicing completed: " + std::to_string(result.layer_count) + " layers generated");
    
    result.success = true;
    return result;
}

SlicingResult TurboSnailSlicer::generate_gcode(const SlicingParameters& params, ProgressCallback progress) {
    SlicingResult result;
    
    report_progress(progress, "G-code Generation", 0.8, "Writing G-code header...");
    
    // Generate output filename if not specified
    std::string output_file = params.output_file;
    if (output_file.empty()) {
        output_file = "output.gcode";
    }
    
    // Initialize G-code generator if not already done
    if (!impl_->gcode_generator) {
        impl_->initialize_subsystems();
    }
    
    // Configure printer profile (default to generic printer)
    gcode::PrinterProfile printer_profile;
    printer_profile.name = "Generic";
    printer_profile.firmware = gcode::FirmwareType::MARLIN;
    printer_profile.bed_size_x = 220.0; // Ender 3 size as default
    printer_profile.bed_size_y = 220.0;
    printer_profile.bed_size_z = 250.0;
    
    // Configure print settings from slicing parameters
    gcode::PrintSettings print_settings;
    print_settings.nozzle_temp = params.nozzle_temp;
    print_settings.bed_temp = params.bed_temp;
    print_settings.print_speed = 50.0; // mm/s default
    print_settings.first_layer_speed = 20.0; // mm/s
    print_settings.nozzle_diameter = 0.4; // mm default
    print_settings.filament_diameter = 1.75; // mm default
    
    // Generate G-code using the integrated generator
    auto gcode_result = impl_->gcode_generator->generate(impl_->current_slicing_result, printer_profile, print_settings, output_file);
    
    if (!gcode_result.success) {
        result.error_message = "G-code generation failed: " + gcode_result.error_message;
        return result;
    }
    
    // Update result with G-code generation data
    result.success = true;
    result.gcode_file = gcode_result.output_file;
    result.gcode_lines = gcode_result.total_lines;
    
    // Use more accurate estimates from G-code generator
    if (gcode_result.estimated_print_time_minutes > 0) {
        result.estimated_print_time = gcode_result.estimated_print_time_minutes;
    }
    if (gcode_result.estimated_filament_length_mm > 0) {
        result.filament_used = gcode_result.estimated_filament_length_mm / 1000.0; // Convert to meters
    }
    
    logger_.info("G-code generation completed: " + std::to_string(result.gcode_lines) + " lines written to " + output_file);
    
    return result;
}

void TurboSnailSlicer::report_progress(ProgressCallback callback, const std::string& stage, double progress, const std::string& message) {
    if (callback) {
        callback(stage, progress, message);
    }
    
    if (impl_->verbose_enabled) {
        logger_.debug("[" + std::to_string(static_cast<int>(progress * 100)) + "%] " + stage + ": " + message);
    }
}

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

std::string format_to_string(io::FileFormat format) {
    switch (format) {
        case io::FileFormat::STL_ASCII: return "STL (ASCII)";
        case io::FileFormat::STL_BINARY: return "STL (Binary)";
        case io::FileFormat::OBJ: return "OBJ";
        case io::FileFormat::PLY: return "PLY";
        case io::FileFormat::AMF: return "AMF";
        case io::FileFormat::THREEMF: return "3MF";
        case io::FileFormat::UNKNOWN: return "Unknown";
        default: return "Unsupported";
    }
}

std::string get_file_extension(const std::string& filepath) {
    size_t dot_pos = filepath.find_last_of('.');
    if (dot_pos == std::string::npos) return "";
    return filepath.substr(dot_pos + 1);
}

bool file_exists(const std::string& filepath) {
    return std::filesystem::exists(filepath);
}

SlicingParameters create_default_parameters(const std::string& printer_type) {
    SlicingParameters params;
    
    if (printer_type == "prusa") {
        params.layer_height = 0.15;
        params.line_width = 0.45;
        params.nozzle_temp = 215;
        params.bed_temp = 60;
    } else if (printer_type == "ender3") {
        params.layer_height = 0.2;
        params.line_width = 0.4;
        params.nozzle_temp = 210;
        params.bed_temp = 50;
    }
    // else use generic defaults already set in struct
    
    return params;
}

} // namespace turbo_snail