/**
 * @file test_helpers.cpp
 * @brief Test helpers and utilities for TurboSnail testing framework
 */

#include "test_helpers.hpp"
#include <fstream>
#include <sstream>
#include <random>
#include <chrono>
#include <filesystem>

namespace turbo_snail {
namespace testing {

// TestResult implementation
TestResult::TestResult()
    : status(TestStatus::PASSED)
    , execution_time_ms(0)
    , file_loads_successfully(false)
    , generates_valid_gcode(false)
    , meets_performance_target(false)
    , gpu_acceleration_used(false)
    , gcode_lines(0)
    , timestamp(std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count()) {
}

TestResult TestResult::pass(const std::string& test_name, double execution_time_ms) {
    TestResult result;
    result.test_name = test_name;
    result.status = TestStatus::PASSED;
    result.execution_time_ms = execution_time_ms;
    result.error_message = "";
    return result;
}

TestResult TestResult::fail(const std::string& test_name, const std::string& error_message, double execution_time_ms) {
    TestResult result;
    result.test_name = test_name;
    result.status = TestStatus::FAILED;
    result.execution_time_ms = execution_time_ms;
    result.error_message = error_message;
    return result;
}

TestResult TestResult::skip(const std::string& test_name, const std::string& reason) {
    TestResult result;
    result.test_name = test_name;
    result.status = TestStatus::SKIPPED;
    result.execution_time_ms = 0;
    result.error_message = reason;
    return result;
}

// TestTimer implementation
TestTimer::TestTimer() : start_time_(std::chrono::high_resolution_clock::now()) {
}

TestTimer::~TestTimer() {
    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration<double, std::milli>(end_time - start_time_).count();
    std::cout << "Test completed in " << std::fixed << std::setprecision(1) << duration << "ms\n";
}

double TestTimer::elapsed_ms() const {
    auto current_time = std::chrono::high_resolution_clock::now();
    return std::chrono::duration<double, std::milli>(current_time - start_time_).count();
}

// TemporaryDirectory implementation
TemporaryDirectory::TemporaryDirectory(const std::string& prefix) {
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()).count();

    path_ = "temp_" + prefix + "_" + std::to_string(timestamp);
    std::filesystem::create_directories(path_);
}

TemporaryDirectory::~TemporaryDirectory() {
    try {
        if (std::filesystem::exists(path_)) {
            std::filesystem::remove_all(path_);
        }
    } catch (const std::exception& e) {
        std::cerr << "Warning: Could not remove temporary directory " << path_
                  << ": " << e.what() << "\n";
    }
}

const std::string& TemporaryDirectory::path() const {
    return path_;
}

std::string TemporaryDirectory::create_file(const std::string& filename, const std::string& content) {
    std::filesystem::path file_path = std::filesystem::path(path_) / filename;
    std::ofstream file(file_path);
    file << content;
    file.close();
    return file_path.string();
}

std::string TemporaryDirectory::get_path(const std::string& filename) const {
    return (std::filesystem::path(path_) / filename).string();
}

bool TemporaryDirectory::exists(const std::string& filename) const {
    return std::filesystem::exists(get_path(filename));
}

// Test file generation utilities
std::string create_simple_cube_stl(const std::string& filename, double size) {
    std::ofstream file(filename, std::ios::binary);

    // Write STL header
    char header[80] = "Simple Cube STL File - TurboSnail Test";
    file.write(header, 80);

    // Write triangle count (12 triangles for a cube)
    uint32_t triangle_count = 12;
    file.write(reinterpret_cast<const char*>(&triangle_count), sizeof(triangle_count));

    // Define cube vertices
    double s = size / 2.0;
    std::vector<std::array<double, 3>> vertices = {
        {-s, -s, -s}, {s, -s, -s}, {s, s, -s}, {-s, s, -s},  // bottom
        {-s, -s, s}, {s, -s, s}, {s, s, s}, {-s, s, s}       // top
    };

    // Define triangles (12 faces of the cube)
    std::vector<std::array<int, 3>> triangles = {
        {0, 1, 2}, {0, 2, 3},  // bottom
        {4, 7, 6}, {4, 6, 5},  // top
        {0, 4, 5}, {0, 5, 1},  // front
        {2, 6, 7}, {2, 7, 3},  // back
        {0, 3, 7}, {0, 7, 4},  // left
        {1, 5, 6}, {1, 6, 2}   // right
    };

    // Write triangles
    for (const auto& tri : triangles) {
        // Calculate normal
        auto v1 = vertices[tri[1]];
        auto v2 = vertices[tri[2]];
        auto v0 = vertices[tri[0]];

        std::array<double, 3> normal = {
            (v1[1] - v0[1]) * (v2[2] - v0[2]) - (v1[2] - v0[2]) * (v2[1] - v0[1]),
            (v1[2] - v0[2]) * (v2[0] - v0[0]) - (v1[0] - v0[0]) * (v2[2] - v0[2]),
            (v1[0] - v0[0]) * (v2[1] - v0[1]) - (v1[1] - v0[1]) * (v2[0] - v0[0])
        };

        // Normalize normal
        double length = std::sqrt(normal[0]*normal[0] + normal[1]*normal[1] + normal[2]*normal[2]);
        if (length > 0) {
            normal[0] /= length;
            normal[1] /= length;
            normal[2] /= length;
        }

        // Write normal
        float normal_f[3] = {static_cast<float>(normal[0]), static_cast<float>(normal[1]), static_cast<float>(normal[2])};
        file.write(reinterpret_cast<const char*>(normal_f), sizeof(normal_f));

        // Write vertices
        for (int vertex_idx : tri) {
            float vertex_f[3] = {
                static_cast<float>(vertices[vertex_idx][0]),
                static_cast<float>(vertices[vertex_idx][1]),
                static_cast<float>(vertices[vertex_idx][2])
            };
            file.write(reinterpret_cast<const char*>(vertex_f), sizeof(vertex_f));
        }

        // Write attribute byte count
        uint16_t attribute_count = 0;
        file.write(reinterpret_cast<const char*>(&attribute_count), sizeof(attribute_count));
    }

    file.close();
    return filename;
}

std::string create_simple_obj(const std::string& filename, double size) {
    std::ofstream file(filename);

    file << "# Simple OBJ cube - TurboSnail Test\n";
    file << "# Generated for testing purposes\n\n";

    double s = size / 2.0;

    // Write vertices
    file << "# Vertices\n";
    std::vector<std::array<double, 3>> vertices = {
        {-s, -s, -s}, {s, -s, -s}, {s, s, -s}, {-s, s, -s},  // bottom
        {-s, -s, s}, {s, -s, s}, {s, s, s}, {-s, s, s}       // top
    };

    for (const auto& v : vertices) {
        file << "v " << v[0] << " " << v[1] << " " << v[2] << "\n";
    }

    file << "\n# Faces\n";
    // Define triangles (12 faces of the cube)
    std::vector<std::array<int, 3>> triangles = {
        {1, 2, 3}, {1, 3, 4},   // bottom (OBJ is 1-indexed)
        {5, 8, 7}, {5, 7, 6},   // top
        {1, 5, 6}, {1, 6, 2},   // front
        {3, 7, 8}, {3, 8, 4},   // back
        {1, 4, 8}, {1, 8, 5},   // left
        {2, 6, 7}, {2, 7, 3}    // right
    };

    for (const auto& tri : triangles) {
        file << "f " << tri[0] << " " << tri[1] << " " << tri[2] << "\n";
    }

    file.close();
    return filename;
}

std::string create_test_gcode(const std::string& filename, int num_lines) {
    std::ofstream file(filename);

    file << "; TurboSnail Test G-code\n";
    file << "; Generated for testing purposes\n";
    file << "; Lines: " << num_lines << "\n\n";

    file << "G21 ; Set units to millimeters\n";
    file << "G90 ; Absolute positioning\n";
    file << "M82 ; Absolute extrusion\n\n";

    file << "G28 ; Home all axes\n";
    file << "G1 Z5 F3000 ; Lift nozzle\n\n";

    // Write test movement commands
    for (int i = 0; i < num_lines - 10; ++i) {
        double x = (i % 100) * 0.1;
        double y = ((i / 100) % 100) * 0.1;
        double z = 0.2;

        if (i % 50 == 0) {
            file << "G1 Z" << z << " F3000 ; Layer change\n";
        } else {
            file << "G1 X" << x << " Y" << y << " E" << (i * 0.01) << " F1500 ; Move and extrude\n";
        }
    }

    file << "\n; End of test G-code\n";
    file << "G1 Z5 F3000 ; Lift nozzle\n";
    file << "G28 X0 Y0 ; Home X and Y\n";
    file << "M104 S0 ; Turn off extruder\n";
    file << "M140 S0 ; Turn off bed\n";
    file << "M84 ; Disable steppers\n";

    file.close();
    return filename;
}

// Random test data generation
double random_double(double min, double max) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_real_distribution<double> dist(0.0, 1.0);

    return min + dist(gen) * (max - min);
}

int random_int(int min, int max) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_int_distribution<int> dist(min, max);

    return dist(gen);
}

std::vector<double> generate_random_vector(size_t size, double min, double max) {
    std::vector<double> result(size);
    for (size_t i = 0; i < size; ++i) {
        result[i] = random_double(min, max);
    }
    return result;
}

std::string generate_random_string(size_t length) {
    static const char charset[] =
        "abcdefghijklmnopqrstuvwxyz"
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "0123456789";

    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_int_distribution<int> dist(0, sizeof(charset) - 2);

    std::string result;
    result.reserve(length);

    for (size_t i = 0; i < length; ++i) {
        result += charset[dist(gen)];
    }

    return result;
}

// Test validation utilities
bool files_exist(const std::vector<std::string>& filenames) {
    for (const auto& filename : filenames) {
        if (!std::filesystem::exists(filename)) {
            return false;
        }
    }
    return true;
}

uint64_t get_file_size(const std::string& filename) {
    try {
        return std::filesystem::file_size(filename);
    } catch (const std::filesystem::filesystem_error&) {
        return 0;
    }
}

bool compare_files(const std::string& file1, const std::string& file2) {
    std::ifstream f1(file1, std::ifstream::binary | std::ifstream::ate);
    std::ifstream f2(file2, std::ifstream::binary | std::ifstream::ate);

    if (f1.fail() || f2.fail()) {
        return false;
    }

    if (f1.tellg() != f2.tellg()) {
        return false;
    }

    f1.seekg(0, std::ifstream::beg);
    f2.seekg(0, std::ifstream::beg);

    return std::equal(std::istreambuf_iterator<char>(f1.rdbuf()),
                      std::istreambuf_iterator<char>(),
                      std::istreambuf_iterator<char>(f2.rdbuf()));
}

std::vector<std::string> read_file_lines(const std::string& filename) {
    std::vector<std::string> lines;
    std::ifstream file(filename);
    std::string line;

    while (std::getline(file, line)) {
        lines.push_back(line);
    }

    return lines;
}

int count_file_lines(const std::string& filename) {
    return static_cast<int>(read_file_lines(filename).size());
}

bool file_contains(const std::string& filename, const std::string& substring) {
    std::ifstream file(filename);
    std::string line;

    while (std::getline(file, line)) {
        if (line.find(substring) != std::string::npos) {
            return true;
        }
    }

    return false;
}

bool is_valid_gcode_file(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        return false;
    }

    std::string line;
    bool has_movement = false;
    bool has_extrusion = false;
    bool has_temperature = false;

    while (std::getline(file, line)) {
        // Trim whitespace
        line.erase(0, line.find_first_not_of(" \t\r\n"));
        line.erase(line.find_last_not_of(" \t\r\n") + 1);

        if (line.empty() || line[0] == ';') {
            continue;
        }

        // Check for G-code commands
        if (line.rfind("G0", 0) == 0 || line.rfind("G1", 0) == 0) {
            has_movement = true;
            if (line.find('E') != std::string::npos) {
                has_extrusion = true;
            }
        }

        // Check for temperature commands
        if (line.rfind("M104", 0) == 0 || line.rfind("M109", 0) == 0 ||
            line.rfind("M140", 0) == 0 || line.rfind("M190", 0) == 0) {
            has_temperature = true;
        }
    }

    return has_movement; // Basic validation - must have movement commands
}

// Test environment utilities
void ensure_test_directory(const std::string& path) {
    std::filesystem::create_directories(path);
}

void cleanup_test_files(const std::vector<std::string>& patterns) {
    for (const auto& pattern : patterns) {
        try {
            for (const auto& entry : std::filesystem::directory_iterator(".")) {
                if (entry.path().filename().string().find(pattern) != std::string::npos) {
                    std::filesystem::remove(entry.path());
                }
            }
        } catch (const std::exception& e) {
            std::cerr << "Warning: Could not clean up pattern " << pattern
                      << ": " << e.what() << "\n";
        }
    }
}

std::string get_test_data_path(const std::string& filename) {
    return "tests/fixtures/" + filename;
}

bool test_data_exists(const std::string& filename) {
    return std::filesystem::exists(get_test_data_path(filename));
}

// Performance measurement utilities
void measure_execution_time(const std::function<void()>& func, const std::string& name) {
    auto start = std::chrono::high_resolution_clock::now();
    func();
    auto end = std::chrono::high_resolution_clock::now();

    auto duration = std::chrono::duration<double, std::milli>(end - start).count();
    std::cout << name << " took " << std::fixed << std::setprecision(2) << duration << "ms\n";
}

bool meets_performance_requirement(double actual_time, double max_time, const std::string& test_name) {
    if (actual_time <= max_time) {
        return true;
    }

    std::cout << "PERFORMANCE WARNING: " << test_name
              << " exceeded time limit: " << actual_time << "ms > " << max_time << "ms\n";
    return false;
}

} // namespace testing
} // namespace turbo_snail