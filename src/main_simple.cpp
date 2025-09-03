#include <iostream>
#include <string>
#include <vector>
#include "io/multi_format_loader.hpp"
#include "core/geometry/mesh_plane_intersection.hpp"
#include "core/slicing/real_slicer.hpp"
#include "core/performance/spatial_accelerator.hpp"
#include "algorithms/pathfinding/smart_width_distributor.hpp"
#include "algorithms/toolpath/critical_zone_optimizer.hpp"
#include "core/ai/orientation_optimizer.hpp"
#include "gpu/gpu_slicer.hpp"
// #include "algorithms/geometry/advanced_polygon_ops.hpp"
#include "utils/logging.hpp"

using namespace turbo_snail;

// Forward declaration for layer processing
struct LayerData {
    double z_height;
    std::vector<geometry::LineSegment2D> segments;
    std::vector<std::vector<geometry::Point2D>> perimeters;
    std::vector<geometry::Point2D> support_points;
    int total_segments;
    bool needs_supports = false;
};

void print_usage() {
    std::cout << "Turbo Snail v1.0.0 - Fast 3D Slicer\n";
    std::cout << "Usage: turbo-snail [options] input_file\n\n";
    std::cout << "Options:\n";
    std::cout << "  -o, --output <file>     Output G-code file (default: output.gcode)\n";
    std::cout << "  -l, --layer-height <h> Layer height in mm (default: 0.2)\n";
    std::cout << "  -g, --gpu              Enable GPU acceleration (experimental)\n";
    std::cout << "  -v, --verbose          Verbose output\n";
    std::cout << "  -h, --help             Show this help\n";
    std::cout << "\nSupported formats: STL, OBJ, PLY, 3MF\n";
}

struct SlicingParameters {
    std::string input_file;
    std::string output_file = "output.gcode";
    double layer_height = 0.2;
    bool verbose = false;
    bool use_gpu = false;
};

void apply_advanced_layer_processing(LayerData& layer_data, int layer_index, const SlicingParameters& params) {
    auto& logger = utils::Logger::instance();
    if (!layer_data.segments.empty() && params.verbose) {
        algorithms::WidthDistributionParams width_params;
        width_params.nozzle_diameter = 0.4;
        width_params.min_width_factor = 0.5;
        width_params.max_width_factor = 1.5;
        width_params.enable_gap_fill = true;
        width_params.enable_medial_axis = true;
        width_params.enable_visibility_weighting = true;
        width_params.max_deviation_angle = 25.0;
        width_params.physics_constraint_factor = 1.1;
        width_params.adaptive_transition_length = true;
        
        algorithms::SmartWidthDistributor distributor;
        auto width_result = distributor.distribute_widths(layer_data.segments, width_params);
        
        if (width_result.segments.size() > 0) {
            logger.info("Width distribution: " + std::to_string(width_result.segments.size()) + " segments, avg width: " + 
                       std::to_string(width_result.avg_width) + "mm, " + std::to_string(width_result.transitions) + " transitions");
                       
            algorithms::CriticalZoneParams critical_params;
            critical_params.nozzle_diameter = 0.4;
            critical_params.critical_length = 2.5;
            critical_params.width_multiplier = 1.4;
            critical_params.enable_infill_transitions = true;
            critical_params.enable_perimeter_corners = true;
            critical_params.enable_layer_start = true;
            
            auto critical_result = algorithms::CriticalZoneOptimizer::enhance_critical_zones(
                layer_data.segments, width_result.widths, critical_params);
                
            if (critical_result.critical_zones_detected > 0) {
                logger.info("Critical zone analysis: " + std::to_string(critical_result.critical_zones_detected) + 
                           " zones enhanced, " + std::to_string(critical_result.total_enhanced_length) + "mm total");
            }
        }
    }
}

bool parse_arguments(int argc, char* argv[], SlicingParameters& params) {
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            print_usage();
            return false;
        }
        else if (arg == "-v" || arg == "--verbose") {
            params.verbose = true;
        }
        else if (arg == "-g" || arg == "--gpu") {
            params.use_gpu = true;
        }
        else if (arg == "-o" || arg == "--output") {
            if (i + 1 < argc) {
                params.output_file = argv[++i];
            }
        }
        else if (arg == "-l" || arg == "--layer-height") {
            if (i + 1 < argc) {
                params.layer_height = std::stod(argv[++i]);
            }
        }
        else if (arg[0] != '-') {
            params.input_file = arg;
        }
    }
    
    return !params.input_file.empty();
}

int main(int argc, char* argv[]) {
    auto& logger = utils::Logger::instance();
    
    SlicingParameters params;
    if (!parse_arguments(argc, argv, params)) {
        if (params.input_file.empty()) {
            print_usage();
        }
        return 1;
    }
    
    logger.info("🚀 Turbo Snail - Starting slicing process");
    logger.info("Input: " + params.input_file);
    logger.info("Output: " + params.output_file);
    logger.info("Layer height: " + std::to_string(params.layer_height) + "mm");
    
    // Step 1: Load the model
    logger.info("📂 Loading model...");
    io::MultiFormatLoader loader;
    auto model = loader.load_model(params.input_file);
    
    if (!model.is_valid()) {
        logger.error("❌ Failed to load model:");
        for (const auto& error : model.stats.errors) {
            logger.error("  - " + error);
        }
        return 1;
    }
    
    logger.info("✅ Model loaded: " + std::to_string(model.stats.triangles_loaded) + " triangles");
    auto bbox = model.mesh.get_bounding_box();
    auto size = bbox.size();
    logger.info("📐 Model size: " + std::to_string(size.x) + " x " + std::to_string(size.y) + " x " + std::to_string(size.z) + " mm");
    
    // Step 2: Initialize slicing
    logger.info("🔪 Initializing slicer...");
    
    int num_layers = static_cast<int>(std::ceil(size.z / params.layer_height));
    logger.info("🎂 Layers needed: " + std::to_string(num_layers) + " (at " + std::to_string(params.layer_height) + "mm each)");
    
    // Step 3: Initialize spatial accelerator for fast geometric queries
    if (params.verbose) {
        logger.info("🏗️ Building spatial acceleration structure...");
        performance::SpatialGridParams grid_params;
        grid_params.cell_size = 2.0;  // 2mm cells
        grid_params.adaptive_sizing = true;
        grid_params.max_triangles_per_cell = 30;
        
        performance::SpatialAccelerator accelerator(model.mesh, grid_params);
        auto stats = accelerator.get_statistics();
        
        logger.info("Spatial grid: " + std::to_string(stats.occupied_cells) + "/" + 
                   std::to_string(stats.total_cells) + " cells, " + 
                   std::to_string(static_cast<int>(stats.avg_triangles_per_cell)) + " triangles/cell avg, " +
                   std::to_string(static_cast<int>(stats.memory_usage_mb)) + "MB");
    }
    
    // Step 4: AI-enhanced orientation analysis
    if (params.verbose) {
        ai::OrientationParams orient_params;
        orient_params.speed_priority = 0.3;
        orient_params.quality_priority = 0.5;
        orient_params.material_priority = 0.2;
        
        auto orientation_result = ai::OrientationOptimizer::find_optimal_orientation(model.mesh, orient_params);
        
        logger.info("🧠 AI orientation analysis: score " + std::to_string(orientation_result.total_score) + 
                   ", speed: " + std::to_string(orientation_result.speed_score) + 
                   ", quality: " + std::to_string(orientation_result.quality_score) + 
                   ", material: " + std::to_string(orientation_result.material_score));
    }
    
    // Step 5: Real slicing with toolpath generation
    geometry::MeshPlaneIntersector intersector;
    
    // GPU Acceleration Option
    std::unique_ptr<gpu::GPUSlicer> gpu_slicer;
    if (params.use_gpu) {
        logger.info("🚀 GPU Acceleration: Initializing GPU slicer...");
        gpu::GPUSlicingConfig gpu_config = gpu::gpu_utils::create_optimal_config();
        gpu_slicer = std::make_unique<gpu::GPUSlicer>(gpu_config);
        
        bool gpu_init_success = gpu_slicer->initialize();
        if (gpu_init_success) {
            logger.info("✅ GPU Slicer initialized successfully");
            logger.info(gpu_slicer->get_gpu_info());
        } else {
            logger.warn("⚠️ GPU initialization failed, using CPU fallback");
            params.use_gpu = false;
        }
    }
    
    logger.info("🧮 Slicing layers" + std::string(params.use_gpu ? " (GPU-accelerated)..." : "..."));
    int sliced_layers = 0;
    
    std::vector<LayerData> layers;
    
    // GPU Batch Processing Path
    if (params.use_gpu && gpu_slicer && gpu_slicer->is_gpu_available()) {
        logger.info("⚡ GPU Slicer: Processing all layers in GPU batch mode...");
        
        // Prepare layer heights for GPU batch processing
        std::vector<double> layer_heights;
        int max_layers = std::min(num_layers, 20);
        for (int layer = 0; layer < max_layers; ++layer) {
            double z_height = bbox.min_point.z + (layer + 0.5) * params.layer_height;
            layer_heights.push_back(z_height);
        }
        
        // Execute GPU slicing
        auto gpu_results = gpu_slicer->slice_mesh_hybrid(model.mesh, layer_heights, 50000);
        
        // Process GPU results and convert to LayerData format
        for (size_t layer = 0; layer < gpu_results.size(); ++layer) {
            const auto& gpu_result = gpu_results[layer];
            LayerData layer_data;
            layer_data.z_height = gpu_result.layer_z;
            layer_data.segments = gpu_result.segments;
            layer_data.total_segments = static_cast<int>(gpu_result.segments.size());
            
            if (gpu_result.segments.size() > 0) {
                // Apply the same advanced processing as CPU path
                apply_advanced_layer_processing(layer_data, static_cast<int>(layer), params);
                layers.push_back(layer_data);
                sliced_layers++;
            }
        }
        
        // Display GPU performance stats
        const auto& stats = gpu_slicer->get_stats();
        logger.info("🚀 GPU Processing completed: " + std::to_string(stats.total_gpu_time * 1000.0) + "ms total");
        logger.info("⚡ GPU Speedup: " + std::to_string(stats.speedup_factor) + "x faster than CPU");
        logger.info("📊 GPU Stats: " + std::to_string(stats.triangles_processed) + " triangles, " + 
                   std::to_string(stats.vram_used_mb) + "MB VRAM");
        
    } else {
        // Traditional CPU Processing Path
        for (int layer = 0; layer < std::min(num_layers, 20); ++layer) { // Process more layers
            double z_height = bbox.min_point.z + (layer + 0.5) * params.layer_height;
            
            geometry::IntersectionParameters intersect_params;
            intersect_params.use_spatial_acceleration = true;
            intersect_params.parallel_processing = true;
            
            auto intersection_result = intersector.intersect_mesh(model.mesh, z_height, intersect_params);
        
        if (intersection_result.intersection_segments.size() > 0) {
            LayerData layer_data;
            layer_data.z_height = z_height;
            layer_data.total_segments = intersection_result.intersection_segments.size();
            
            // Convert 3D segments to 2D for processing
            for (const auto& seg : intersection_result.intersection_segments) {
                layer_data.segments.push_back(geometry::LineSegment2D(
                    geometry::Point2D(seg.start.x, seg.start.y),
                    geometry::Point2D(seg.end.x, seg.end.y)
                ));
            }
            
            // Apply Phase 2 smart width distribution for variable-width printing
            if (!layer_data.segments.empty() && params.verbose) {
                algorithms::WidthDistributionParams width_params;
                width_params.nozzle_diameter = 0.4;
                width_params.min_width_factor = 0.5;
                width_params.max_width_factor = 1.5;
                width_params.enable_gap_fill = true;
                
                // Phase 2: Advanced features enabled
                width_params.enable_medial_axis = true;
                width_params.enable_visibility_weighting = true;
                width_params.max_deviation_angle = 25.0;  // Tighter control
                width_params.physics_constraint_factor = 1.1;  // Conservative physics
                width_params.adaptive_transition_length = true;
                
                algorithms::SmartWidthDistributor distributor;
                auto width_result = distributor.distribute_widths(layer_data.segments, width_params);
                
                if (width_result.segments.size() > 0) {
                    logger.info("Layer " + std::to_string(layer) + " Phase 2 width analysis: " + 
                               std::to_string(width_result.segments.size()) + " segments, avg width: " + 
                               std::to_string(width_result.avg_width) + "mm, " + 
                               std::to_string(width_result.transitions) + " transitions (medial+visibility)");
                               
                    // Apply Critical Zone Enhancement for better adhesion
                    algorithms::CriticalZoneParams critical_params;
                    critical_params.nozzle_diameter = 0.4;
                    critical_params.critical_length = 2.5;
                    critical_params.width_multiplier = 1.4;  // Conservative enhancement
                    critical_params.enable_infill_transitions = true;
                    critical_params.enable_perimeter_corners = true;
                    critical_params.enable_layer_start = true;
                    
                    auto critical_result = algorithms::CriticalZoneOptimizer::enhance_critical_zones(
                        layer_data.segments, width_result.widths, critical_params);
                        
                    if (critical_result.critical_zones_detected > 0) {
                        logger.info("Layer " + std::to_string(layer) + " critical zones: " + 
                                   std::to_string(critical_result.critical_zones_detected) + " enhanced, " + 
                                   std::to_string(critical_result.total_enhanced_length) + "mm improved adhesion");
                    }
                }
            }
            
            // Perimeter and infill generation
            if (layer_data.segments.size() > 2) {
                std::vector<geometry::Point2D> perimeter;
                std::vector<bool> used(layer_data.segments.size(), false);
                
                // Start with first segment
                if (!layer_data.segments.empty()) {
                    perimeter.push_back(layer_data.segments[0].start);
                    perimeter.push_back(layer_data.segments[0].end);
                    used[0] = true;
                    
                    // Chain segments into perimeter
                    for (size_t attempts = 0; attempts < layer_data.segments.size() * 2 && perimeter.size() < 100; attempts++) {
                        bool found_connection = false;
                        auto last_point = perimeter.back();
                        
                        for (size_t i = 0; i < layer_data.segments.size(); i++) {
                            if (used[i]) continue;
                            
                            double dist_to_start = std::sqrt(
                                std::pow(last_point.x - layer_data.segments[i].start.x, 2) + 
                                std::pow(last_point.y - layer_data.segments[i].start.y, 2)
                            );
                            double dist_to_end = std::sqrt(
                                std::pow(last_point.x - layer_data.segments[i].end.x, 2) + 
                                std::pow(last_point.y - layer_data.segments[i].end.y, 2)
                            );
                            
                            if (dist_to_start < 0.1) {
                                perimeter.push_back(layer_data.segments[i].end);
                                used[i] = true;
                                found_connection = true;
                                break;
                            } else if (dist_to_end < 0.1) {
                                perimeter.push_back(layer_data.segments[i].start);
                                used[i] = true;
                                found_connection = true;
                                break;
                            }
                        }
                        
                        if (!found_connection) break;
                    }
                }
                
                if (perimeter.size() > 3) {
                    layer_data.perimeters.push_back(perimeter);
                    
                    // Generate basic infill pattern
                    if (perimeter.size() > 10) {
                        // Find bounding box of perimeter
                        double min_x = perimeter[0].x, max_x = perimeter[0].x;
                        double min_y = perimeter[0].y, max_y = perimeter[0].y;
                        
                        for (const auto& pt : perimeter) {
                            min_x = std::min(min_x, pt.x);
                            max_x = std::max(max_x, pt.x);
                            min_y = std::min(min_y, pt.y);
                            max_y = std::max(max_y, pt.y);
                        }
                        
                        // Generate grid infill pattern
                        double infill_spacing = 2.0; // 2mm spacing
                        std::vector<geometry::Point2D> infill_pattern;
                        
                        for (double x = min_x + infill_spacing; x < max_x; x += infill_spacing) {
                            for (double y = min_y + infill_spacing; y < max_y; y += infill_spacing) {
                                // Simple point-in-polygon check
                                bool inside = false;
                                for (size_t i = 0, j = perimeter.size() - 1; i < perimeter.size(); j = i++) {
                                    if (((perimeter[i].y > y) != (perimeter[j].y > y)) &&
                                        (x < (perimeter[j].x - perimeter[i].x) * (y - perimeter[i].y) / (perimeter[j].y - perimeter[i].y) + perimeter[i].x)) {
                                        inside = !inside;
                                    }
                                }
                                if (inside) {
                                    infill_pattern.push_back(geometry::Point2D(x, y));
                                }
                            }
                        }
                        
                        // Store infill as additional perimeter
                        if (!infill_pattern.empty()) {
                            layer_data.perimeters.push_back(infill_pattern);
                        }
                    }
                }
            }
            
            // Basic support detection - check for overhangs
            if (layer > 0 && !layers.empty()) {
                const auto& prev_layer = layers.back();
                
                // Simple overhang detection: if current layer has significantly fewer segments
                if (layer_data.total_segments < prev_layer.total_segments * 0.7) {
                    layer_data.needs_supports = true;
                    
                    // Generate support points under overhangs
                    for (const auto& seg : layer_data.segments) {
                        geometry::Point2D mid_point(
                            (seg.start.x + seg.end.x) / 2,
                            (seg.start.y + seg.end.y) / 2
                        );
                        
                        // Check if this point is supported by previous layer
                        bool supported = false;
                        for (const auto& prev_seg : prev_layer.segments) {
                            double dist = std::sqrt(
                                std::pow(mid_point.x - (prev_seg.start.x + prev_seg.end.x)/2, 2) +
                                std::pow(mid_point.y - (prev_seg.start.y + prev_seg.end.y)/2, 2)
                            );
                            if (dist < 5.0) { // 5mm support radius
                                supported = true;
                                break;
                            }
                        }
                        
                        if (!supported) {
                            layer_data.support_points.push_back(mid_point);
                        }
                    }
                }
            }
            
            layers.push_back(layer_data);
            sliced_layers++;
            
            if (params.verbose) {
                std::string support_info = layer_data.needs_supports ? 
                    (" (" + std::to_string(layer_data.support_points.size()) + " supports)") : "";
                logger.info("  Layer " + std::to_string(layer) + " @ " + std::to_string(z_height) + "mm: " +
                           std::to_string(layer_data.total_segments) + " segments, " +
                           std::to_string(layer_data.perimeters.size()) + " perimeters" + support_info);
            }
        }
    } // End CPU processing path
    } // End GPU/CPU branch
    
    // Step 4: Generate G-code with actual toolpaths
    logger.info("📝 Generating G-code...");
    
    std::ofstream gcode_file(params.output_file);
    if (!gcode_file.is_open()) {
        logger.error("❌ Failed to create output file: " + params.output_file);
        return 1;
    }
    
    // Write G-code header
    gcode_file << "; Generated by Turbo Snail v1.0.0\n";
    gcode_file << "; File: " << params.input_file << "\n";
    gcode_file << "; Layer height: " << params.layer_height << "mm\n";
    gcode_file << "; Triangles: " << model.stats.triangles_loaded << "\n";
    gcode_file << "; Model size: " << size.x << " x " << size.y << " x " << size.z << " mm\n";
    gcode_file << "; Layers: " << layers.size() << "\n";
    gcode_file << "\n";
    
    // Printer initialization
    gcode_file << "G21 ; Set units to millimeters\n";
    gcode_file << "G90 ; Absolute positioning\n";
    gcode_file << "M82 ; Set extruder to absolute mode\n";
    gcode_file << "\n";
    gcode_file << "M104 S210 ; Set hotend temperature\n";
    gcode_file << "M140 S60 ; Set bed temperature\n";
    gcode_file << "G28 ; Home all axes\n";
    gcode_file << "M109 S210 ; Wait for hotend temperature\n";
    gcode_file << "M190 S60 ; Wait for bed temperature\n";
    gcode_file << "\n";
    
    // Print actual layers with perimeters
    double extruder_position = 0.0;
    double extrusion_width = 0.4; // Default nozzle width
    double filament_diameter = 1.75;
    double layer_area = 3.14159 * std::pow(extrusion_width / 2, 2);
    double filament_area = 3.14159 * std::pow(filament_diameter / 2, 2);
    double extrusion_multiplier = layer_area / filament_area;
    
    for (size_t layer_idx = 0; layer_idx < layers.size(); layer_idx++) {
        const auto& layer = layers[layer_idx];
        
        gcode_file << "\n; Layer " << layer_idx << " @ " << layer.z_height << "mm\n";
        gcode_file << "G1 Z" << layer.z_height << " F5000 ; Move to layer height\n";
        
        if (layer.perimeters.empty()) {
            gcode_file << "; No perimeters for this layer\n";
            continue;
        }
        
        // Print each perimeter
        for (size_t peri_idx = 0; peri_idx < layer.perimeters.size(); peri_idx++) {
            const auto& perimeter = layer.perimeters[peri_idx];
            
            if (perimeter.size() < 3) continue; // Skip invalid perimeters
            
            std::string peri_type = (peri_idx == 0) ? "Perimeter" : "Infill";
            gcode_file << "; " << peri_type << " " << peri_idx << " (" << perimeter.size() << " points)\n";
            
            // Move to start of perimeter
            gcode_file << "G1 X" << perimeter[0].x << " Y" << perimeter[0].y << " F3000 ; Move to perimeter start\n";
            
            // Print perimeter
            for (size_t pt_idx = 1; pt_idx < perimeter.size(); pt_idx++) {
                double distance = std::sqrt(
                    std::pow(perimeter[pt_idx].x - perimeter[pt_idx-1].x, 2) +
                    std::pow(perimeter[pt_idx].y - perimeter[pt_idx-1].y, 2)
                );
                
                double extrusion_length = distance * extrusion_multiplier * params.layer_height;
                extruder_position += extrusion_length;
                
                gcode_file << "G1 X" << perimeter[pt_idx].x << " Y" << perimeter[pt_idx].y 
                          << " E" << extruder_position << " F1800\n";
            }
            
            // Close perimeter if not already closed
            if (perimeter.size() > 0) {
                double close_distance = std::sqrt(
                    std::pow(perimeter[0].x - perimeter.back().x, 2) +
                    std::pow(perimeter[0].y - perimeter.back().y, 2)
                );
                
                if (close_distance > 0.1) { // Close if gap > 0.1mm
                    double extrusion_length = close_distance * extrusion_multiplier * params.layer_height;
                    extruder_position += extrusion_length;
                    
                    gcode_file << "G1 X" << perimeter[0].x << " Y" << perimeter[0].y 
                              << " E" << extruder_position << " F1800 ; Close perimeter\n";
                }
                
                // Generate support structures if needed
                if (layer.needs_supports && !layer.support_points.empty()) {
                    gcode_file << "; Support structures (" << layer.support_points.size() << " points)\n";
                    
                    for (size_t sup_idx = 0; sup_idx < layer.support_points.size(); sup_idx++) {
                        const auto& support_pt = layer.support_points[sup_idx];
                        
                        // Move to support point
                        gcode_file << "G1 X" << support_pt.x << " Y" << support_pt.y << " F3000 ; Move to support " << sup_idx << "\n";
                        
                        // Deposit small amount of material for support
                        extruder_position += 0.1; // Small support extrusion
                        gcode_file << "G1 E" << extruder_position << " F400 ; Support material\n";
                    }
                }
            }
        }
    }
    
    // End G-code
    gcode_file << "\n";
    gcode_file << "M104 S0 ; Turn off hotend\n";
    gcode_file << "M140 S0 ; Turn off bed\n";
    gcode_file << "G28 X0 ; Home X axis\n";
    gcode_file << "M84 ; Disable motors\n";
    
    gcode_file.close();
    
    logger.info("✅ Slicing completed successfully!");
    logger.info("📄 G-code written to: " + params.output_file);
    logger.info("🎂 Processed " + std::to_string(sliced_layers) + " layers");
    
    return 0;
}