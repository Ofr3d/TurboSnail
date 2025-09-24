/**
 * @file stl_loader.cpp
 * @brief Implementation of industrial-strength STL file loader
 */

#include "stl_loader.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"

#include <fstream>
#include <filesystem>
#include <algorithm>
#include <cstring>
#include <memory>
#include <sstream>
#include <iomanip>

#ifdef _WIN32
#include <windows.h>
#include <memoryapi.h>
#else
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#endif

namespace turbo_snail {
namespace io {

// Platform-specific memory mapping implementation
struct StlLoader::MappedFile {
#ifdef _WIN32
    HANDLE file_handle = INVALID_HANDLE_VALUE;
    HANDLE mapping_handle = NULL;
    LPVOID mapped_address = nullptr;
    size_t mapped_size = 0;
#else
    int file_descriptor = -1;
    void* mapped_address = nullptr;
    size_t mapped_size = 0;
#endif

    ~MappedFile() {
        unmap();
    }

    bool is_valid() const {
#ifdef _WIN32
        return mapped_address != nullptr && mapping_handle != NULL && file_handle != INVALID_HANDLE_VALUE;
#else
        return mapped_address != nullptr && file_descriptor != -1;
#endif
    }

    void unmap() {
#ifdef _WIN32
        if (mapped_address != nullptr) {
            UnmapViewOfFile(mapped_address);
            mapped_address = nullptr;
        }
        if (mapping_handle != NULL) {
            CloseHandle(mapping_handle);
            mapping_handle = NULL;
        }
        if (file_handle != INVALID_HANDLE_VALUE) {
            CloseHandle(file_handle);
            file_handle = INVALID_HANDLE_VALUE;
        }
#else
        if (mapped_address != nullptr) {
            munmap(mapped_address, mapped_size);
            mapped_address = nullptr;
        }
        if (file_descriptor != -1) {
            close(file_descriptor);
            file_descriptor = -1;
        }
#endif
        mapped_size = 0;
    }
};

StlLoader::StlLoader() : last_stats_{} {
    utils::Logger::instance().debug("STL Loader initialized");
}

StlLoader::~StlLoader() {
    utils::Logger::instance().debug("STL Loader destroyed");
}

std::pair<Mesh, StlLoadStats> StlLoader::load_file(const std::string& filename,
                                                   const StlLoadParameters& params) {
    auto start_time = std::chrono::high_resolution_clock::now();
    last_stats_ = StlLoadStats{};
    load_start_time_ = start_time;

    try {
        // Check file existence and size
        if (!std::filesystem::exists(filename)) {
            add_error(last_stats_, "File not found: " + filename);
            return {Mesh{}, last_stats_};
        }

        // Get file size
        auto file_size = std::filesystem::file_size(filename);
        last_stats_.input_file_size = file_size;
        last_stats_.file_size_mb = file_size / (1024.0 * 1024.0);

        utils::Logger::instance().info("📥 Loading STL file: " + filename +
                                      " (" + std::to_string(last_stats_.file_size_mb, 1) + " MB)");

        // Detect format
        bool is_binary = is_binary_stl(filename);

        // Choose loading method based on parameters and file size
        if (is_binary && params.use_memory_mapping &&
            last_stats_.file_size_mb > params.memory_threshold_mb) {
            update_progress(0.0, "Loading binary STL with memory mapping");
            return load_binary_stl_mapped(filename, params);
        } else if (is_binary) {
            update_progress(0.0, "Loading binary STL");
            return load_binary_stl(filename, params);
        } else {
            update_progress(0.0, "Loading ASCII STL");
            return load_ascii_stl(filename, params);
        }

    } catch (const std::exception& e) {
        add_error(last_stats_, "Exception during STL loading: " + std::string(e.what()));
        utils::Logger::instance().error("STL loading failed: {}", e.what());
        return {Mesh{}, last_stats_};
    }
}

std::pair<Mesh, StlLoadStats> StlLoader::load_from_memory(const uint8_t* data, size_t size,
                                                         const StlLoadParameters& params) {
    auto start_time = std::chrono::high_resolution_clock::now();
    last_stats_ = StlLoadStats{};
    load_start_time_ = start_time;

    try {
        if (!data || size < BINARY_STL_MIN_SIZE) {
            add_error(last_stats_, "Invalid memory buffer for STL loading");
            return {Mesh{}, last_stats_};
        }

        last_stats_.input_file_size = size;
        last_stats_.file_size_mb = size / (1024.0 * 1024.0);

        // Try to detect if it's binary format
        uint32_t triangle_count = read_uint32_le(data + 80);
        size_t expected_size = BINARY_STL_MIN_SIZE + triangle_count * STL_TRIANGLE_SIZE;

        if (size >= expected_size - 4 && size <= expected_size + 4) {
            return load_binary_stl_from_memory(data, size, params);
        } else {
            return load_ascii_stl_from_memory(data, size, params);
        }

    } catch (const std::exception& e) {
        add_error(last_stats_, "Exception during memory STL loading: " + std::string(e.what()));
        return {Mesh{}, last_stats_};
    }
}

std::pair<Mesh, StlLoadStats> StlLoader::load_binary_stl(const std::string& filename,
                                                         const StlLoadParameters& params) {
    Mesh mesh;
    auto validation_start = std::chrono::high_resolution_clock::now();

    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        add_error(last_stats_, "Cannot open binary STL file: " + filename);
        return {mesh, last_stats_};
    }

    // Read header
    std::vector<char> header(STL_BINARY_HEADER_SIZE);
    if (!file.read(header.data(), STL_BINARY_HEADER_SIZE)) {
        add_error(last_stats_, "Failed to read STL header");
        return {mesh, last_stats_};
    }

    // Read triangle count
    uint32_t triangle_count;
    if (!file.read(reinterpret_cast<char*>(&triangle_count), sizeof(triangle_count))) {
        add_error(last_stats_, "Failed to read triangle count");
        return {mesh, last_stats_};
    }

    last_stats_.total_triangles = triangle_count;
    mesh.triangles.reserve(std::min(triangle_count, params.initial_triangle_capacity));

    utils::Logger::instance().info("📊 Binary STL: {} triangles reported", triangle_count);

    // Read triangles
    std::vector<char> triangle_buffer(STL_TRIANGLE_SIZE);
    for (uint32_t i = 0; i < triangle_count; ++i) {
        if (!file.read(triangle_buffer.data(), STL_TRIANGLE_SIZE)) {
            if (params.continue_on_errors) {
                add_warning(last_stats_, "Incomplete triangle at index " + std::to_string(i));
                break;
            } else {
                add_error(last_stats_, "Incomplete triangle at index " + std::to_string(i));
                return {mesh, last_stats_};
            }
        }

        // Parse triangle
        const uint8_t* tri_data = reinterpret_cast<const uint8_t*>(triangle_buffer.data());
        Triangle tri;

        // Skip normal (12 bytes) - we'll recalculate it later
        // Read vertices
        float vertices[9];
        for (int j = 0; j < 9; ++j) {
            vertices[j] = read_float_le(tri_data + 12 + j * 4);
        }

        tri.v1 = Point3D(vertices[0], vertices[1], vertices[2]);
        tri.v2 = Point3D(vertices[3], vertices[4], vertices[5]);
        tri.v3 = Point3D(vertices[6], vertices[7], vertices[8]);

        // Validate and process triangle
        if (params.validation_level >= StlLoadParameters::ValidationLevel::BASIC) {
            if (!validate_triangle(tri, last_stats_)) {
                continue;
            }
        }

        mesh.triangles.push_back(tri);
        last_stats_.valid_triangles++;

        // Progress reporting
        if (params.enable_progress_reporting &&
            (i + 1) % params.progress_update_interval == 0) {
            double progress = (i + 1.0) / triangle_count;
            update_progress(progress * 0.8, "Loading triangles");
        }
    }

    // Post-processing
    if (params.validation_level >= StlLoadParameters::ValidationLevel::STRICT) {
        post_process_mesh(mesh, params);
    }

    auto validation_end = std::chrono::high_resolution_clock::now();
    last_stats_.validation_time =
        std::chrono::duration<double>(validation_end - validation_start).count();

    finalize_mesh(mesh, filename, params);
    return {mesh, last_stats_};
}

std::pair<Mesh, StlLoadStats> StlLoader::load_binary_stl_mapped(const std::string& filename,
                                                                 const StlLoadParameters& params) {
    Mesh mesh;
    auto mapped_file = open_memory_mapped_file(filename);

    if (!mapped_file || !mapped_file->is_valid()) {
        add_error(last_stats_, "Failed to memory map file: " + filename);
        return {mesh, last_stats_};
    }

    const uint8_t* data = static_cast<const uint8_t*>(mapped_file->mapped_address);
    size_t size = mapped_file->mapped_size;

    if (size < BINARY_STL_MIN_SIZE) {
        add_error(last_stats_, "File too small for binary STL");
        return {mesh, last_stats_};
    }

    return load_binary_stl_from_memory(data, size, params);
}

std::pair<Mesh, StlLoadStats> StlLoader::load_binary_stl_from_memory(const uint8_t* data, size_t size,
                                                                     const StlLoadParameters& params) {
    Mesh mesh;
    auto validation_start = std::chrono::high_resolution_clock::now();

    // Read triangle count
    uint32_t triangle_count = read_uint32_le(data + 80);
    last_stats_.total_triangles = triangle_count;

    // Validate file size
    size_t expected_size = BINARY_STL_MIN_SIZE + triangle_count * STL_TRIANGLE_SIZE;
    if (size < expected_size - 4 || size > expected_size + 4) {
        add_warning(last_stats_, "File size doesn't match triangle count");
    }

    mesh.triangles.reserve(std::min(triangle_count, params.initial_triangle_capacity));

    utils::Logger::instance().info("📊 Binary STL (memory mapped): {} triangles", triangle_count);

    const uint8_t* triangle_data = data + BINARY_STL_MIN_SIZE;
    for (uint32_t i = 0; i < triangle_count; ++i) {
        if (triangle_data + STL_TRIANGLE_SIZE > data + size) {
            add_warning(last_stats_, "Unexpected end of file at triangle " + std::to_string(i));
            break;
        }

        // Parse triangle directly from memory
        Triangle tri;

        // Skip normal (12 bytes)
        const uint8_t* vertex_data = triangle_data + 12;

        // Read vertices
        tri.v1 = Point3D(read_float_le(vertex_data),
                          read_float_le(vertex_data + 4),
                          read_float_le(vertex_data + 8));
        tri.v2 = Point3D(read_float_le(vertex_data + 12),
                          read_float_le(vertex_data + 16),
                          read_float_le(vertex_data + 20));
        tri.v3 = Point3D(read_float_le(vertex_data + 24),
                          read_float_le(vertex_data + 28),
                          read_float_le(vertex_data + 32));

        // Validate and process triangle
        if (params.validation_level >= StlLoadParameters::ValidationLevel::BASIC) {
            if (!validate_triangle(tri, last_stats_)) {
                triangle_data += STL_TRIANGLE_SIZE;
                continue;
            }
        }

        mesh.triangles.push_back(tri);
        last_stats_.valid_triangles++;
        triangle_data += STL_TRIANGLE_SIZE;

        // Progress reporting
        if (params.enable_progress_reporting &&
            (i + 1) % params.progress_update_interval == 0) {
            double progress = (i + 1.0) / triangle_count;
            update_progress(progress * 0.8, "Loading triangles (memory mapped)");
        }
    }

    // Post-processing
    if (params.validation_level >= StlLoadParameters::ValidationLevel::STRICT) {
        post_process_mesh(mesh, params);
    }

    auto validation_end = std::chrono::high_resolution_clock::now();
    last_stats_.validation_time =
        std::chrono::duration<double>(validation_end - validation_start).count();

    finalize_mesh(mesh, "memory buffer", params);
    return {mesh, last_stats_};
}

std::pair<Mesh, StlLoadStats> StlLoader::load_ascii_stl(const std::string& filename,
                                                         const StlLoadParameters& params) {
    Mesh mesh;
    auto validation_start = std::chrono::high_resolution_clock::now();

    std::ifstream file(filename);
    if (!file.is_open()) {
        add_error(last_stats_, "Cannot open ASCII STL file: " + filename);
        return {mesh, last_stats_};
    }

    std::string line;
    size_t line_number = 0;
    size_t triangle_count = 0;
    bool in_facet = false;
    int vertex_count = 0;
    Triangle current_tri;

    mesh.triangles.reserve(params.initial_triangle_capacity);

    while (std::getline(file, line)) {
        line_number++;
        trim_string(line);

        if (line.empty() || line[0] == '#') {
            continue;
        }

        if (line.find("facet normal") == 0) {
            if (in_facet) {
                add_warning(last_stats_, "Unclosed facet at line " + std::to_string(line_number));
            }

            in_facet = true;
            vertex_count = 0;
            triangle_count++;

        } else if (line.find("vertex") == 0) {
            if (!in_facet) {
                add_warning(last_stats_, "Vertex outside facet at line " + std::to_string(line_number));
                continue;
            }

            if (vertex_count >= 3) {
                add_warning(last_stats_, "Too many vertices in facet at line " + std::to_string(line_number));
                continue;
            }

            // Parse vertex coordinates
            std::istringstream iss(line.substr(6)); // Skip "vertex"
            double x, y, z;
            if (iss >> x >> y >> z) {
                if (vertex_count == 0) current_tri.v1 = Point3D(x, y, z);
                else if (vertex_count == 1) current_tri.v2 = Point3D(x, y, z);
                else if (vertex_count == 2) current_tri.v3 = Point3D(x, y, z);
                vertex_count++;
            } else {
                add_warning(last_stats_, "Invalid vertex format at line " + std::to_string(line_number));
            }

        } else if (line.find("endfacet") == 0) {
            if (!in_facet) {
                add_warning(last_stats_, "endfacet without facet at line " + std::to_string(line_number));
                continue;
            }

            in_facet = false;

            if (vertex_count == 3) {
                // Validate and process triangle
                if (params.validation_level >= StlLoadParameters::ValidationLevel::BASIC) {
                    if (!validate_triangle(current_tri, last_stats_)) {
                        continue;
                    }
                }

                mesh.triangles.push_back(current_tri);
                last_stats_.valid_triangles++;
            } else {
                add_warning(last_stats_, "Incomplete facet with " + std::to_string(vertex_count) +
                           " vertices at line " + std::to_string(line_number));
                last_stats_.degenerate_triangles++;
            }

            // Progress reporting
            if (params.enable_progress_reporting &&
                mesh.triangles.size() % params.progress_update_interval == 0) {
                double progress = mesh.triangles.size() / std::max(triangle_count, size_t(1));
                update_progress(progress * 0.8, "Loading ASCII triangles");
            }
        }
    }

    last_stats_.total_triangles = triangle_count;

    if (in_facet) {
        add_warning(last_stats_, "Unclosed facet at end of file");
    }

    // Post-processing
    if (params.validation_level >= StlLoadParameters::ValidationLevel::STRICT) {
        post_process_mesh(mesh, params);
    }

    auto validation_end = std::chrono::high_resolution_clock::now();
    last_stats_.validation_time =
        std::chrono::duration<double>(validation_end - validation_start).count();

    finalize_mesh(mesh, filename, params);
    return {mesh, last_stats_};
}

std::pair<Mesh, StlLoadStats> StlLoader::load_ascii_stl_from_memory(const uint8_t* data, size_t size,
                                                                     const StlLoadParameters& params) {
    // Convert memory buffer to string stream for ASCII parsing
    std::string content(reinterpret_cast<const char*>(data), size);
    std::istringstream stream(content);

    Mesh mesh;
    auto validation_start = std::chrono::high_resolution_clock::now();

    std::string line;
    size_t line_number = 0;
    size_t triangle_count = 0;
    bool in_facet = false;
    int vertex_count = 0;
    Triangle current_tri;

    mesh.triangles.reserve(params.initial_triangle_capacity);

    while (std::getline(stream, line)) {
        line_number++;
        trim_string(line);

        if (line.empty() || line[0] == '#') {
            continue;
        }

        if (line.find("facet normal") == 0) {
            if (in_facet) {
                add_warning(last_stats_, "Unclosed facet at line " + std::to_string(line_number));
            }

            in_facet = true;
            vertex_count = 0;
            triangle_count++;

        } else if (line.find("vertex") == 0) {
            if (!in_facet) {
                add_warning(last_stats_, "Vertex outside facet at line " + std::to_string(line_number));
                continue;
            }

            if (vertex_count >= 3) {
                add_warning(last_stats_, "Too many vertices in facet at line " + std::to_string(line_number));
                continue;
            }

            // Parse vertex coordinates
            std::istringstream iss(line.substr(6)); // Skip "vertex"
            double x, y, z;
            if (iss >> x >> y >> z) {
                if (vertex_count == 0) current_tri.v1 = Point3D(x, y, z);
                else if (vertex_count == 1) current_tri.v2 = Point3D(x, y, z);
                else if (vertex_count == 2) current_tri.v3 = Point3D(x, y, z);
                vertex_count++;
            } else {
                add_warning(last_stats_, "Invalid vertex format at line " + std::to_string(line_number));
            }

        } else if (line.find("endfacet") == 0) {
            if (!in_facet) {
                add_warning(last_stats_, "endfacet without facet at line " + std::to_string(line_number));
                continue;
            }

            in_facet = false;

            if (vertex_count == 3) {
                // Validate and process triangle
                if (params.validation_level >= StlLoadParameters::ValidationLevel::BASIC) {
                    if (!validate_triangle(current_tri, last_stats_)) {
                        continue;
                    }
                }

                mesh.triangles.push_back(current_tri);
                last_stats_.valid_triangles++;
            } else {
                add_warning(last_stats_, "Incomplete facet with " + std::to_string(vertex_count) +
                           " vertices at line " + std::to_string(line_number));
                last_stats_.degenerate_triangles++;
            }
        }
    }

    last_stats_.total_triangles = triangle_count;

    if (in_facet) {
        add_warning(last_stats_, "Unclosed facet at end of file");
    }

    // Post-processing
    if (params.validation_level >= StlLoadParameters::ValidationLevel::STRICT) {
        post_process_mesh(mesh, params);
    }

    auto validation_end = std::chrono::high_resolution_clock::now();
    last_stats_.validation_time =
        std::chrono::duration<double>(validation_end - validation_start).count();

    finalize_mesh(mesh, "memory buffer", params);
    return {mesh, last_stats_};
}

bool StlLoader::is_binary_stl(const std::string& filename) const {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) return false;

    // Read header + triangle count (84 bytes total)
    char header[80];
    uint32_t triangle_count;

    file.read(header, 80);
    if (file.gcount() != 80) return false;

    file.read(reinterpret_cast<char*>(&triangle_count), 4);
    if (file.gcount() != 4) return false;

    // Calculate expected file size for binary STL
    // Header (80) + Count (4) + Triangles (50 bytes each)
    size_t expected_size = 84 + triangle_count * 50;

    // Get actual file size
    file.seekg(0, std::ios::end);
    size_t actual_size = file.tellg();

    // If sizes match closely, it's binary STL
    return (actual_size >= expected_size - 4 && actual_size <= expected_size + 4);
}

StlLoadStats StlLoader::validate_file(const std::string& filename) const {
    StlLoadStats stats;

    try {
        if (!std::filesystem::exists(filename)) {
            add_error(stats, "File not found: " + filename);
            return stats;
        }

        auto file_size = std::filesystem::file_size(filename);
        stats.input_file_size = file_size;
        stats.file_size_mb = file_size / (1024.0 * 1024.0);

        bool is_binary = is_binary_stl(filename);

        if (is_binary) {
            std::ifstream file(filename, std::ios::binary);
            if (!file.is_open()) {
                add_error(stats, "Cannot open file for validation");
                return stats;
            }

            // Read header
            char header[80];
            file.read(header, 80);

            // Read triangle count
            uint32_t triangle_count;
            file.read(reinterpret_cast<char*>(&triangle_count), 4);

            stats.total_triangles = triangle_count;

            // Validate file size
            size_t expected_size = 84 + triangle_count * 50;
            if (file_size < expected_size - 4 || file_size > expected_size + 4) {
                add_warning(stats, "File size doesn't match triangle count");
            }

            // Sample check: validate a few triangles
            file.seekg(84); // Skip to first triangle
            std::vector<char> triangle_buffer(50);
            int sample_count = std::min(100, static_cast<int>(triangle_count));

            for (int i = 0; i < sample_count; ++i) {
                if (!file.read(triangle_buffer.data(), 50)) {
                    add_warning(stats, "Cannot read triangle " + std::to_string(i));
                    break;
                }

                // Basic validation: check for NaN/inf values
                const float* vertices = reinterpret_cast<const float*>(triangle_buffer.data() + 12);
                bool valid_triangle = true;

                for (int j = 0; j < 9; ++j) {
                    if (!std::isfinite(vertices[j])) {
                        add_warning(stats, "Invalid floating point value in triangle " + std::to_string(i));
                        valid_triangle = false;
                        break;
                    }
                }

                if (valid_triangle) {
                    stats.valid_triangles++;
                }
            }

            // Estimate total valid triangles based on sample
            if (sample_count > 0) {
                double valid_ratio = static_cast<double>(stats.valid_triangles) / sample_count;
                stats.valid_triangles = static_cast<size_t>(triangle_count * valid_ratio);
            }

        } else {
            // ASCII validation
            std::ifstream file(filename);
            std::string line;
            size_t line_number = 0;
            size_t facet_count = 0;
            size_t vertex_count = 0;
            bool in_facet = false;
            int current_vertex_count = 0;

            while (std::getline(file, line)) {
                line_number++;
                trim_string(line);

                if (line.empty() || line[0] == '#') continue;

                if (line.find("facet normal") == 0) {
                    if (in_facet) {
                        add_warning(stats, "Unclosed facet at line " + std::to_string(line_number));
                    }
                    in_facet = true;
                    current_vertex_count = 0;
                    facet_count++;
                } else if (line.find("vertex") == 0) {
                    if (!in_facet) {
                        add_warning(stats, "Vertex outside facet at line " + std::to_string(line_number));
                    } else {
                        current_vertex_count++;
                        vertex_count++;
                    }
                } else if (line.find("endfacet") == 0) {
                    if (!in_facet) {
                        add_warning(stats, "endfacet without facet at line " + std::to_string(line_number));
                    } else {
                        if (current_vertex_count == 3) {
                            stats.valid_triangles++;
                        } else {
                            add_warning(stats, "Facet with " + std::to_string(current_vertex_count) +
                                       " vertices at line " + std::to_string(line_number));
                        }
                        in_facet = false;
                    }
                }
            }

            stats.total_triangles = facet_count;
        }

    } catch (const std::exception& e) {
        add_error(stats, "Exception during validation: " + std::string(e.what()));
    }

    return stats;
}

void StlLoader::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

// Private implementation methods
bool StlLoader::validate_triangle(const Triangle& tri, StlLoadStats& stats) const {
    // Check for degenerate triangles
    if (is_degenerate_triangle(tri)) {
        stats.degenerate_triangles++;
        return false;
    }

    // Check for NaN/inf values
    auto is_valid_float = [](double value) {
        return std::isfinite(value) && !std::isnan(value);
    };

    if (!is_valid_float(tri.v1.x) || !is_valid_float(tri.v1.y) || !is_valid_float(tri.v1.z) ||
        !is_valid_float(tri.v2.x) || !is_valid_float(tri.v2.y) || !is_valid_float(tri.v2.z) ||
        !is_valid_float(tri.v3.x) || !is_valid_float(tri.v3.y) || !is_valid_float(tri.v3.z)) {
        stats.errors.push_back("Triangle with invalid floating point values");
        return false;
    }

    return true;
}

bool StlLoader::fix_triangle_normal(Triangle& tri, StlLoadStats& stats) const {
    if (stl_utils::is_normal_flipped(tri)) {
        stl_utils::fix_normal_orientation(tri);
        stats.fixed_normals++;
        return true;
    }
    return false;
}

bool StlLoader::is_degenerate_triangle(const Triangle& tri, double threshold) const {
    // Check if triangle has zero area
    double area = calculate_triangle_area(tri);
    if (area < threshold) return true;

    // Check if all vertices are the same
    if (tri.v1 == tri.v2 && tri.v2 == tri.v3) return true;

    // Check if vertices are colinear
    Point3D edge1 = tri.v2 - tri.v1;
    Point3D edge2 = tri.v3 - tri.v1;
    Point3D cross = Point3D(
        edge1.y * edge2.z - edge1.z * edge2.y,
        edge1.z * edge2.x - edge1.x * edge2.z,
        edge1.x * edge2.y - edge1.y * edge2.x
    );

    double cross_length = std::sqrt(cross.x * cross.x + cross.y * cross.y + cross.z * cross.z);
    return cross_length < threshold;
}

std::unique_ptr<StlLoader::MappedFile> StlLoader::open_memory_mapped_file(const std::string& filename) {
    auto mapped_file = std::make_unique<MappedFile>();

#ifdef _WIN32
    // Windows implementation
    mapped_file->file_handle = CreateFileA(
        filename.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, nullptr
    );

    if (mapped_file->file_handle == INVALID_HANDLE_VALUE) {
        mapped_file->unmap();
        return nullptr;
    }

    LARGE_INTEGER file_size;
    if (!GetFileSizeEx(mapped_file->file_handle, &file_size)) {
        mapped_file->unmap();
        return nullptr;
    }

    mapped_file->mapped_size = file_size.QuadPart;

    mapped_file->mapping_handle = CreateFileMappingA(
        mapped_file->file_handle, nullptr, PAGE_READONLY, 0, 0, nullptr
    );

    if (mapped_file->mapping_handle == NULL) {
        mapped_file->unmap();
        return nullptr;
    }

    mapped_file->mapped_address = MapViewOfFile(
        mapped_file->mapping_handle, FILE_MAP_READ, 0, 0, 0
    );

    if (mapped_file->mapped_address == nullptr) {
        mapped_file->unmap();
        return nullptr;
    }

#else
    // Unix implementation
    mapped_file->file_descriptor = open(filename.c_str(), O_RDONLY);
    if (mapped_file->file_descriptor == -1) {
        mapped_file->unmap();
        return nullptr;
    }

    struct stat file_stat;
    if (fstat(mapped_file->file_descriptor, &file_stat) == -1) {
        mapped_file->unmap();
        return nullptr;
    }

    mapped_file->mapped_size = file_stat.st_size;

    mapped_file->mapped_address = mmap(
        nullptr, mapped_file->mapped_size, PROT_READ,
        MAP_PRIVATE, mapped_file->file_descriptor, 0
    );

    if (mapped_file->mapped_address == MAP_FAILED) {
        mapped_file->unmap();
        return nullptr;
    }

#endif

    return mapped_file;
}

void StlLoader::close_memory_mapped_file(std::unique_ptr<MappedFile>& mapped_file) {
    if (mapped_file) {
        mapped_file->unmap();
        mapped_file.reset();
    }
}

uint32_t StlLoader::read_uint32_le(const uint8_t* data) const {
    return static_cast<uint32_t>(data[0]) |
           (static_cast<uint32_t>(data[1]) << 8) |
           (static_cast<uint32_t>(data[2]) << 16) |
           (static_cast<uint32_t>(data[3]) << 24);
}

float StlLoader::read_float_le(const uint8_t* data) const {
    uint32_t int_value = read_uint32_le(data);
    float float_value;
    std::memcpy(&float_value, &int_value, sizeof(float_value));
    return float_value;
}

void StlLoader::update_progress(double progress, const std::string& stage) {
    if (progress_callback_) {
        progress_callback_(progress);
    }

    // Log significant progress updates
    if (!stage.empty() && (progress == 0.0 || progress == 1.0 ||
        (static_cast<int>(progress * 100) % 10 == 0))) {
        utils::Logger::instance().debug("Progress: {}% - {}",
            static_cast<int>(progress * 100), stage);
    }
}

void StlLoader::add_error(StlLoadStats& stats, const std::string& error) const {
    if (stats.errors.size() < 10) { // Limit error count
        stats.errors.push_back(error);
    }
    utils::Logger::instance().error("STL Error: {}", error);
}

void StlLoader::add_warning(StlLoadStats& stats, const std::string& warning) const {
    if (stats.warnings.size() < 20) { // Limit warning count
        stats.warnings.push_back(warning);
    }
    utils::Logger::instance().warn("STL Warning: {}", warning);
}

void StlLoader::post_process_mesh(Mesh& mesh, const StlLoadParameters& params) {
    utils::Logger::instance().debug("Post-processing mesh with {} triangles", mesh.triangles.size());

    // Remove degenerate triangles
    if (params.remove_degenerate_triangles) {
        auto new_end = std::remove_if(mesh.triangles.begin(), mesh.triangles.end(),
            [this, &params](const Triangle& tri) {
                if (is_degenerate_triangle(tri, params.vertex_merge_threshold)) {
                    last_stats_.degenerate_triangles++;
                    return true;
                }
                return false;
            });

        size_t removed_count = std::distance(new_end, mesh.triangles.end());
        mesh.triangles.erase(new_end, mesh.triangles.end());
        last_stats_.removed_triangles += removed_count;
    }

    // Fix triangle normals
    if (params.fix_triangle_normals) {
        for (auto& tri : mesh.triangles) {
            fix_triangle_normal(tri, last_stats_);
        }
    }

    // Merge duplicate vertices (simplified implementation)
    if (params.merge_duplicate_vertices && mesh.triangles.size() > 1000) {
        // This is a simplified vertex merging - a full implementation would use a spatial index
        // For now, we'll just update the valid triangle count after potential changes
        last_stats_.valid_triangles = mesh.triangles.size();
    }

    utils::Logger::instance().debug("Post-processing complete: {} triangles remaining",
                                    mesh.triangles.size());
}

void StlLoader::finalize_mesh(Mesh& mesh, const std::string& source, const StlLoadParameters& params) {
    // Calculate mesh bounds
    mesh.calculate_bounds();

    // Final statistics
    last_stats_.output_mesh_size = mesh.triangles.size() * sizeof(Triangle);
    last_stats_.peak_memory_usage = last_stats_.output_mesh_size + last_stats_.input_file_size;

    // Calculate loading time
    auto load_end_time = std::chrono::high_resolution_clock::now();
    last_stats_.loading_time =
        std::chrono::duration<double>(load_end_time - load_start_time_).count();

    // Final progress update
    update_progress(1.0, "Loading complete");

    // Log results
    utils::Logger::instance().info(
        "✅ STL Loading Complete: {} triangles ({} valid) from {} in {:.3f}s",
        last_stats_.total_triangles, last_stats_.valid_triangles,
        source, last_stats_.loading_time
    );

    if (!last_stats_.errors.empty()) {
        utils::Logger::instance().warn("⚠️ Loading completed with {} errors",
                                      last_stats_.errors.size());
    }

    if (!last_stats_.warnings.empty()) {
        utils::Logger::instance().info("ℹ️ Loading completed with {} warnings",
                                      last_stats_.warnings.size());
    }
}

double StlLoader::calculate_triangle_area(const Triangle& tri) const {
    Point3D edge1 = tri.v2 - tri.v1;
    Point3D edge2 = tri.v3 - tri.v1;
    Point3D cross = Point3D(
        edge1.y * edge2.z - edge1.z * edge2.y,
        edge1.z * edge2.x - edge1.x * edge2.z,
        edge1.x * edge2.y - edge1.y * edge2.x
    );
    return 0.5 * std::sqrt(cross.x * cross.x + cross.y * cross.y + cross.z * cross.z);
}

void StlLoader::trim_string(std::string& str) const {
    // Trim leading whitespace
    str.erase(str.begin(), std::find_if(str.begin(), str.end(),
        [](int ch) { return !std::isspace(ch); }));

    // Trim trailing whitespace
    str.erase(std::find_if(str.rbegin(), str.rend(),
        [](int ch) { return !std::isspace(ch); }).base(), str.end());
}

// STL Exporter implementation
bool StlExporter::export_stl(const Mesh& mesh, const std::string& filename, bool binary_format) {
    return export_stl_with_header(mesh, filename, generate_default_header(), binary_format);
}

bool StlExporter::export_stl_with_header(const Mesh& mesh, const std::string& filename,
                                        const std::string& header, bool binary_format) {
    try {
        auto stats = validate_for_export(mesh);
        if (!stats.errors.empty()) {
            utils::Logger::instance().error("Mesh validation failed for export: {}",
                                           stats.errors[0]);
            return false;
        }

        if (binary_format) {
            return export_binary_stl(mesh, filename, header);
        } else {
            return export_ascii_stl(mesh, filename, header);
        }

    } catch (const std::exception& e) {
        utils::Logger::instance().error("STL export failed: {}", e.what());
        return false;
    }
}

bool StlExporter::export_binary_stl(const Mesh& mesh, const std::string& filename,
                                    const std::string& header) {
    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        utils::Logger::instance().error("Cannot create binary STL file: {}", filename);
        return false;
    }

    // Write header (80 bytes)
    char header_buffer[80] = {0};
    std::strncpy(header_buffer, header.c_str(), std::min(header.size(), size_t(79)));
    file.write(header_buffer, 80);

    // Write triangle count
    uint32_t triangle_count = static_cast<uint32_t>(mesh.triangles.size());
    file.write(reinterpret_cast<const char*>(&triangle_count), 4);

    // Write triangles
    for (const auto& tri : mesh.triangles) {
        // Calculate and write normal
        Point3D normal = stl_utils::calculate_triangle_normal(tri);
        float normal_floats[3] = {static_cast<float>(normal.x),
                                 static_cast<float>(normal.y),
                                 static_cast<float>(normal.z)};
        file.write(reinterpret_cast<const char*>(normal_floats), 12);

        // Write vertices
        float vertices[9] = {
            static_cast<float>(tri.v1.x), static_cast<float>(tri.v1.y), static_cast<float>(tri.v1.z),
            static_cast<float>(tri.v2.x), static_cast<float>(tri.v2.y), static_cast<float>(tri.v2.z),
            static_cast<float>(tri.v3.x), static_cast<float>(tri.v3.y), static_cast<float>(tri.v3.z)
        };
        file.write(reinterpret_cast<const char*>(vertices), 36);

        // Write attribute count (2 bytes)
        uint16_t attribute_count = 0;
        file.write(reinterpret_cast<const char*>(&attribute_count), 2);
    }

    utils::Logger::instance().info("✅ Exported binary STL: {} triangles to {}",
                                  triangle_count, filename);
    return true;
}

bool StlExporter::export_ascii_stl(const Mesh& mesh, const std::string& filename,
                                   const std::string& header) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        utils::Logger::instance().error("Cannot create ASCII STL file: {}", filename);
        return false;
    }

    // Write header
    file << "solid " << header << "\n";

    // Write triangles
    for (const auto& tri : mesh.triangles) {
        // Calculate normal
        Point3D normal = stl_utils::calculate_triangle_normal(tri);

        file << "  facet normal " << std::fixed << std::setprecision(6)
             << normal.x << " " << normal.y << " " << normal.z << "\n";
        file << "    outer loop\n";
        file << "      vertex " << tri.v1.x << " " << tri.v1.y << " " << tri.v1.z << "\n";
        file << "      vertex " << tri.v2.x << " " << tri.v2.y << " " << tri.v2.z << "\n";
        file << "      vertex " << tri.v3.x << " " << tri.v3.y << " " << tri.v3.z << "\n";
        file << "    endloop\n";
        file << "  endfacet\n";
    }

    file << "endsolid " << header << "\n";

    utils::Logger::instance().info("✅ Exported ASCII STL: {} triangles to {}",
                                  mesh.triangles.size(), filename);
    return true;
}

StlLoadStats StlExporter::validate_for_export(const Mesh& mesh) {
    StlLoadStats stats;
    stats.total_triangles = mesh.triangles.size();

    for (const auto& tri : mesh.triangles) {
        // Check for degenerate triangles
        Point3D edge1 = tri.v2 - tri.v1;
        Point3D edge2 = tri.v3 - tri.v1;
        Point3D cross = Point3D(
            edge1.y * edge2.z - edge1.z * edge2.y,
            edge1.z * edge2.x - edge1.x * edge2.z,
            edge1.x * edge2.y - edge1.y * edge2.x
        );

        double area = 0.5 * std::sqrt(cross.x * cross.x + cross.y * cross.y + cross.z * cross.z);
        if (area < 1e-9) {
            stats.degenerate_triangles++;
            stats.warnings.push_back("Degenerate triangle found");
        } else {
            stats.valid_triangles++;
        }

        // Check for invalid floating point values
        auto is_valid_float = [](double value) {
            return std::isfinite(value) && !std::isnan(value);
        };

        if (!is_valid_float(tri.v1.x) || !is_valid_float(tri.v1.y) || !is_valid_float(tri.v1.z) ||
            !is_valid_float(tri.v2.x) || !is_valid_float(tri.v2.y) || !is_valid_float(tri.v2.z) ||
            !is_valid_float(tri.v3.x) || !is_valid_float(tri.v3.y) || !is_valid_float(tri.v3.z)) {
            stats.errors.push_back("Triangle with invalid floating point values");
        }
    }

    return stats;
}

std::string StlExporter::generate_default_header() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << "Generated by TurboSnail v1.0.0 on " << std::ctime(&time_t);
    std::string header = ss.str();
    // Remove newline from ctime output
    if (!header.empty() && header.back() == '\n') {
        header.pop_back();
    }
    return header;
}

// STL utility functions implementation
namespace stl_utils {

Point3D calculate_triangle_normal(const Triangle& tri) {
    Point3D edge1 = tri.v2 - tri.v1;
    Point3D edge2 = tri.v3 - tri.v1;

    Point3D normal(
        edge1.y * edge2.z - edge1.z * edge2.y,
        edge1.z * edge2.x - edge1.x * edge2.z,
        edge1.x * edge2.y - edge1.y * edge2.x
    );

    // Normalize
    double length = std::sqrt(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
    if (length > 1e-9) {
        normal.x /= length;
        normal.y /= length;
        normal.z /= length;
    }

    return normal;
}

bool is_normal_flipped(const Triangle& tri) {
    Point3D normal = calculate_triangle_normal(tri);
    // Simple heuristic: if normal points strongly downward, it might be flipped
    return normal.z < -0.7; // Threshold for "strongly downward"
}

bool fix_normal_orientation(Triangle& tri) {
    if (is_normal_flipped(tri)) {
        std::swap(tri.v2, tri.v3); // Swap two vertices to flip normal
        return true;
    }
    return false;
}

StlLoadStats calculate_mesh_stats(const Mesh& mesh) {
    StlLoadStats stats;
    stats.total_triangles = mesh.triangles.size();
    stats.valid_triangles = mesh.triangles.size();

    Point3D min_point = mesh.bounds.min_point;
    Point3D max_point = mesh.bounds.max_point;

    for (const auto& tri : mesh.triangles) {
        // Check for degenerate triangles
        Point3D edge1 = tri.v2 - tri.v1;
        Point3D edge2 = tri.v3 - tri.v1;
        Point3D cross = Point3D(
            edge1.y * edge2.z - edge1.z * edge2.y,
            edge1.z * edge2.x - edge1.x * edge2.z,
            edge1.x * edge2.y - edge1.y * edge2.x
        );

        double area = 0.5 * std::sqrt(cross.x * cross.x + cross.y * cross.y + cross.z * cross.z);
        if (area < 1e-9) {
            stats.degenerate_triangles++;
            stats.valid_triangles--;
        }

        // Check for flipped normals
        if (is_normal_flipped(tri)) {
            stats.flipped_normals++;
        }

        // Update bounds if not already calculated
        min_point.x = std::min(min_point.x, std::min(tri.v1.x, std::min(tri.v2.x, tri.v3.x)));
        min_point.y = std::min(min_point.y, std::min(tri.v1.y, std::min(tri.v2.y, tri.v3.y)));
        min_point.z = std::min(min_point.z, std::min(tri.v1.z, std::min(tri.v2.z, tri.v3.z)));
        max_point.x = std::max(max_point.x, std::max(tri.v1.x, std::max(tri.v2.x, tri.v3.x)));
        max_point.y = std::max(max_point.y, std::max(tri.v1.y, std::max(tri.v2.y, tri.v3.y)));
        max_point.z = std::max(max_point.z, std::max(tri.v1.z, std::max(tri.v2.z, tri.v3.z)));
    }

    // Calculate mesh size
    stats.min_bounds = min_point;
    stats.max_bounds = max_point;
    stats.output_mesh_size = mesh.triangles.size() * sizeof(Triangle);

    return stats;
}

size_t estimate_export_size(const Mesh& mesh, bool binary_format) {
    if (binary_format) {
        return 84 + mesh.triangles.size() * 50; // Header + triangles
    } else {
        // ASCII format is variable, estimate based on average triangle size
        return mesh.triangles.size() * 200; // Rough estimate
    }
}

bool is_stl_file(const std::string& filename) {
    std::string ext = std::filesystem::path(filename).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    return ext == ".stl";
}

} // namespace stl_utils

} // namespace io
} // namespace turbo_snail