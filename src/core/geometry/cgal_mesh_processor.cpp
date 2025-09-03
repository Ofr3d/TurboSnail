#include "cgal_mesh_processor.hpp"
#include <chrono>
#include <algorithm>
#include <cmath>
#include <fstream>

namespace turbo_snail::geometry {

/**
 * @brief Private implementation - hides CGAL complexity
 */
class CGALMeshProcessor::Impl {
public:
    bool parallel_enabled = true;
    double precision_tolerance = 1e-10;
    
    std::chrono::high_resolution_clock::time_point start_time;
    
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

CGALMeshProcessor::CGALMeshProcessor() 
    : impl_(std::make_unique<Impl>())
    , logger_(utils::Logger::instance()) {
    
    #ifdef MAKO_HAS_CGAL
    logger_.info("🔧 CGAL Mesh Processor initialized");
    logger_.info("CGAL Version: " + get_cgal_info());
    #else
    logger_.warning("⚠️ CGAL not available - using fallback mesh processing");
    #endif
}

CGALMeshProcessor::~CGALMeshProcessor() = default;

// ============================================================================
// MAIN PROCESSING API
// ============================================================================

CGALProcessingResult CGALMeshProcessor::process_mesh(Mesh& mesh, const CGALProcessingOptions& options) {
    impl_->start_timing();
    
    #ifdef MAKO_HAS_CGAL
    logger_.info("🚀 Starting CGAL mesh processing...");
    
    CGALProcessingResult result;
    result.original_triangles = mesh.triangles.size();
    result.original_vertices = mesh.triangles.size() * 3; // Rough estimate
    
    try {
        // Convert to CGAL format
        CGALMesh cgal_mesh = mako_to_cgal(mesh);
        
        if (cgal_mesh.is_empty()) {
            result.error_message = "Failed to convert mesh to CGAL format";
            return result;
        }
        
        logger_.info("Mesh converted to CGAL format: " + 
                    std::to_string(cgal_mesh.number_of_faces()) + " faces, " +
                    std::to_string(cgal_mesh.number_of_vertices()) + " vertices");
        
        // Initial validation
        result.original_manifold = CGAL::is_valid_polygon_mesh(cgal_mesh);
        result.original_watertight = CGAL::is_closed(cgal_mesh);
        
        logger_.info("Initial state - Manifold: " + 
                    (result.original_manifold ? "Yes" : "No") + 
                    ", Watertight: " + 
                    (result.original_watertight ? "Yes" : "No"));
        
        // Step 1: Remove self-intersections
        if (options.fix_self_intersections) {
            logger_.info("🔍 Checking for self-intersections...");
            if (repair_self_intersections(cgal_mesh)) {
                result.self_intersections_removed++;
                logger_.info("Self-intersections repaired");
            }
        }
        
        // Step 2: Remove degenerate faces
        if (options.remove_degenerate_faces) {
            logger_.info("🧹 Removing degenerate faces...");
            int removed = remove_degenerate_faces(cgal_mesh) ? 1 : 0;
            result.degenerate_faces_removed = removed;
            if (removed > 0) {
                logger_.info("Degenerate faces removed: " + std::to_string(removed));
            }
        }
        
        // Step 3: Merge duplicate vertices
        if (options.merge_duplicate_vertices) {
            logger_.info("🔗 Merging duplicate vertices...");
            if (merge_duplicate_vertices(cgal_mesh, options.vertex_merge_tolerance)) {
                result.duplicate_vertices_merged++;
                logger_.info("Duplicate vertices merged");
            }
        }
        
        // Step 4: Fill holes
        if (options.fill_holes) {
            logger_.info("🕳️ Filling holes...");
            if (fill_holes(cgal_mesh)) {
                result.holes_filled++;
                logger_.info("Holes filled");
            }
        }
        
        // Step 5: Orient faces consistently
        if (options.orient_faces_consistently) {
            logger_.info("🧭 Orienting faces consistently...");
            if (orient_faces(cgal_mesh)) {
                logger_.info("Face orientation fixed");
            }
        }
        
        // Final validation
        result.final_manifold = CGAL::is_valid_polygon_mesh(cgal_mesh);
        result.final_watertight = CGAL::is_closed(cgal_mesh);
        result.final_triangles = cgal_mesh.number_of_faces();
        result.final_vertices = cgal_mesh.number_of_vertices();
        
        logger_.info("Final state - Manifold: " + 
                    (result.final_manifold ? "Yes" : "No") + 
                    ", Watertight: " + 
                    (result.final_watertight ? "Yes" : "No"));
        
        // Compute geometric properties
        auto props = compute_mesh_properties(cgal_mesh);
        result.volume = props.first;
        result.surface_area = props.second;
        result.bounding_box = compute_bounding_box(cgal_mesh);
        
        logger_.info("Volume: " + std::to_string(result.volume) + " mm³");
        logger_.info("Surface area: " + std::to_string(result.surface_area) + " mm²");
        
        // Thickness analysis if requested
        if (options.compute_thickness) {
            logger_.info("📏 Analyzing thickness...");
            result.thin_regions = analyze_mesh_thickness(cgal_mesh, 
                                                        options.min_thickness_threshold,
                                                        options.thickness_ray_count);
            logger_.info("Thin regions found: " + std::to_string(result.thin_regions.size()));
        }
        
        // Convert back to Mako format
        mesh = cgal_to_mako(cgal_mesh);
        
        result.processing_time_seconds = impl_->get_elapsed_seconds();
        result.success = true;
        
        logger_.info("✅ CGAL processing completed in " + 
                    std::to_string(result.processing_time_seconds) + " seconds");
        
    } catch (const std::exception& e) {
        result.success = false;
        result.error_message = "CGAL processing error: " + std::string(e.what());
        logger_.error(result.error_message);
    }
    
    return result;
    
    #else
    return fallback_process_mesh(mesh, options);
    #endif
}

CGALProcessingResult CGALMeshProcessor::validate_mesh(const Mesh& mesh) {
    #ifdef MAKO_HAS_CGAL
    CGALProcessingResult result;
    
    try {
        CGALMesh cgal_mesh = mako_to_cgal(mesh);
        
        result.original_triangles = mesh.triangles.size();
        result.final_triangles = result.original_triangles;
        
        result.original_manifold = CGAL::is_valid_polygon_mesh(cgal_mesh);
        result.original_watertight = CGAL::is_closed(cgal_mesh);
        result.final_manifold = result.original_manifold;
        result.final_watertight = result.original_watertight;
        
        auto props = compute_mesh_properties(cgal_mesh);
        result.volume = props.first;
        result.surface_area = props.second;
        result.bounding_box = compute_bounding_box(cgal_mesh);
        
        result.success = true;
        
    } catch (const std::exception& e) {
        result.error_message = "Validation error: " + std::string(e.what());
    }
    
    return result;
    #else
    return fallback_validate_mesh(mesh);
    #endif
}

CGALProcessingResult CGALMeshProcessor::repair_mesh(Mesh& mesh, const CGALProcessingOptions& options) {
    CGALProcessingOptions repair_options = options;
    repair_options.compute_thickness = false; // Skip expensive analysis for repair
    return process_mesh(mesh, repair_options);
}

// ============================================================================
// SPECIALIZED ANALYSIS FUNCTIONS
// ============================================================================

std::vector<Point3D> CGALMeshProcessor::analyze_thickness(const Mesh& mesh, double min_thickness, int sample_count) {
    #ifdef MAKO_HAS_CGAL
    CGALMesh cgal_mesh = mako_to_cgal(mesh);
    return analyze_mesh_thickness(cgal_mesh, min_thickness, sample_count);
    #else
    logger_.warning("Thickness analysis requires CGAL");
    return {};
    #endif
}

std::vector<std::pair<Point3D, Point3D>> CGALMeshProcessor::detect_sharp_features(const Mesh& mesh, double angle_threshold) {
    std::vector<std::pair<Point3D, Point3D>> sharp_edges;
    
    #ifdef MAKO_HAS_CGAL
    // TODO: Implement CGAL-based sharp feature detection
    logger_.warning("Sharp feature detection not yet implemented");
    #else
    logger_.warning("Sharp feature detection requires CGAL");
    #endif
    
    return sharp_edges;
}

std::pair<double, double> CGALMeshProcessor::compute_volume_and_area(const Mesh& mesh) {
    #ifdef MAKO_HAS_CGAL
    CGALMesh cgal_mesh = mako_to_cgal(mesh);
    return compute_mesh_properties(cgal_mesh);
    #else
    // Fallback calculation
    double area = 0.0;
    for (const auto& triangle : mesh.triangles) {
        Point3D edge1 = triangle.vertices[1] - triangle.vertices[0];
        Point3D edge2 = triangle.vertices[2] - triangle.vertices[0];
        Point3D cross(edge1.y * edge2.z - edge1.z * edge2.y,
                     edge1.z * edge2.x - edge1.x * edge2.z,
                     edge1.x * edge2.y - edge1.y * edge2.x);
        area += cross.length() / 2.0;
    }
    return {0.0, area}; // Volume calculation needs manifold mesh
    #endif
}

// ============================================================================
// MESH OPTIMIZATION
// ============================================================================

CGALProcessingResult CGALMeshProcessor::simplify_mesh(Mesh& mesh, double target_ratio, bool preserve_boundary) {
    CGALProcessingResult result;
    
    #ifdef MAKO_HAS_CGAL
    // TODO: Implement CGAL-based mesh simplification
    logger_.warning("Mesh simplification not yet implemented");
    result.success = false;
    result.error_message = "Not implemented";
    #else
    result.success = false;
    result.error_message = "Requires CGAL";
    #endif
    
    return result;
}

CGALProcessingResult CGALMeshProcessor::remesh_uniform(Mesh& mesh, double target_edge_length) {
    CGALProcessingResult result;
    
    #ifdef MAKO_HAS_CGAL
    // TODO: Implement CGAL-based remeshing
    logger_.warning("Mesh remeshing not yet implemented");
    result.success = false;
    result.error_message = "Not implemented";
    #else
    result.success = false;
    result.error_message = "Requires CGAL";
    #endif
    
    return result;
}

// ============================================================================
// CONFIGURATION
// ============================================================================

void CGALMeshProcessor::set_parallel_processing(bool enable) {
    impl_->parallel_enabled = enable;
    logger_.info(enable ? "Parallel processing enabled" : "Parallel processing disabled");
}

void CGALMeshProcessor::set_precision_tolerance(double tolerance) {
    impl_->precision_tolerance = tolerance;
    logger_.info("Precision tolerance set to: " + std::to_string(tolerance));
}

std::string CGALMeshProcessor::get_cgal_info() const {
    #ifdef MAKO_HAS_CGAL
    return "CGAL-" + std::to_string(CGAL_VERSION_MAJOR) + "." + 
           std::to_string(CGAL_VERSION_MINOR) + "." + 
           std::to_string(CGAL_VERSION_PATCH);
    #else
    return "Not available";
    #endif
}

// ============================================================================
// INTERNAL CGAL FUNCTIONS
// ============================================================================

#ifdef MAKO_HAS_CGAL

CGALMeshProcessor::CGALMesh CGALMeshProcessor::mako_to_cgal(const Mesh& mako_mesh) {
    CGALMesh cgal_mesh;
    
    // Add vertices
    std::vector<typename CGALMesh::Vertex_index> vertex_indices;
    vertex_indices.reserve(mako_mesh.triangles.size() * 3);
    
    for (const auto& triangle : mako_mesh.triangles) {
        for (int i = 0; i < 3; ++i) {
            const Point3D& p = triangle.vertices[i];
            CGALPoint cgal_point(p.x, p.y, p.z);
            vertex_indices.push_back(cgal_mesh.add_vertex(cgal_point));
        }
    }
    
    // Add faces
    for (size_t i = 0; i < mako_mesh.triangles.size(); ++i) {
        size_t base_idx = i * 3;
        std::vector<typename CGALMesh::Vertex_index> face_vertices = {
            vertex_indices[base_idx],
            vertex_indices[base_idx + 1],
            vertex_indices[base_idx + 2]
        };
        cgal_mesh.add_face(face_vertices);
    }
    
    return cgal_mesh;
}

mako::geometry::Mesh CGALMeshProcessor::cgal_to_mako(const CGALMesh& cgal_mesh) {
    Mesh mako_mesh;
    mako_mesh.triangles.reserve(cgal_mesh.number_of_faces());
    
    // Convert faces back to triangles
    for (auto face : cgal_mesh.faces()) {
        Triangle triangle;
        int vertex_idx = 0;
        
        for (auto vertex : vertices_around_face(cgal_mesh.halfedge(face), cgal_mesh)) {
            if (vertex_idx >= 3) break; // Safety check
            
            const CGALPoint& cgal_point = cgal_mesh.point(vertex);
            triangle.vertices[vertex_idx] = Point3D(
                CGAL::to_double(cgal_point.x()),
                CGAL::to_double(cgal_point.y()),
                CGAL::to_double(cgal_point.z())
            );
            vertex_idx++;
        }
        
        if (vertex_idx == 3) {
            // Calculate normal
            triangle.normal = triangle.calculate_normal();
            mako_mesh.triangles.push_back(triangle);
        }
    }
    
    return mako_mesh;
}

bool CGALMeshProcessor::repair_self_intersections(CGALMesh& mesh) {
    try {
        std::vector<std::pair<typename CGALMesh::Face_index, typename CGALMesh::Face_index>> intersecting_faces;
        CGAL::Polygon_mesh_processing::self_intersections(mesh, std::back_inserter(intersecting_faces));
        
        if (!intersecting_faces.empty()) {
            logger_.info("Found " + std::to_string(intersecting_faces.size()) + " self-intersections");
            
            // Remove self-intersecting faces
            std::set<typename CGALMesh::Face_index> faces_to_remove;
            for (const auto& pair : intersecting_faces) {
                faces_to_remove.insert(pair.first);
                faces_to_remove.insert(pair.second);
            }
            
            for (auto face : faces_to_remove) {
                if (mesh.is_valid(face)) {
                    mesh.remove_face(face);
                }
            }
            
            mesh.collect_garbage();
            return true;
        }
        
        return false;
    } catch (const std::exception& e) {
        logger_.error("Self-intersection repair failed: " + std::string(e.what()));
        return false;
    }
}

bool CGALMeshProcessor::remove_degenerate_faces(CGALMesh& mesh) {
    try {
        size_t removed = CGAL::Polygon_mesh_processing::remove_degenerate_faces(mesh);
        return removed > 0;
    } catch (const std::exception& e) {
        logger_.error("Degenerate face removal failed: " + std::string(e.what()));
        return false;
    }
}

bool CGALMeshProcessor::merge_duplicate_vertices(CGALMesh& mesh, double tolerance) {
    try {
        size_t merged = CGAL::Polygon_mesh_processing::merge_duplicated_vertices_in_boundary_cycles(mesh);
        return merged > 0;
    } catch (const std::exception& e) {
        logger_.error("Vertex merging failed: " + std::string(e.what()));
        return false;
    }
}

bool CGALMeshProcessor::fill_holes(CGALMesh& mesh) {
    try {
        std::vector<typename CGALMesh::Halfedge_index> border_cycles;
        CGAL::Polygon_mesh_processing::extract_boundary_cycles(mesh, std::back_inserter(border_cycles));
        
        if (border_cycles.empty()) {
            return false; // No holes to fill
        }
        
        for (auto h : border_cycles) {
            CGAL::Polygon_mesh_processing::triangulate_hole(mesh, h);
        }
        
        return true;
    } catch (const std::exception& e) {
        logger_.error("Hole filling failed: " + std::string(e.what()));
        return false;
    }
}

bool CGALMeshProcessor::orient_faces(CGALMesh& mesh) {
    try {
        CGAL::Polygon_mesh_processing::orient_polygon_soup(mesh);
        return true;
    } catch (const std::exception& e) {
        logger_.error("Face orientation failed: " + std::string(e.what()));
        return false;
    }
}

std::pair<double, double> CGALMeshProcessor::compute_mesh_properties(const CGALMesh& mesh) {
    try {
        double volume = CGAL::to_double(CGAL::Polygon_mesh_processing::volume(mesh));
        double area = CGAL::to_double(CGAL::Polygon_mesh_processing::area(mesh));
        return {volume, area};
    } catch (const std::exception& e) {
        logger_.error("Property computation failed: " + std::string(e.what()));
        return {0.0, 0.0};
    }
}

BoundingBox CGALMeshProcessor::compute_bounding_box(const CGALMesh& mesh) {
    try {
        auto bbox = CGAL::Polygon_mesh_processing::bbox(mesh);
        
        BoundingBox result;
        result.min_point = Point3D(
            CGAL::to_double(bbox.xmin()),
            CGAL::to_double(bbox.ymin()),
            CGAL::to_double(bbox.zmin())
        );
        result.max_point = Point3D(
            CGAL::to_double(bbox.xmax()),
            CGAL::to_double(bbox.ymax()),
            CGAL::to_double(bbox.zmax())
        );
        result.is_valid = true;
        
        return result;
    } catch (const std::exception& e) {
        logger_.error("Bounding box computation failed: " + std::string(e.what()));
        return BoundingBox{};
    }
}

std::vector<Point3D> CGALMeshProcessor::analyze_mesh_thickness(const CGALMesh& mesh, double min_thickness, int sample_count) {
    std::vector<Point3D> thin_regions;
    
    try {
        // TODO: Implement proper thickness analysis with AABB tree
        logger_.warning("Thickness analysis implementation pending");
    } catch (const std::exception& e) {
        logger_.error("Thickness analysis failed: " + std::string(e.what()));
    }
    
    return thin_regions;
}

#endif // MAKO_HAS_CGAL

// ============================================================================
// FALLBACK IMPLEMENTATIONS
// ============================================================================

CGALProcessingResult CGALMeshProcessor::fallback_process_mesh(Mesh& mesh, const CGALProcessingOptions& options) {
    CGALProcessingResult result;
    
    // Use the existing MeshAnalyzer as fallback
    MeshAnalyzer analyzer;
    auto analysis = analyzer.analyze(mesh);
    
    result.original_triangles = mesh.triangles.size();
    result.final_triangles = result.original_triangles;
    result.original_manifold = analysis.is_manifold;
    result.original_watertight = analysis.is_watertight;
    result.final_manifold = result.original_manifold;
    result.final_watertight = result.original_watertight;
    result.volume = analysis.volume;
    result.surface_area = analysis.surface_area;
    result.bounding_box = analysis.bounding_box;
    
    result.success = true;
    
    logger_.info("Using fallback mesh processing (limited functionality)");
    
    return result;
}

CGALProcessingResult CGALMeshProcessor::fallback_validate_mesh(const Mesh& mesh) {
    return fallback_process_mesh(const_cast<Mesh&>(mesh), {});
}

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

CGALProcessingOptions create_processing_options(const std::string& preset) {
    CGALProcessingOptions options;
    
    if (preset == "fast") {
        options.fix_self_intersections = false;
        options.compute_thickness = false;
        options.use_parallel_processing = true;
    } else if (preset == "quality") {
        options.fix_self_intersections = true;
        options.compute_thickness = true;
        options.thickness_ray_count = 2000;
        options.min_thickness_threshold = 0.2;
    } else if (preset == "repair") {
        options.fix_self_intersections = true;
        options.remove_degenerate_faces = true;
        options.merge_duplicate_vertices = true;
        options.fill_holes = true;
        options.orient_faces_consistently = true;
        options.compute_thickness = false;
    }
    // "balanced" is default
    
    return options;
}

bool is_cgal_available() {
    #ifdef MAKO_HAS_CGAL
    return true;
    #else
    return false;
    #endif
}

CGALProcessingOptions get_recommended_options(size_t triangle_count) {
    CGALProcessingOptions options;
    
    if (triangle_count > 1000000) {
        // Large mesh - prioritize speed
        options.fix_self_intersections = false;
        options.compute_thickness = false;
        options.use_parallel_processing = true;
    } else if (triangle_count < 10000) {
        // Small mesh - can afford quality processing
        options.compute_thickness = true;
        options.thickness_ray_count = 2000;
    }
    
    return options;
}

} // namespace turbo_snail::geometry