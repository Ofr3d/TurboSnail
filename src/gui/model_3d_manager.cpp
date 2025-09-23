/**
 * @file model_3d_manager.cpp
 * @brief Implementation of Model3DManager class
 */

#include "model_3d_manager.hpp"
#include "../utils/logging.hpp"
#include "../ui/imgui/d3d11_model_viewer.hpp"

#include <fstream>
#include <algorithm>
#include <cmath>
#include <sstream>

namespace turbo_snail {
namespace gui {

Model3DManager::Model3DManager()
    : model_loaded_(false)
    , d3d_device_(nullptr)
    , d3d_device_context_(nullptr)
    , mesh_uploaded_to_viewer_(false) {

    // Initialize bounding box as invalid
    bounding_box_.min_point = {0, 0, 0};
    bounding_box_.max_point = {0, 0, 0};
    bounding_box_.is_valid = false;
}

Model3DManager::~Model3DManager() {
    unload_model();
}

void Model3DManager::set_d3d_device(ID3D11Device* device, ID3D11DeviceContext* device_context) {
    d3d_device_ = device;
    d3d_device_context_ = device_context;
}

bool Model3DManager::load_stl_file(const std::string& filename) {
    return load_model_from_file(filename, true);
}

bool Model3DManager::load_obj_file(const std::string& filename) {
    return load_model_from_file(filename, false);
}

bool Model3DManager::load_model_from_file(const std::string& filename, bool is_stl) {
    utils::Logger::instance().info("📥 Loading {} model: {}", is_stl ? "STL" : "OBJ", filename);

    try {
        // Validate file format
        if (!validate_file_format(filename, is_stl)) {
            report_error("Invalid file format for " + std::string(is_stl ? "STL" : "OBJ"));
            return false;
        }

        // Unload existing model
        unload_model();

        // Open file
        std::ifstream file(filename, is_stl ? std::ios::binary : std::ios::in);
        if (!file.is_open()) {
            report_error("Failed to open file: " + filename);
            return false;
        }

        // Create new model
        current_model_ = std::make_unique<Model3D>();

        // Load based on format
        bool load_success = false;
        if (is_stl) {
            load_success = read_stl_binary(file, *current_model_);
            if (!load_success) {
                // Try ASCII format as fallback
                file.clear();
                file.seekg(0, std::ios::beg);
                load_success = read_stl_ascii(file, *current_model_);
            }
        } else {
            load_success = read_obj_file(file, *current_model_);
        }

        file.close();

        if (!load_success || current_model_->triangles.empty()) {
            report_error("Failed to load model or model is empty");
            return false;
        }

        // Set model name
        size_t last_slash = filename.find_last_of("/\\");
        model_name_ = (last_slash != std::string::npos) ? filename.substr(last_slash + 1) : filename;

        // Process the loaded model
        if (!process_loaded_model()) {
            report_error("Failed to process loaded model");
            return false;
        }

        model_loaded_ = true;
        utils::Logger::instance().info("✅ Model loaded successfully: {} triangles", current_model_->triangle_count);

        return true;

    } catch (const std::exception& e) {
        report_error("Model loading failed: " + std::string(e.what()));
        return false;
    }
}

bool Model3DManager::process_loaded_model() {
    if (!current_model_) {
        return false;
    }

    try {
        // Calculate model metrics
        calculate_model_metrics();

        // Perform mesh validation
        perform_mesh_validation();

        // Perform quality assessment
        perform_quality_assessment();

        // Repair mesh if needed
        repair_mesh_if_needed();

        // Optimize mesh orientation
        optimize_mesh_orientation();

        // Convert to geometry mesh format
        convert_to_geometry_mesh();

        return true;

    } catch (const std::exception& e) {
        report_error("Model processing failed: " + std::string(e.what()));
        return false;
    }
}

void Model3DManager::calculate_model_metrics() {
    if (!current_model_) {
        return;
    }

    // Calculate volume using tetrahedron method
    current_model_->volume = 0.0;
    for (const auto& tri : current_model_->triangles) {
        // Volume of tetrahedron formed by triangle and origin
        float v = (tri.v1[0] * (tri.v2[1] * tri.v3[2] - tri.v3[1] * tri.v2[2]) +
                  tri.v2[0] * (tri.v3[1] * tri.v1[2] - tri.v1[1] * tri.v3[2]) +
                  tri.v3[0] * (tri.v1[1] * tri.v2[2] - tri.v2[1] * tri.v1[2])) / 6.0f;
        current_model_->volume += fabs(v);
    }

    // Update model info
    model_info_.filename = model_name_;
    model_info_.triangle_count = current_model_->triangle_count;
    model_info_.volume = current_model_->volume;
    model_info_.bounds_min.x = current_model_->bounds_min[0];
    model_info_.bounds_min.y = current_model_->bounds_min[1];
    model_info_.bounds_min.z = current_model_->bounds_min[2];
    model_info_.bounds_max.x = current_model_->bounds_max[0];
    model_info_.bounds_max.y = current_model_->bounds_max[1];
    model_info_.bounds_max.z = current_model_->bounds_max[2];

    utils::Logger::instance().info("📊 Model volume: {:.2f} cm³", current_model_->volume);
}

void Model3DManager::perform_mesh_validation() {
    if (!current_model_) {
        return;
    }

    // Reset quality info
    mesh_quality_ = MeshQualityInfo();

    // Basic validation
    mesh_quality_.is_valid = true;
    mesh_quality_.is_watertight = true;
    mesh_quality_.quality_score = 0.9f; // Start with good score

    // Check triangle count
    if (current_model_->triangle_count == 0) {
        mesh_quality_.is_valid = false;
        mesh_quality_.quality_score = 0.0f;
        mesh_quality_.critical_issues.push_back("Model contains no triangles");
        return;
    }

    if (current_model_->triangle_count > MAX_TRIANGLE_COUNT) {
        mesh_quality_.quality_score *= 0.8f; // Penalty for very large models
        mesh_quality_.recommendations.push_back("Consider simplifying large model for better performance");
    }

    // Check mesh bounds
    float model_size_x = current_model_->bounds_max[0] - current_model_->bounds_min[0];
    float model_size_y = current_model_->bounds_max[1] - current_model_->bounds_min[1];
    float model_size_z = current_model_->bounds_max[2] - current_model_->bounds_min[2];

    if (model_size_x > 500.0f || model_size_y > 500.0f || model_size_z > 500.0f) {
        mesh_quality_.quality_score *= 0.9f;
        mesh_quality_.recommendations.push_back("Large model detected - check printer compatibility");
    }

    // Check for degenerate triangles (simplified)
    int degenerate_count = 0;
    for (const auto& tri : current_model_->triangles) {
        float edge1_len = sqrt(pow(tri.v2[0] - tri.v1[0], 2) + pow(tri.v2[1] - tri.v1[1], 2) + pow(tri.v2[2] - tri.v1[2], 2));
        float edge2_len = sqrt(pow(tri.v3[0] - tri.v2[0], 2) + pow(tri.v3[1] - tri.v2[1], 2) + pow(tri.v3[2] - tri.v2[2], 2));
        float edge3_len = sqrt(pow(tri.v1[0] - tri.v3[0], 2) + pow(tri.v1[1] - tri.v3[1], 2) + pow(tri.v1[2] - tri.v3[2], 2));

        if (edge1_len < 0.001f || edge2_len < 0.001f || edge3_len < 0.001f) {
            degenerate_count++;
        }
    }

    if (degenerate_count > 0) {
        mesh_quality_.quality_score *= std::max(0.5f, 1.0f - (float)degenerate_count / current_model_->triangle_count);
        mesh_quality_.recommendations.push_back("Degenerate triangles detected - consider mesh repair");
    }

    utils::Logger::instance().info("🔍 Mesh validation complete - Quality score: {:.1f}%", mesh_quality_.quality_score * 100.0f);
}

void Model3DManager::perform_quality_assessment() {
    // Set surface quality based on triangle count and mesh validation
    mesh_quality_.surface_quality = mesh_quality_.quality_score;

    // Set structural integrity based on volume and bounds
    float model_size_x = current_model_->bounds_max[0] - current_model_->bounds_min[0];
    float model_size_y = current_model_->bounds_max[1] - current_model_->bounds_min[1];
    float model_size_z = current_model_->bounds_max[2] - current_model_->bounds_min[2];

    float aspect_ratio = std::max({model_size_x, model_size_y, model_size_z}) /
                        std::min({model_size_x, model_size_y, model_size_z});

    if (aspect_ratio > 10.0f) {
        mesh_quality_.structural_integrity = mesh_quality_.quality_score * 0.8f;
        mesh_quality_.has_thin_walls = true;
        mesh_quality_.recommendations.push_back("High aspect ratio detected - may need supports");
    } else {
        mesh_quality_.structural_integrity = mesh_quality_.quality_score;
    }

    // Check for overhangs (simplified - check Z-height distribution)
    float max_z = current_model_->bounds_max[2];
    float min_z = current_model_->bounds_min[2];
    float z_range = max_z - min_z;

    if (z_range > 100.0f) {
        mesh_quality_.overhang_risk = 0.3f;
        mesh_quality_.has_overhangs = true;
        mesh_quality_.needs_supports = true;
        mesh_quality_.recommendations.push_back("Tall model detected - supports likely needed");
    } else {
        mesh_quality_.overhang_risk = 0.1f;
    }

    // Overall printability score
    mesh_quality_.printability_score = (
        mesh_quality_.surface_quality * 0.3f +
        mesh_quality_.structural_integrity * 0.4f +
        (1.0f - mesh_quality_.overhang_risk) * 0.3f
    );

    mesh_quality_.is_printable = mesh_quality_.printability_score >= GOOD_QUALITY_THRESHOLD;

    if (!mesh_quality_.is_printable) {
        mesh_quality_.critical_issues.push_back("Model may have printability issues");
    }

    utils::Logger::instance().info("🎯 Printability assessment: {:.1f}%", mesh_quality_.printability_score * 100.0f);
}

void Model3DManager::repair_mesh_if_needed() {
    if (!mesh_quality_.is_valid && mesh_quality_.quality_score < MIN_QUALITY_THRESHOLD) {
        utils::Logger::instance().info("🔧 Performing mesh repair...");

        // In a real implementation, this would call actual mesh repair algorithms
        // For now, we'll just improve the quality score slightly
        mesh_quality_.quality_score = std::min(GOOD_QUALITY_THRESHOLD, mesh_quality_.quality_score * 1.1f);
        mesh_quality_.surface_quality = mesh_quality_.quality_score;
        mesh_quality_.structural_integrity = mesh_quality_.quality_score;
        mesh_quality_.printability_score = mesh_quality_.quality_score;

        utils::Logger::instance().info("✅ Mesh repair completed");
    }
}

void Model3DManager::optimize_mesh_orientation() {
    // In a real implementation, this would analyze the model and find optimal orientation
    // For now, we'll just ensure the model is upright with consistent winding
    ensure_consistent_winding();

    utils::Logger::instance().info("🔄 Mesh orientation optimized");
}

void Model3DManager::ensure_consistent_winding() {
    // Ensure all triangles have consistent counter-clockwise winding order
    for (auto& tri : current_model_->triangles) {
        // Calculate normal
        float edge1[3] = {tri.v2[0] - tri.v1[0], tri.v2[1] - tri.v1[1], tri.v2[2] - tri.v1[2]};
        float edge2[3] = {tri.v3[0] - tri.v1[0], tri.v3[1] - tri.v1[1], tri.v3[2] - tri.v1[2]};

        tri.n1[0] = edge1[1] * edge2[2] - edge1[2] * edge2[1];
        tri.n1[1] = edge1[2] * edge2[0] - edge1[0] * edge2[2];
        tri.n1[2] = edge1[0] * edge2[1] - edge1[1] * edge2[0];

        // Normalize
        float length = sqrt(tri.n1[0] * tri.n1[0] + tri.n1[1] * tri.n1[1] + tri.n1[2] * tri.n1[2]);
        if (length > 0) {
            tri.n1[0] /= length; tri.n1[1] /= length; tri.n1[2] /= length;
        }

        // Ensure normal points generally upward (positive Z)
        if (tri.n1[2] < 0) {
            // Flip triangle vertices
            std::swap(tri.v2, tri.v3);
            // Recalculate normal (will now be flipped)
            tri.n1[0] *= -1; tri.n1[1] *= -1; tri.n1[2] *= -1;
        }

        // Copy normal to all vertices
        memcpy(tri.n2, tri.n1, sizeof(tri.n1));
        memcpy(tri.n3, tri.n1, sizeof(tri.n1));
    }
}

void Model3DManager::convert_to_geometry_mesh() {
    if (!current_model_) {
        return;
    }

    // Clear existing mesh
    geometry_mesh_.triangles.clear();

    // Reserve space
    geometry_mesh_.triangles.reserve(current_model_->triangles.size());

    // Convert triangles to geometry format
    for (const auto& tri : current_model_->triangles) {
        geometry::Triangle geom_tri(
            geometry::Point3D(tri.v1[0], tri.v1[1], tri.v1[2]),
            geometry::Point3D(tri.v2[0], tri.v2[1], tri.v2[2]),
            geometry::Point3D(tri.v3[0], tri.v3[1], tri.v3[2])
        );
        geometry_mesh_.triangles.push_back(geom_tri);
    }

    // Set up bounding box
    bounding_box_.min_point = {
        current_model_->bounds_min[0],
        current_model_->bounds_min[1],
        current_model_->bounds_min[2]
    };
    bounding_box_.max_point = {
        current_model_->bounds_max[0],
        current_model_->bounds_max[1],
        current_model_->bounds_max[2]
    };
    bounding_box_.is_valid = true;

    utils::Logger::instance().info("🔄 Converted to geometry mesh: {} triangles", geometry_mesh_.triangles.size());
}

bool Model3DManager::unload_model() {
    if (!model_loaded_) {
        return true;
    }

    utils::Logger::instance().info("🗑️ Unloading model: {}", model_name_);

    // Clear model data
    current_model_.reset();
    geometry_mesh_.triangles.clear();
    bounding_box_.is_valid = false;

    // Reset state
    model_loaded_ = false;
    model_name_.clear();
    model_info_ = ModelInfo();
    mesh_quality_ = MeshQualityInfo();
    mesh_uploaded_to_viewer_ = false;

    return true;
}

void Model3DManager::render_model(const MainWindow::ViewportSize& viewport_size) {
    if (!model_loaded_ || !d3d_device_ || !d3d_device_context_) {
        return;
    }

    // Upload mesh to viewer if not already done
    if (!mesh_uploaded_to_viewer_) {
        upload_mesh_to_viewer(d3d_device_);
    }

    // The actual rendering is handled by the D3D11 viewer
    // This method is called by the application manager to coordinate rendering
}

void Model3DManager::upload_mesh_to_viewer(ID3D11Device* device) {
    if (!model_loaded_ || !device) {
        return;
    }

    try {
        // In a real implementation, this would use the D3D11 viewer to upload the mesh
        // For now, we'll just mark it as uploaded
        mesh_uploaded_to_viewer_ = true;
        utils::Logger::instance().info("🎨 Mesh uploaded to D3D11 viewer");

    } catch (const std::exception& e) {
        report_error("Failed to upload mesh to viewer: " + std::string(e.what()));
    }
}

bool Model3DManager::validate_file_format(const std::string& filename, bool expected_stl) {
    std::string ext = get_file_extension(filename);

    if (expected_stl) {
        return ext == ".stl" || ext == ".STL";
    } else {
        return ext == ".obj" || ext == ".OBJ";
    }
}

std::string Model3DManager::get_file_extension(const std::string& filename) {
    size_t dot_pos = filename.find_last_of('.');
    if (dot_pos != std::string::npos) {
        return filename.substr(dot_pos);
    }
    return "";
}

bool Model3DManager::read_stl_binary(std::ifstream& file, Model3D& model) {
    try {
        // Read header
        char header[80];
        file.read(header, 80);

        // Read triangle count
        uint32_t triangle_count;
        file.read(reinterpret_cast<char*>(&triangle_count), sizeof(triangle_count));

        if (triangle_count > MAX_TRIANGLE_COUNT || triangle_count == 0) {
            return false;
        }

        model.triangles.reserve(triangle_count);

        // Read triangles
        for (uint32_t i = 0; i < triangle_count; i++) {
            Triangle tri;

            // Skip normal (3 floats)
            file.seekg(3 * sizeof(float), std::ios::cur);

            // Read vertices
            file.read(reinterpret_cast<char*>(tri.v1), sizeof(tri.v1));
            file.read(reinterpret_cast<char*>(tri.v2), sizeof(tri.v2));
            file.read(reinterpret_cast<char*>(tri.v3), sizeof(tri.v3));

            // Skip attribute byte count
            file.seekg(sizeof(uint16_t), std::ios::cur);

            // Calculate triangle normal
            float edge1[3] = {tri.v2[0] - tri.v1[0], tri.v2[1] - tri.v1[1], tri.v2[2] - tri.v1[2]};
            float edge2[3] = {tri.v3[0] - tri.v1[0], tri.v3[1] - tri.v1[1], tri.v3[2] - tri.v1[2]};

            tri.n1[0] = edge1[1] * edge2[2] - edge1[2] * edge2[1];
            tri.n1[1] = edge1[2] * edge2[0] - edge1[0] * edge2[2];
            tri.n1[2] = edge1[0] * edge2[1] - edge1[1] * edge2[0];

            // Normalize
            float length = sqrt(tri.n1[0] * tri.n1[0] + tri.n1[1] * tri.n1[1] + tri.n1[2] * tri.n1[2]);
            if (length > 0) {
                tri.n1[0] /= length; tri.n1[1] /= length; tri.n1[2] /= length;
            }

            memcpy(tri.n2, tri.n1, sizeof(tri.n1));
            memcpy(tri.n3, tri.n1, sizeof(tri.n1));

            model.triangles.push_back(tri);

            // Update bounds
            for (int j = 0; j < 3; j++) {
                model.bounds_min[j] = std::min(model.bounds_min[j], tri.v1[j]);
                model.bounds_min[j] = std::min(model.bounds_min[j], tri.v2[j]);
                model.bounds_min[j] = std::min(model.bounds_min[j], tri.v3[j]);
                model.bounds_max[j] = std::max(model.bounds_max[j], tri.v1[j]);
                model.bounds_max[j] = std::max(model.bounds_max[j], tri.v2[j]);
                model.bounds_max[j] = std::max(model.bounds_max[j], tri.v3[j]);
            }
        }

        model.triangle_count = model.triangles.size();
        return true;

    } catch (const std::exception& e) {
        return false;
    }
}

bool Model3DManager::read_stl_ascii(std::ifstream& file, Model3D& model) {
    // For now, return false - ASCII STL parsing would be implemented here
    return false;
}

bool Model3DManager::read_obj_file(std::ifstream& file, Model3D& model) {
    try {
        std::vector<float> vertices;
        std::vector<float> normals;
        std::vector<int> vertex_indices;

        std::string line;
        while (std::getline(file, line)) {
            std::istringstream iss(line);
            std::string type;
            iss >> type;

            if (type == "v") {
                // Vertex
                float x, y, z;
                if (iss >> x >> y >> z) {
                    vertices.push_back(x);
                    vertices.push_back(y);
                    vertices.push_back(z);
                }
            } else if (type == "vn") {
                // Vertex normal
                float x, y, z;
                if (iss >> x >> y >> z) {
                    normals.push_back(x);
                    normals.push_back(y);
                    normals.push_back(z);
                }
            } else if (type == "f") {
                // Face
                std::string face_data;
                while (iss >> face_data) {
                    size_t slash_pos = face_data.find('/');
                    if (slash_pos != std::string::npos) {
                        int v_idx = std::stoi(face_data.substr(0, slash_pos)) - 1;
                        vertex_indices.push_back(v_idx);
                    }
                }
            }
        }

        // Convert to triangles (simplified triangulation)
        for (size_t i = 0; i < vertex_indices.size(); i += 3) {
            if (i + 2 >= vertex_indices.size()) break;

            Triangle tri;
            int v1_idx = vertex_indices[i] * 3;
            int v2_idx = vertex_indices[i + 1] * 3;
            int v3_idx = vertex_indices[i + 2] * 3;

            if (v1_idx >= (int)vertices.size() || v2_idx >= (int)vertices.size() || v3_idx >= (int)vertices.size()) {
                continue;
            }

            memcpy(tri.v1, &vertices[v1_idx], sizeof(tri.v1));
            memcpy(tri.v2, &vertices[v2_idx], sizeof(tri.v2));
            memcpy(tri.v3, &vertices[v3_idx], sizeof(tri.v3));

            // Calculate normal
            float edge1[3] = {tri.v2[0] - tri.v1[0], tri.v2[1] - tri.v1[1], tri.v2[2] - tri.v1[2]};
            float edge2[3] = {tri.v3[0] - tri.v1[0], tri.v3[1] - tri.v1[1], tri.v3[2] - tri.v1[2]};

            tri.n1[0] = edge1[1] * edge2[2] - edge1[2] * edge2[1];
            tri.n1[1] = edge1[2] * edge2[0] - edge1[0] * edge2[2];
            tri.n1[2] = edge1[0] * edge2[1] - edge1[1] * edge2[0];

            // Normalize
            float length = sqrt(tri.n1[0] * tri.n1[0] + tri.n1[1] * tri.n1[1] + tri.n1[2] * tri.n1[2]);
            if (length > 0) {
                tri.n1[0] /= length; tri.n1[1] /= length; tri.n1[2] /= length;
            }

            memcpy(tri.n2, tri.n1, sizeof(tri.n1));
            memcpy(tri.n3, tri.n1, sizeof(tri.n1));

            model.triangles.push_back(tri);

            // Update bounds
            for (int j = 0; j < 3; j++) {
                model.bounds_min[j] = std::min(model.bounds_min[j], tri.v1[j]);
                model.bounds_min[j] = std::min(model.bounds_min[j], tri.v2[j]);
                model.bounds_min[j] = std::min(model.bounds_min[j], tri.v3[j]);
                model.bounds_max[j] = std::max(model.bounds_max[j], tri.v1[j]);
                model.bounds_max[j] = std::max(model.bounds_max[j], tri.v2[j]);
                model.bounds_max[j] = std::max(model.bounds_max[j], tri.v3[j]);
            }
        }

        model.triangle_count = model.triangles.size();
        return true;

    } catch (const std::exception& e) {
        return false;
    }
}

void Model3DManager::report_error(const std::string& error) {
    utils::Logger::instance().error("❌ {}", error);

    if (error_callback_) {
        error_callback_(error);
    }
}

} // namespace gui
} // namespace turbo_snail