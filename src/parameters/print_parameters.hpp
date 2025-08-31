#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <variant>

namespace mako {
namespace parameters {

/**
 * @brief Parameter types for type safety and validation
 */
enum class ParameterType {
    DOUBLE,         // Floating point value
    INTEGER,        // Integer value
    BOOLEAN,        // True/false
    STRING,         // Text value
    ENUM,           // Selection from predefined options
    PERCENTAGE,     // 0-100% value
    TEMPERATURE,    // Temperature in °C
    SPEED,          // Speed in mm/s
    DISTANCE,       // Distance in mm
    ANGLE,          // Angle in degrees
    TIME            // Time in seconds
};

/**
 * @brief Parameter value variant
 */
using ParameterValue = std::variant<double, int, bool, std::string>;

/**
 * @brief Parameter definition with constraints and metadata
 */
struct ParameterDef {
    std::string key;                           // Unique parameter key
    std::string display_name;                  // User-friendly name
    std::string description;                   // Detailed description
    std::string tooltip;                       // Brief help text
    ParameterType type;                        // Value type
    
    // Value constraints
    ParameterValue default_value;              // Default value
    ParameterValue min_value;                  // Minimum allowed value
    ParameterValue max_value;                  // Maximum allowed value
    std::vector<std::string> enum_options;     // For ENUM type
    
    // UI hints
    std::string unit;                          // Display unit (mm, °C, %, etc.)
    int decimal_places = 2;                    // Decimal precision for display
    bool is_advanced = false;                  // Show in advanced mode only
    bool requires_restart = false;             // Requires print restart
    
    // Dependencies
    std::vector<std::string> depends_on;       // Other parameters this depends on
    std::string enable_condition;              // Condition for enabling this parameter
    
    // Material/printer compatibility
    std::vector<std::string> compatible_materials;
    std::vector<std::string> compatible_printers;
};

/**
 * @brief LAYERS - Layer construction and first layer settings
 */
struct LayerParameters {
    // === LAYER HEIGHT & RESOLUTION ===
    double layer_height = 0.2;                // mm - Primary layer height
    double first_layer_height = 0.3;          // mm - First layer height
    double layer_height_min = 0.05;           // mm - Minimum layer height
    double layer_height_max = 0.4;            // mm - Maximum layer height
    
    // Adaptive layers
    bool adaptive_layers = false;              // Enable adaptive layer heights
    double adaptive_threshold = 0.1;          // mm - Threshold for adaptation
    double adaptive_smoothing = 0.3;          // Smoothing factor
    
    // === LAYER QUALITY ===
    int top_solid_layers = 3;                 // Number of solid top layers
    int bottom_solid_layers = 3;              // Number of solid bottom layers
    double top_fill_pattern_spacing = 0.4;    // mm - Top layer line spacing
    bool monotonic_top_fill = true;           // Monotonic top surface
    bool ensure_vertical_shell_thickness = false;
    
    // === FIRST LAYER OPTIMIZATION ===
    double first_layer_width_multiplier = 1.2; // First layer line width multiplier
    double first_layer_speed_multiplier = 0.5; // First layer speed reduction
    int first_layer_fan_speed = 0;           // % - First layer fan speed
    bool first_layer_size_compensation = false;
    double first_layer_horizontal_expansion = 0.0; // mm - Elephant foot compensation
    
    // === LAYER TRANSITIONS ===
    bool smooth_layer_transitions = true;     // Smooth height transitions
    double layer_change_z_lift = 0.0;        // mm - Z lift during layer change
    bool avoid_crossing_perimeters = true;   // Avoid crossing over printed areas
    
    // === VARIABLE LAYER HEIGHT ===
    bool enable_variable_layer_height = false;
    std::vector<std::pair<double, double>> variable_height_profile; // Z position, layer height
};

/**
 * @brief INFILL - Internal structure and density
 */
struct InfillParameters {
    // === DENSITY & STRUCTURE ===
    double infill_density = 20.0;            // % - Infill density
    std::string infill_pattern = "grid";     // Infill pattern type
    double infill_angle = 45.0;              // degrees - Infill orientation
    bool infill_randomize_start = true;      // Randomize infill starting points
    
    // Available infill patterns
    std::vector<std::string> available_patterns = {
        "line", "grid", "triangular", "stars", "cubic", "honeycomb",
        "3dhoneycomb", "gyroid", "hilbert_curve", "archimedean_chords",
        "octagon_spiral", "adaptive_cubic", "lightning", "concentric"
    };
    
    // === GRADUAL INFILL ===
    bool gradual_infill = false;              // Enable gradual infill
    int gradual_infill_steps = 5;             // Number of gradual steps
    double gradual_infill_density_reduction = 50.0; // % reduction per step
    
    // === INFILL OPTIMIZATION ===
    bool infill_before_perimeters = false;   // Print infill before perimeters
    bool infill_only_where_needed = false;   // Only infill where overhangs need support
    double infill_overlap = 25.0;            // % - Infill/perimeter overlap
    bool infill_connection_solid = true;     // Solid connection between infill and perimeters
    
    // === SOLID INFILL ===
    double solid_infill_extruder_offset = 0.0; // mm - Solid infill extrusion width adjustment
    bool solid_infill_every_layers = false;  // Force solid infill every N layers
    int solid_infill_layer_interval = 0;     // Layers between solid infill
    
    // === LIGHTNING INFILL (Specialized) ===
    bool lightning_infill_support_angle = 40.0; // degrees - Lightning infill support angle
    double lightning_infill_prune_angle = 40.0;  // degrees - Pruning angle
    double lightning_infill_straightening_angle = 40.0; // degrees - Straightening angle
    
    // === ADAPTIVE INFILL ===
    bool adaptive_cubic_infill = false;      // Enable adaptive cubic infill
    double adaptive_cubic_threshold = 1.0;   // mm - Threshold for adaptation
};

/**
 * @brief SUPPORTS - Support generation and configuration
 */
struct SupportParameters {
    // === SUPPORT GENERATION ===
    bool generate_supports = true;            // Enable automatic support generation
    std::string support_type = "buildplate";  // "buildplate", "everywhere", "none"
    double support_angle = 45.0;             // degrees - Overhang angle threshold
    double support_angle_slow = 35.0;        // degrees - Threshold for slow support
    
    // Support patterns
    std::string support_pattern = "rectilinear"; // Support infill pattern
    std::vector<std::string> support_patterns = {
        "rectilinear", "grid", "line", "concentric", "honeycomb", "lightning"
    };
    
    // === SUPPORT DENSITY & STRUCTURE ===
    double support_density = 15.0;           // % - Support infill density
    double support_spacing = 2.0;            // mm - Support line spacing
    double support_interface_density = 70.0; // % - Interface layer density
    int support_interface_layers = 3;        // Number of interface layers
    
    // === SUPPORT DISTANCES ===
    double support_z_distance = 0.2;         // mm - Vertical gap between support and object
    double support_xy_distance = 0.7;        // mm - Horizontal gap
    double support_interface_z_distance = 0.1; // mm - Interface layer gap
    double support_interface_xy_distance = 0.2; // mm - Interface horizontal gap
    
    // === TREE SUPPORTS ===
    bool tree_supports = false;              // Enable tree supports
    double tree_support_branch_angle = 45.0; // degrees - Maximum branch angle
    double tree_support_branch_diameter = 2.0; // mm - Branch diameter
    double tree_support_branch_distance = 5.0; // mm - Distance between branches
    bool tree_support_avoid_model = true;    // Avoid growing through model
    
    // === ORGANIC SUPPORTS ===
    bool organic_supports = false;           // Enable organic supports
    double organic_support_angle = 40.0;     // degrees - Organic support angle
    double organic_support_density = 10.0;   // % - Organic support density
    
    // === SUPPORT CUSTOMIZATION ===
    bool support_on_build_plate_only = false; // Only generate supports from build plate
    bool dont_support_bridges = true;        // Don't support bridges
    double support_threshold = 3.0;          // mm² - Minimum support area
    bool support_material_synchronize = false; // Use same material as model
    int support_extruder = 0;                // Extruder for supports
    int support_interface_extruder = 0;      // Extruder for support interface
    
    // === ADVANCED SUPPORT OPTIONS ===
    bool support_sharp_tails = false;        // Sharp support tails
    bool support_use_towers = true;          // Use support towers
    double support_minimal_z_height = 0.0;   // mm - Minimum support height
    bool support_skip_some_zags = false;     // Skip some support zags
    double support_zag_skip_count = 8;       // Number of zags to skip
    
    // === SUPPORT MODIFIERS ===
    bool support_blockers = true;            // Enable support blockers
    bool support_enforcers = true;           // Enable support enforcers
    bool support_painting = true;            // Enable support painting
};

/**
 * @brief BED ADHESION - First layer and bed adhesion strategies
 */
struct BedAdhesionParameters {
    // === ADHESION TYPE ===
    std::string bed_adhesion_type = "skirt";  // "none", "skirt", "brim", "raft"
    
    // === SKIRT SETTINGS ===
    int skirt_loops = 1;                      // Number of skirt loops
    double skirt_distance = 6.0;             // mm - Distance from object
    double skirt_height = 1;                 // layers - Skirt height
    bool skirt_draft_shield = false;         // Create draft shield
    double skirt_draft_shield_height = 10.0; // mm - Draft shield height
    
    // === BRIM SETTINGS ===
    double brim_width = 5.0;                 // mm - Brim width
    int brim_loops = 0;                      // Number of brim loops (auto-calculated if 0)
    bool brim_inside = true;                 // Interior brim
    bool brim_outside = true;                // Exterior brim
    double brim_offset = 0.0;                // mm - Brim offset from object
    
    // === RAFT SETTINGS ===
    double raft_contact_distance = 0.1;      // mm - Gap between raft and object
    int raft_layers = 2;                     // Number of raft layers
    double raft_first_layer_density = 90.0; // % - First raft layer density
    double raft_first_layer_expansion = 3.0; // mm - First layer expansion
    
    // === FIRST LAYER ADHESION ===
    double first_layer_bed_temperature = 60.0; // °C - First layer bed temperature
    bool heat_bed_before_homing = false;     // Heat bed before homing
    double first_layer_extrusion_multiplier = 1.0; // First layer flow multiplier
    
    // === BED SURFACE COMPENSATION ===
    bool bed_leveling_compensation = true;   // Enable bed leveling compensation
    double bed_adhesion_z_offset = 0.0;     // mm - Additional Z offset for adhesion
    bool first_layer_size_compensation = false; // Compensate first layer size
    double first_layer_horizontal_expansion = 0.0; // mm - Elephant foot compensation
    
    // === ADVANCED ADHESION ===
    bool adhesion_type_per_extruder = false; // Different adhesion per extruder
    std::vector<std::string> extruder_adhesion_types; // Adhesion type per extruder
    bool smart_purge = true;                 // Smart purge placement
    double purge_in_prime_tower = true;      // Purge into prime tower
};

/**
 * @brief PRINT SPEED - Speed control and optimization
 */
struct PrintSpeedParameters {
    // === PRIMARY SPEEDS ===
    double print_speed = 50.0;               // mm/s - Default print speed
    double first_layer_speed = 25.0;         // mm/s - First layer speed
    double travel_speed = 150.0;             // mm/s - Travel/non-printing moves
    
    // === FEATURE-SPECIFIC SPEEDS ===
    double perimeter_speed = 45.0;           // mm/s - Outer perimeter speed
    double external_perimeter_speed = 25.0;  // mm/s - External perimeter speed
    double infill_speed = 60.0;              // mm/s - Infill speed
    double solid_infill_speed = 40.0;        // mm/s - Solid infill speed
    double top_solid_infill_speed = 30.0;    // mm/s - Top surface speed
    double gap_fill_speed = 40.0;            // mm/s - Gap filling speed
    
    // === SUPPORT SPEEDS ===
    double support_speed = 50.0;             // mm/s - Support structure speed
    double support_interface_speed = 50.0;   // mm/s - Support interface speed
    
    // === BRIDGE SPEEDS ===
    double bridge_speed = 25.0;              // mm/s - Bridge speed
    double overhang_speed = 25.0;            // mm/s - Overhang speed
    
    // === ACCELERATION & JERK ===
    double default_acceleration = 1000.0;    // mm/s² - Default acceleration
    double perimeter_acceleration = 800.0;   // mm/s² - Perimeter acceleration
    double infill_acceleration = 1200.0;     // mm/s² - Infill acceleration
    double bridge_acceleration = 300.0;      // mm/s² - Bridge acceleration
    double first_layer_acceleration = 500.0; // mm/s² - First layer acceleration
    double travel_acceleration = 1500.0;     // mm/s² - Travel acceleration
    
    // === JERK CONTROL ===
    double default_jerk = 8.0;               // mm/s - Default jerk
    double perimeter_jerk = 5.0;             // mm/s - Perimeter jerk
    double infill_jerk = 10.0;               // mm/s - Infill jerk
    double travel_jerk = 12.0;               // mm/s - Travel jerk
    
    // === SPEED OPTIMIZATION ===
    bool speed_optimization = true;          // Enable speed optimization
    bool dynamic_speed_adjustment = true;    // Adjust speed based on geometry
    double small_perimeter_speed = 25.0;     // mm/s - Speed for small perimeters
    double small_perimeter_threshold = 6.4;  // mm² - Threshold for small perimeters
    bool slow_down_for_layer_cooling = true; // Slow down for cooling
    
    // === VOLUMETRIC SPEED LIMITS ===
    bool volumetric_speed_limit = false;     // Enable volumetric speed limits
    double max_volumetric_speed = 15.0;      // mm³/s - Maximum volumetric flow rate
    std::vector<double> filament_max_volumetric_speed; // Per-filament limits
};

/**
 * @brief COOLING - Fan control and thermal management
 */
struct CoolingParameters {
    // === PART COOLING FAN ===
    bool cooling_enabled = true;             // Enable part cooling fan
    int fan_speed_min = 35;                  // % - Minimum fan speed
    int fan_speed_max = 100;                 // % - Maximum fan speed
    int fan_speed_default = 100;             // % - Default fan speed
    
    // === LAYER COOLING ===
    int min_fan_speed_layer = 2;             // Layer to start using minimum fan speed
    int full_fan_speed_layer = 4;            // Layer to reach full fan speed
    bool fan_below_layer_time = true;        // Enable fan below layer time
    int slowdown_below_layer_time = 5;       // seconds - Layer time threshold
    int min_print_speed = 10;                // mm/s - Minimum print speed
    
    // === BRIDGING COOLING ===
    int bridge_fan_speed = 100;              // % - Fan speed for bridges
    int overhang_fan_speed = 100;            // % - Fan speed for overhangs
    double overhang_fan_threshold = 45.0;    // degrees - Overhang angle for fan boost
    
    // === ADVANCED COOLING ===
    bool cooling_per_extruder = false;       // Individual cooling per extruder
    std::vector<int> extruder_fan_speed;     // Fan speed per extruder
    bool smart_cooling = true;               // Intelligent cooling adjustment
    bool cooling_for_solid_infill = false;   // Special cooling for solid infill
    
    // === CHAMBER COOLING ===
    bool chamber_fan_enabled = false;        // Enable chamber exhaust fan
    int chamber_fan_speed = 0;               // % - Chamber fan speed
    double chamber_temperature_threshold = 45.0; // °C - Temperature for chamber fan
    
    // === HOTEND COOLING ===
    bool hotend_fan_enabled = true;          // Enable hotend cooling fan
    double hotend_fan_threshold = 50.0;      // °C - Temperature threshold for hotend fan
    int hotend_fan_speed = 100;              // % - Hotend fan speed
    
    // === ADAPTIVE COOLING ===
    bool adaptive_cooling = true;            // Adapt cooling to layer complexity
    double adaptive_cooling_threshold = 10.0; // mm² - Area threshold for cooling adaptation
    int adaptive_cooling_boost = 25;         // % - Additional cooling for complex layers
};

/**
 * @brief SEAM MANAGEMENT - Advanced seam control and quality optimization
 */
struct SeamParameters {
    // === SEAM POSITIONING ===
    std::string seam_position = "aligned";    // "aligned", "nearest", "sharpest_corner", "random"
    std::vector<std::string> seam_positions = {
        "aligned", "nearest", "sharpest_corner", "random", "rear", "custom"
    };
    double seam_angle_cost = 1.0;            // Cost function for seam angle placement
    double seam_travel_cost = 1.0;           // Cost function for seam travel distance
    
    // === SEAM SCARF (Critical Quality Feature) ===
    bool seam_scarf_enabled = true;          // Enable seam scarfing for invisibility
    double scarf_height_transition = 0.1;    // mm - Vertical scarf transition distance
    double scarf_width_transition = 0.2;     // mm - Horizontal scarf transition distance
    double scarf_speed_reduction = 0.7;      // Speed multiplier during scarf (0.5-0.8)
    int scarf_layers_count = 2;              // Number of layers for scarf transition
    
    // Scarf profile types
    std::string scarf_profile = "smooth";    // "linear", "smooth", "exponential"
    double scarf_smoothness = 0.5;           // 0.0=sharp, 1.0=very gradual
    
    // === SEAM GAP CONTROL ===
    bool seam_gap_enabled = true;            // Enable seam gap control
    double seam_gap_closing_radius = 0.7;    // mm - Radius for gap closing
    double seam_wipe_distance = 2.0;         // mm - Distance to wipe after seam
    double seam_wipe_speed = 80.0;           // % - Speed multiplier for wipe moves
    bool seam_wipe_inside_only = true;       // Only wipe on inside perimeters
    
    // === SEAM PRESSURE CONTROL ===
    bool seam_pressure_advance = true;       // Advanced pressure control at seams
    double seam_restart_extra = -0.05;       // mm - Extra extrusion after seam pause
    double seam_end_extra = 0.02;            // mm - Extra extrusion before seam end
    double seam_pressure_multiplier = 0.9;   // Flow multiplier during seam transition
    
    // === Z-HOP AND MOVEMENT ===
    bool seam_z_hop = true;                  // Enable Z-hop during seam transitions
    double seam_z_hop_height = 0.2;          // mm - Z-hop height for seams
    bool seam_z_hop_only_when_retract = true; // Only Z-hop when retracting
    double seam_retract_before_wipe = 0.3;   // mm - Retraction before wipe move
    
    // === ADVANCED SEAM FEATURES ===
    bool avoid_crossing_perimeters = true;   // Avoid crossing perimeters for seam access
    bool seam_travel_optimization = true;    // Optimize travel moves to seam points
    double seam_corner_preference = 0.5;     // 0.0=ignore corners, 1.0=always corners
    double seam_overhang_preference = 0.3;   // Preference for overhanging seams
    
    // === SEAM PAINTING (User Control) ===
    bool seam_painting_enabled = true;       // Enable manual seam painting
    std::vector<std::pair<double, double>> seam_paint_regions; // User-painted seam regions
    bool seam_enforce_painted = true;        // Force seams in painted regions
    bool seam_block_painted = true;          // Block seams in blocked regions
    
    // === SEAM DETECTION ===
    double seam_angle_detection = 30.0;      // degrees - Minimum angle for corner detection
    double seam_length_threshold = 5.0;      // mm - Minimum perimeter length for seam
    bool seam_detect_sharp_corners = true;   // Automatically detect sharp corners
    bool seam_prefer_concave = true;         // Prefer concave corners over convex
    
    // === MULTI-PART SEAM ALIGNMENT ===
    bool align_seams_across_parts = false;   // Align seams between multiple parts
    double seam_alignment_tolerance = 2.0;   // mm - Tolerance for seam alignment
    std::string seam_alignment_strategy = "nearest"; // "nearest", "rear", "front"
};

/**
 * @brief VARIABLE LAYER HEIGHT - Manual quality control
 */
struct VariableLayerParameters {
    // === VARIABLE LAYER HEIGHT PAINTING ===
    bool variable_layer_height_enabled = false; // Enable variable layer height
    double smooth_layer_height = 0.3;           // mm - Layer height for smooth regions
    double detailed_layer_height = 0.1;         // mm - Layer height for detailed regions
    double transition_zone_width = 2.0;         // mm - Width of transition zones
    
    // Painting controls
    bool vlh_painting_enabled = true;           // Enable variable layer height painting
    std::string vlh_brush_shape = "circular";   // "circular", "square", "adaptive"
    double vlh_brush_size = 5.0;                // mm - Brush radius for painting
    double vlh_smoothing_factor = 0.3;          // Smoothing for height transitions
    
    // Automatic detection
    bool auto_detect_details = false;           // Automatically detect detailed regions
    double detail_detection_threshold = 30.0;   // degrees - Angle threshold for detail detection
    double detail_region_expansion = 1.0;       // mm - Expand detected detail regions
    
    // Quality profiles
    std::vector<std::pair<std::string, double>> quality_profiles = {
        {"Ultra Fine", 0.05}, {"Fine", 0.1}, {"Normal", 0.2}, 
        {"Draft", 0.3}, {"Thick", 0.4}
    };
};

/**
 * @brief IRONING - Top surface post-processing for mirror finish
 */
struct IroningParameters {
    // === IRONING ENABLE ===
    bool ironing_enabled = false;               // Enable ironing post-processing
    std::string ironing_type = "top_surfaces";  // "top_surfaces", "all_surfaces", "topmost_only"
    
    // === IRONING PATTERN ===
    std::string ironing_pattern = "zigzag";     // "zigzag", "concentric", "rectilinear"
    double ironing_line_spacing = 0.1;          // mm - Spacing between ironing lines
    double ironing_angle = 45.0;                // degrees - Ironing pattern angle
    
    // === IRONING FLOW ===
    double ironing_flow_rate = 10.0;            // % - Flow rate for ironing (very low)
    double ironing_speed = 15.0;                // mm/s - Ironing speed (slow for quality)
    double ironing_acceleration = 500.0;        // mm/s² - Slower acceleration for smoothness
    
    // === IRONING QUALITY ===
    int ironing_passes = 1;                     // Number of ironing passes
    double ironing_overlap = 25.0;              // % - Overlap between ironing lines
    bool ironing_monotonic = true;              // Monotonic ironing direction
    
    // === ADVANCED IRONING ===
    double ironing_pressure = 1.2;              // Nozzle pressure multiplier for ironing
    double ironing_temperature_offset = 0.0;    // °C - Temperature adjustment for ironing
    bool ironing_skip_perimeters = true;        // Don't iron perimeter areas
    double ironing_perimeter_offset = 0.4;      // mm - Distance from perimeters to skip
};

/**
 * @brief MODIFIER MESHES - Per-region setting overrides
 */
struct ModifierParameters {
    // === MODIFIER MESH SUPPORT ===
    bool modifier_meshes_enabled = true;        // Enable modifier mesh support
    int max_modifier_regions = 100;            // Maximum number of modifier regions
    
    // Modifier types
    std::vector<std::string> modifier_types = {
        "infill_density", "layer_height", "print_speed", "temperature",
        "cooling", "support_override", "material_override"
    };
    
    // === MODIFIER PAINTING ===
    bool modifier_painting_enabled = true;      // Enable modifier painting interface
    std::string modifier_brush_shape = "sphere"; // "sphere", "cube", "cylinder"
    double modifier_brush_size = 5.0;           // mm - Brush size for modifier painting
    bool modifier_show_boundaries = true;       // Show modifier region boundaries
    
    // === MODIFIER BLENDING ===
    bool modifier_smooth_transitions = true;    // Smooth transitions between regions
    double modifier_transition_width = 1.0;     // mm - Width of transition zones
    std::string modifier_blend_mode = "linear"; // "linear", "smooth", "step"
};

/**
 * @brief BRIDGING - Advanced bridge detection and control
 */
struct BridgingParameters {
    // === BRIDGE DETECTION ===
    bool bridge_detection_enabled = true;       // Enable automatic bridge detection
    double bridge_detection_threshold = 5.0;    // mm - Minimum bridge length to detect
    double bridge_detection_margin = 0.2;       // mm - Margin for bridge detection
    
    // === BRIDGE DIRECTION ===
    bool optimize_bridge_direction = true;      // Optimize bridge printing direction
    std::string bridge_direction_mode = "shortest"; // "shortest", "strongest", "custom"
    double custom_bridge_angle = 0.0;           // degrees - Custom bridge angle
    
    // === BRIDGE QUALITY ===
    double bridge_flow_multiplier = 0.95;       // Flow multiplier for bridges
    double bridge_speed = 25.0;                 // mm/s - Bridge printing speed
    int bridge_fan_speed = 100;                 // % - Fan speed for bridges
    
    // === BRIDGE LAYERS ===
    int bridge_skin_layers = 3;                 // Layers above bridges to treat specially
    double bridge_skin_speed = 30.0;            // mm/s - Speed for layers above bridges
    double bridge_skin_density = 80.0;          // % - Density for bridge skin layers
    
    // === ADVANCED BRIDGING ===
    bool bridge_avoid_overhangs = true;         // Avoid bridging over overhangs
    double bridge_overhang_threshold = 45.0;    // degrees - Overhang angle threshold
    bool bridge_fill_gaps = true;               // Fill small gaps in bridge areas
    double max_bridge_gap = 2.0;                // mm - Maximum gap to bridge
};

/**
 * @brief PRINT SEQUENCING - Build order and collision avoidance
 */
struct SequencingParameters {
    // === PRINT SEQUENCING ===
    std::string print_sequence = "all_at_once"; // "all_at_once", "one_at_a_time", "by_region"
    bool optimize_print_order = true;           // Optimize printing order for efficiency
    
    // === COLLISION AVOIDANCE ===
    bool collision_detection = true;            // Enable collision detection
    double collision_margin = 2.0;              // mm - Safety margin for collision detection
    bool collision_preview = true;              // Show collision preview
    
    // === ONE-AT-A-TIME SETTINGS ===
    double extruder_clearance_radius = 20.0;    // mm - Extruder clearance radius
    double extruder_clearance_height = 20.0;    // mm - Extruder clearance height
    bool sort_objects_by_height = true;         // Sort objects by height for printing
    
    // === SEQUENTIAL PRINTING ===
    double sequential_print_clearance = 10.0;   // mm - Clearance between sequential prints
    bool complete_objects_first = false;        // Complete individual objects before moving on
    int max_simultaneous_objects = 10;          // Maximum objects to print simultaneously
};

/**
 * @brief FLOW CALIBRATION - Automatic extrusion optimization
 */
struct FlowCalibrationParameters {
    // === FLOW CALIBRATION ===
    bool auto_flow_calibration = false;         // Enable automatic flow calibration
    std::string calibration_method = "linear_advance"; // "linear_advance", "flow_tower", "single_wall"
    
    // === CALIBRATION PATTERNS ===
    bool generate_calibration_tower = false;    // Generate flow calibration tower
    double calibration_start_flow = 0.8;        // Starting flow multiplier for calibration
    double calibration_end_flow = 1.2;          // Ending flow multiplier for calibration
    double calibration_flow_step = 0.05;        // Flow step size for calibration
    
    // === PRESSURE ADVANCE CALIBRATION ===
    bool calibrate_pressure_advance = false;    // Generate pressure advance calibration
    double pa_calibration_start = 0.0;          // Starting PA value
    double pa_calibration_end = 0.1;            // Ending PA value
    double pa_calibration_step = 0.005;         // PA step size
    
    // === TEMPERATURE CALIBRATION ===
    bool calibrate_temperature = false;         // Generate temperature tower
    int temp_calibration_start = 180;           // °C - Starting temperature
    int temp_calibration_end = 220;             // °C - Ending temperature
    int temp_calibration_step = 5;              // °C - Temperature step
    
    // === AUTOMATIC TUNING ===
    bool adaptive_flow_control = false;         // Adaptive flow based on geometry
    bool real_time_flow_adjustment = false;     // Real-time flow adjustment during print
    double flow_adjustment_sensitivity = 0.1;   // Sensitivity for flow adjustments
};

/**
 * @brief POST-PROCESSING - Integration with external tools
 */
struct PostProcessingParameters {
    // === POST-PROCESSING SCRIPTS ===
    bool post_processing_enabled = false;       // Enable post-processing
    std::vector<std::string> post_processing_scripts; // Scripts to run after slicing
    
    // === GCODE MODIFICATIONS ===
    bool enable_gcode_substitutions = false;    // Enable G-code find/replace
    std::vector<std::pair<std::string, std::string>> gcode_substitutions;
    
    // === EXTERNAL TOOL INTEGRATION ===
    std::string octoprint_api_key = "";         // OctoPrint API key
    std::string octoprint_host = "";             // OctoPrint host address
    bool auto_upload_to_octoprint = false;      // Automatically upload to OctoPrint
    
    // === PRINT TIME ESTIMATION ===
    bool advanced_time_estimation = true;       // Use advanced time estimation
    bool include_acceleration_time = true;      // Include acceleration in time estimates
    double time_estimation_accuracy = 0.9;      // Accuracy factor for time estimation
    
    // === MATERIAL USAGE TRACKING ===
    bool track_material_usage = true;          // Track material usage statistics
    bool cost_calculation = true;              // Calculate print cost
    bool environmental_impact = false;         // Calculate environmental impact
};

/**
 * @brief MACHINE MACROS - G-code customization and printer control
 */
struct MacroParameters {
    // === CUSTOM G-CODE ===
    std::string start_gcode = "";            // Start G-code
    std::string end_gcode = "";              // End G-code
    std::string before_layer_change_gcode = ""; // Before layer change G-code
    std::string after_layer_change_gcode = ""; // After layer change G-code
    std::string tool_change_gcode = "";      // Tool change G-code
    
    // === PAUSE & RESUME ===
    std::string pause_print_gcode = "M25";  // Pause print G-code
    std::string resume_print_gcode = "M24"; // Resume print G-code
    std::string cancel_print_gcode = "M524"; // Cancel print G-code
    
    // === FILAMENT MANAGEMENT ===
    std::string filament_load_gcode = "";   // Load filament G-code
    std::string filament_unload_gcode = ""; // Unload filament G-code
    std::string filament_runout_gcode = "";  // Filament runout G-code
    
    // === TEMPERATURE CONTROL ===
    std::string preheat_gcode = "";          // Preheat G-code
    std::string cooldown_gcode = "";         // Cooldown G-code
    std::string chamber_preheat_gcode = "";  // Chamber preheat G-code
    
    // === ADVANCED MACROS ===
    std::string power_loss_recovery_gcode = ""; // Power loss recovery G-code
    std::string mesh_bed_leveling_gcode = "";   // Mesh bed leveling G-code
    std::string input_shaping_gcode = "";      // Input shaping calibration G-code
    std::string vibration_compensation_gcode = ""; // Vibration compensation G-code
    
    // === CUSTOM COMMANDS ===
    std::unordered_map<std::string, std::string> custom_macros; // User-defined macros
    
    // === VARIABLE SUBSTITUTION ===
    bool enable_variable_substitution = true; // Enable variable substitution in G-code
    std::unordered_map<std::string, std::string> custom_variables; // Custom variables for substitution
};

/**
 * @brief Complete print parameter set organized by logical sections
 */
struct PrintParameters {
    LayerParameters layers;
    InfillParameters infill;
    SupportParameters supports;
    BedAdhesionParameters bed_adhesion;
    PrintSpeedParameters speeds;
    CoolingParameters cooling;
    SeamParameters seams;
    VariableLayerParameters variable_layers;
    IroningParameters ironing;
    ModifierParameters modifiers;
    BridgingParameters bridging;
    SequencingParameters sequencing;
    FlowCalibrationParameters flow_calibration;
    PostProcessingParameters post_processing;
    MacroParameters macros;
    
    // Metadata
    std::string profile_name = "Default";
    std::string description = "";
    std::string material_compatibility = "PLA";
    std::string printer_compatibility = "Generic";
    std::string created_by = "MakoSlicer";
    std::string date_created = "";
    std::string version = "1.0";
};

/**
 * @brief Parameter validation and management system
 */
class PrintParameterManager {
private:
    PrintParameters current_parameters_;
    std::unordered_map<std::string, ParameterDef> parameter_definitions_;
    std::unordered_map<std::string, std::vector<std::string>> parameter_groups_;
    
public:
    PrintParameterManager();
    
    /**
     * @brief Initialize parameter definitions
     */
    void initializeParameters();
    
    /**
     * @brief Get parameter definition by key
     */
    const ParameterDef* getParameterDefinition(const std::string& key) const;
    
    /**
     * @brief Get parameters for section
     */
    std::vector<std::string> getParametersInSection(const std::string& section) const;
    
    /**
     * @brief Validate parameter value
     */
    bool validateParameter(const std::string& key, const ParameterValue& value) const;
    
    /**
     * @brief Set parameter value with validation
     */
    bool setParameter(const std::string& key, const ParameterValue& value);
    
    /**
     * @brief Get parameter value
     */
    ParameterValue getParameter(const std::string& key) const;
    
    /**
     * @brief Get current parameter set
     */
    const PrintParameters& getCurrentParameters() const { return current_parameters_; }
    
    /**
     * @brief Load parameters from profile
     */
    bool loadProfile(const std::string& profile_path);
    
    /**
     * @brief Save parameters to profile
     */
    bool saveProfile(const std::string& profile_path) const;
    
    /**
     * @brief Import parameters from other slicer formats
     */
    bool importFromPrusaSlicer(const std::string& config_path);
    bool importFromCura(const std::string& config_path);
    bool importFromOrcaSlicer(const std::string& config_path);
    
    /**
     * @brief Export parameters to other formats
     */
    bool exportToPrusaSlicer(const std::string& config_path) const;
    bool exportToCura(const std::string& config_path) const;
    
    /**
     * @brief Optimize parameters for material and printer combination
     */
    void optimizeForMaterial(const std::string& material_type);
    void optimizeForPrinter(const std::string& printer_profile);
    
    /**
     * @brief Parameter dependency checking
     */
    std::vector<std::string> checkDependencies() const;
    std::vector<std::string> validateAllParameters() const;
    
    /**
     * @brief Get parameter sections
     */
    std::vector<std::string> getParameterSections() const;
    
private:
    void defineLayerParameters();
    void defineInfillParameters();
    void defineSupportParameters();
    void defineBedAdhesionParameters();
    void defineSpeedParameters();
    void defineCoolingParameters();
    void defineSeamParameters();
    void defineVariableLayerParameters();
    void defineIroningParameters();
    void defineModifierParameters();
    void defineBridgingParameters();
    void defineSequencingParameters();
    void defineFlowCalibrationParameters();
    void definePostProcessingParameters();
    void defineMacroParameters();
    
    void setupParameterGroups();
    ParameterValue getParameterValueFromStruct(const std::string& key) const;
    void setParameterValueInStruct(const std::string& key, const ParameterValue& value);
};

} // namespace parameters
} // namespace mako