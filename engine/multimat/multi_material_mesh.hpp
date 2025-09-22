#pragma once

#include <vector>
#include <string>
#include <map>
#include <memory>
#include <unordered_map>
#include "../types.hpp"
#include "material_profile.hpp"

namespace turbo_snail {
namespace multimat {

// Material assignment types
enum class MaterialAssignmentType {
    PER_OBJECT,     // Single material per object
    PER_FACE,       // Different materials per face
    PER_LAYER,      // Different materials per layer
    GRADIENT,       // Smooth material transitions
    MIXED,          // Complex mixed material assignments
    PAINTED         // User-painted material regions
};

// Tool/extruder identification
struct ToolIdentifier {
    int tool_index;                      // T0, T1, T2, etc.
    std::string material_name;           // Material assigned to this tool
    std::string material_type;           // PLA, ABS, PETG, etc.
    double nozzle_diameter;             // Tool-specific nozzle size
    double max_temperature;              // Tool-specific max temp
    bool is_active;                      // Tool is available for use

    // Filament tracking
    double filament_remaining;           // Remaining filament in mm
    double filament_diameter;            // Filament diameter
    std::string color_hex;               // Material color for visualization
    bool requires_purge;                 // Tool requires purging after change
};

// Material assignment for a mesh element
struct MaterialAssignment {
    int material_id;                     // Material identifier
    std::string material_name;           // Material name
    ToolIdentifier* assigned_tool;       // Tool assigned to this material
    double blend_ratio;                  // For gradient/mixed materials (0.0-1.0)
    MaterialAssignmentType assignment_type; // Type of assignment

    // For gradient materials
    struct GradientInfo {
        int target_material_id;          // Target material for gradient
        double transition_distance;      // Distance over which transition occurs
        geometry::Point3D transition_center; // Center point for radial gradients
    };

    std::unique_ptr<GradientInfo> gradient_info;

    // Validation and metadata
    bool is_valid;                       // Assignment is valid
    std::string validation_error;        // Error message if invalid
    double priority;                     // Priority for conflict resolution
};

// Multi-material mesh representation
struct MultiMaterialMesh {
    std::vector<Triangle> triangles;             // Original mesh triangles
    BoundingBox bounds;

    // Material assignments (different mapping strategies)
    std::vector<MaterialAssignment> face_materials;    // Per-face material assignments
    std::unordered_map<int, MaterialAssignment> object_materials; // Per-object assignments
    std::map<int, std::vector<MaterialAssignment>> layer_materials; // Per-layer assignments

    // Tool assignments
    std::vector<ToolIdentifier> available_tools;        // Tools configured for this print
    std::map<int, ToolIdentifier*> material_to_tool_map; // Maps material IDs to tools

    // Metadata
    bool is_multi_material;                  // True if multiple materials are used
    int total_materials;                     // Count of different materials
    std::vector<std::string> material_names; // List of material names used

    // Validation
    bool validate() const;
    std::vector<std::string> get_validation_errors() const;

    // Utility methods
    std::vector<MaterialAssignment> get_materials_for_face(int face_index) const;
    ToolIdentifier* get_tool_for_material(int material_id) const;
    std::vector<int> get_material_ids_for_layer(int layer_index) const;
};

// Material palette and spool management
struct MaterialSpool {
    std::string spool_id;                   // Unique spool identifier
    std::string material_name;               // Material profile name
    std::string material_type;               // PLA, ABS, PETG, etc.
    std::string manufacturer;                // Manufacturer name
    std::string color_hex;                   // Color representation

    // Physical properties
    double filament_diameter;                // mm
    double filament_length;                  // mm (total length)
    double filament_weight;                 // grams
    double remaining_length;                 // mm (remaining on spool)
    double remaining_weight;                 // grams (remaining on spool)
    double moisture_level;                  // 0.0-1.0 (0 = dry, 1 = saturated)

    // Usage tracking
    bool is_in_use;                         // Currently loaded in printer
    int tool_index;                         // Tool slot (0-3 for AMS, etc.)
    std::string location;                    // AMS slot, external, etc.
    double last_used_temperature;            // Last printing temperature

    // Quality and age
    std::string purchase_date;              // When spool was purchased
    std::string first_used_date;            // When first used
    int print_hours;                        // Hours printed with this spool
    bool requires_drying;                    // Needs drying before use

    // Methods
    double get_usage_percentage() const { return remaining_length / filament_length * 100.0; }
    bool has_sufficient_filament(double required_mm) const { return remaining_length >= required_mm; }
    bool is_compatible_with_nozzle(double nozzle_diameter) const;

    // Drying recommendations
    bool needs_drying() const;
    double get_drying_temperature() const;
    double get_drying_time() const;
};

// Multi-material palette manager
class MaterialPaletteManager {
public:
    MaterialPaletteManager();
    ~MaterialPaletteManager() = default;

    // Spool management
    bool add_spool(const MaterialSpool& spool);
    bool remove_spool(const std::string& spool_id);
    bool update_spool(const std::string& spool_id, const MaterialSpool& updated_spool);

    // Spool access
    MaterialSpool* get_spool(const std::string& spool_id);
    std::vector<MaterialSpool*> get_available_spools();
    std::vector<MaterialSpool*> get_spools_by_material(const std::string& material_type);
    std::vector<MaterialSpool*> get_spools_by_tool(int tool_index);

    // Tool assignment
    bool assign_spool_to_tool(const std::string& spool_id, int tool_index);
    bool remove_tool_assignment(int tool_index);
    ToolIdentifier* get_tool_configuration(int tool_index);
    std::vector<ToolIdentifier> get_all_tool_configurations();

    // Material compatibility checking
    bool are_materials_compatible(const std::string& material1, const std::string& material2) const;
    bool can_print_together(const std::vector<std::string>& materials) const;
    std::vector<std::string> get_compatibility_warnings(const std::vector<std::string>& materials) const;

    // Usage optimization
    std::vector<std::string> optimize_material_usage(const std::map<std::string, double>& required_filament);
    double estimate_total_filament_usage(const MultiMaterialMesh& mesh) const;
    std::map<std::string, double> calculate_material_requirements(const MultiMaterialMesh& mesh) const;

    // Inventory management
    void update_spool_usage(const std::string& spool_id, double used_length);
    void check_low_filament_warnings(std::vector<std::string>& warnings) const;
    std::vector<std::string> get_recommended_replacements() const;

    // Persistence
    bool save_palette(const std::string& filepath) const;
    bool load_palette(const std::string& filepath);
    void reset_to_defaults();

    // Validation
    bool validate_palette() const;
    std::vector<std::string> get_validation_errors() const;

private:
    std::unordered_map<std::string, MaterialSpool> spools_;
    std::unordered_map<int, ToolIdentifier> tool_configurations_;
    std::unordered_map<std::string, int> material_to_tool_map_;

    // Compatibility database
    std::map<std::pair<std::string, std::string>, bool> material_compatibility_cache_;

    // Internal methods
    void initialize_default_tools();
    void build_compatibility_database();
    bool check_temperature_compatibility(const config::MaterialProfile& mat1, const config::MaterialProfile& mat2) const;
    bool check_bed_compatibility(const config::MaterialProfile& mat1, const config::MaterialProfile& mat2) const;
};

// Multi-material assignment manager
class MaterialAssignmentManager {
public:
    MaterialAssignmentManager();
    ~MaterialAssignmentManager() = default;

    // Material assignment
    bool assign_material_to_object(const std::string& object_id, const std::string& material_name);
    bool assign_material_to_face(int face_index, const std::string& material_name);
    bool assign_material_to_layer(int layer_index, const std::string& material_name);
    bool create_gradient_assignment(int start_face, int end_face, const std::string& material1, const std::string& material2);

    // Painting interface
    bool paint_material_region(const std::vector<int>& face_indices, const std::string& material_name, double brush_size = 1.0);
    bool erase_material_assignment(const std::vector<int>& face_indices);
    bool clear_all_assignments();

    // Material management
    std::vector<std::string> get_used_materials() const;
    std::map<std::string, std::vector<int>> get_material_to_faces_map() const;
    std::vector<int> get_faces_for_material(const std::string& material_name) const;

    // Validation and optimization
    bool validate_assignments() const;
    std::vector<std::string> get_validation_warnings() const;
    bool optimize_tool_changes();
    bool minimize_material_transitions();

    // Mesh integration
    void apply_to_mesh(MultiMaterialMesh& mesh) const;
    void load_from_mesh(const MultiMaterialMesh& mesh);

    // Export/Import
    bool save_assignments(const std::string& filepath) const;
    bool load_assignments(const std::string& filepath);

private:
    std::unordered_map<int, MaterialAssignment> face_assignments_;
    std::unordered_map<std::string, MaterialAssignment> object_assignments_;
    std::unordered_map<int, std::vector<MaterialAssignment>> layer_assignments_;

    // Painting state
    struct PaintState {
        std::string current_material;
        double brush_size;
        bool is_painting;
        std::vector<int> selected_faces;
    };

    PaintState paint_state_;

    // Optimization algorithms
    std::vector<int> optimize_face_order(const std::vector<int>& faces) const;
    std::vector<std::string> optimize_material_order(const std::vector<std::string>& materials) const;
    double calculate_transition_cost(const std::string& from_material, const std::string& to_material) const;
};

} // namespace multimat
} // namespace turbo_snail