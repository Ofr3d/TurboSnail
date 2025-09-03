#ifndef MAKO_FILE_CORRUPTION_HANDLER_HPP
#define MAKO_FILE_CORRUPTION_HANDLER_HPP

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>

namespace mako::core::system {

/**
 * @brief Production-grade file corruption detection and repair system
 * 
 * Handles:
 * - STL file corruption (binary and ASCII)
 * - OBJ file format violations
 * - 3MF archive corruption
 * - Mesh topology errors
 * - Memory corruption detection
 * - Automatic repair attempts
 * - Graceful degradation with user feedback
 */
class FileCorruptionHandler {
public:
    enum class FileFormat {
        STL_ASCII,
        STL_BINARY,
        OBJ,
        PLY,
        THREE_MF,
        AMF,
        UNKNOWN
    };

    enum class CorruptionSeverity {
        MINOR,      // Can be automatically repaired
        MODERATE,   // Requires user confirmation for repair
        SEVERE,     // May result in data loss during repair
        FATAL       // File cannot be salvaged
    };

    struct CorruptionIssue {
        std::string issue_id;
        std::string description;
        CorruptionSeverity severity;
        size_t affected_triangles = 0;
        size_t affected_vertices = 0;
        std::string suggested_fix;
        bool auto_repairable = false;
        std::vector<std::string> repair_options;
    };

    struct RepairResult {
        bool repair_successful = false;
        std::string repair_method_used;
        std::vector<CorruptionIssue> issues_found;
        std::vector<CorruptionIssue> issues_repaired;
        std::vector<CorruptionIssue> issues_remaining;
        
        // Statistics
        size_t original_triangle_count = 0;
        size_t repaired_triangle_count = 0;
        size_t vertices_merged = 0;
        size_t degenerate_triangles_removed = 0;
        size_t duplicate_triangles_removed = 0;
        
        // Quality metrics
        double mesh_watertightness_score = 0.0; // 0.0-1.0
        bool is_manifold = false;
        bool has_self_intersections = false;
        double volume_preservation_ratio = 1.0;
        
        std::vector<std::string> warnings;
        std::vector<std::string> repair_log;
    };

    struct ValidationResult {
        bool is_valid = false;
        FileFormat detected_format = FileFormat::UNKNOWN;
        std::vector<CorruptionIssue> issues;
        size_t file_size_bytes = 0;
        size_t triangle_count = 0;
        size_t vertex_count = 0;
        bool is_binary_format = false;
        std::string format_version;
        std::unordered_map<std::string, std::string> metadata;
    };

    static FileCorruptionHandler& instance();

    // Core validation and repair
    ValidationResult validate_file(const std::string& file_path);
    RepairResult attempt_repair(const std::string& file_path, const std::string& output_path = "");
    bool quick_integrity_check(const std::string& file_path);

    // Format-specific validation
    ValidationResult validate_stl_file(const std::string& file_path);
    ValidationResult validate_obj_file(const std::string& file_path);
    ValidationResult validate_3mf_file(const std::string& file_path);
    ValidationResult validate_ply_file(const std::string& file_path);

    // Format-specific repair
    RepairResult repair_stl_file(const std::string& file_path, const std::string& output_path);
    RepairResult repair_obj_file(const std::string& file_path, const std::string& output_path);
    RepairResult repair_mesh_topology(const std::string& file_path, const std::string& output_path);

    // Mesh topology repair algorithms
    struct TopologyRepairOptions {
        bool merge_duplicate_vertices = true;
        bool remove_degenerate_triangles = true;
        bool remove_duplicate_triangles = true;
        bool fix_triangle_orientation = true;
        bool fill_small_holes = true;
        bool remove_isolated_components = false;
        
        double vertex_merge_threshold = 1e-6;
        double degenerate_triangle_threshold = 1e-9;
        size_t max_hole_edge_count = 10;
        double min_component_volume_ratio = 0.001;
    };

    RepairResult repair_mesh_topology(
        const std::vector<float>& vertices, 
        const std::vector<uint32_t>& indices,
        const TopologyRepairOptions& options = {}
    );

    // Memory corruption detection
    struct MemoryCorruptionCheck {
        bool has_corruption = false;
        std::vector<std::string> corruption_patterns;
        size_t corrupted_bytes = 0;
        std::string suspected_cause;
    };

    MemoryCorruptionCheck check_memory_corruption(const void* data, size_t size);
    bool validate_mesh_data_integrity(const std::vector<float>& vertices, const std::vector<uint32_t>& indices);

    // Format auto-detection
    FileFormat detect_file_format(const std::string& file_path);
    FileFormat detect_format_from_header(const std::vector<uint8_t>& header);
    bool is_binary_stl(const std::string& file_path);

    // Recovery strategies
    struct RecoveryStrategy {
        std::string name;
        std::string description;
        std::function<RepairResult(const std::string&, const std::string&)> repair_function;
        int priority; // Lower = higher priority
        CorruptionSeverity max_severity; // Maximum severity this strategy can handle
    };

    void register_recovery_strategy(const std::string& format, const RecoveryStrategy& strategy);
    std::vector<RecoveryStrategy> get_available_strategies(FileFormat format, CorruptionSeverity severity) const;

    // File backup and versioning
    std::string create_backup(const std::string& file_path);
    bool restore_from_backup(const std::string& original_path, const std::string& backup_path);
    void cleanup_backups(const std::string& base_path, int keep_count = 5);

    // Progressive repair modes
    enum class RepairMode {
        CONSERVATIVE,  // Minimal changes, preserve as much original data as possible
        BALANCED,      // Balance between repair quality and data preservation
        AGGRESSIVE     // Maximum repair quality, may discard more data
    };

    RepairResult repair_with_mode(const std::string& file_path, RepairMode mode, const std::string& output_path = "");
    void set_default_repair_mode(RepairMode mode);

    // Batch processing
    struct BatchRepairResult {
        std::vector<std::pair<std::string, RepairResult>> results;
        size_t files_processed = 0;
        size_t files_repaired_successfully = 0;
        size_t files_with_warnings = 0;
        size_t files_failed = 0;
        std::chrono::milliseconds total_processing_time{0};
    };

    BatchRepairResult repair_batch(const std::vector<std::string>& file_paths, const std::string& output_directory = "");
    BatchRepairResult validate_batch(const std::vector<std::string>& file_paths);

    // Configuration and settings
    void set_repair_timeout_seconds(int timeout);
    void set_max_file_size_mb(size_t max_size);
    void enable_automatic_backup(bool enabled);
    void set_vertex_precision_digits(int digits);
    void set_repair_log_level(int level); // 0=errors only, 1=warnings, 2=info, 3=debug

    // Reporting and diagnostics
    std::string generate_corruption_report(const ValidationResult& validation) const;
    std::string generate_repair_report(const RepairResult& repair) const;
    void export_detailed_log(const std::string& file_path) const;
    
    // Statistics
    struct GlobalStats {
        size_t total_files_processed = 0;
        size_t total_files_repaired = 0;
        size_t total_triangles_processed = 0;
        size_t total_triangles_repaired = 0;
        std::chrono::milliseconds total_processing_time{0};
        std::unordered_map<std::string, size_t> issue_type_counts;
    };

    GlobalStats get_global_statistics() const;
    void reset_statistics();

private:
    FileCorruptionHandler() = default;
    ~FileCorruptionHandler() = default;
    FileCorruptionHandler(const FileCorruptionHandler&) = delete;
    FileCorruptionHandler& operator=(const FileCorruptionHandler&) = delete;

    // Internal repair algorithms
    RepairResult repair_stl_ascii_corruption(const std::string& file_path, const std::string& output_path);
    RepairResult repair_stl_binary_corruption(const std::string& file_path, const std::string& output_path);
    RepairResult repair_obj_format_issues(const std::string& file_path, const std::string& output_path);
    
    // Mesh repair utilities
    std::vector<float> merge_duplicate_vertices(const std::vector<float>& vertices, double threshold, std::vector<uint32_t>& index_mapping);
    std::vector<uint32_t> remove_degenerate_triangles(const std::vector<uint32_t>& indices, const std::vector<float>& vertices);
    std::vector<uint32_t> fix_triangle_winding_order(const std::vector<uint32_t>& indices, const std::vector<float>& vertices);
    
    // File I/O utilities
    std::vector<uint8_t> read_file_header(const std::string& file_path, size_t bytes = 1024);
    bool write_repaired_file(const std::string& output_path, const std::vector<float>& vertices, const std::vector<uint32_t>& indices, FileFormat format);
    
    // Validation helpers
    bool validate_stl_header(const std::vector<uint8_t>& header);
    bool validate_triangle_data(const std::vector<float>& vertices, const std::vector<uint32_t>& indices);
    
    // Internal state
    std::unordered_map<std::string, std::vector<RecoveryStrategy>> recovery_strategies_;
    RepairMode default_repair_mode_ = RepairMode::BALANCED;
    int repair_timeout_seconds_ = 300; // 5 minutes default
    size_t max_file_size_mb_ = 1024; // 1GB default
    bool automatic_backup_enabled_ = true;
    int vertex_precision_digits_ = 6;
    int repair_log_level_ = 1;
    
    GlobalStats global_stats_;
    std::vector<std::string> repair_log_;
};

} // namespace mako::core::system

#endif // MAKO_FILE_CORRUPTION_HANDLER_HPP