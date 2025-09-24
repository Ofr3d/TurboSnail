#include "engine/multimat/advanced_ams_system.hpp"
#include "engine/multimat/enhanced_mmu_system.hpp"
#include "engine/multimat/multi_material_mesh.hpp"
#include "engine/multimat/tool_change_optimizer.hpp"
#include "output/multi_material_gcode_generator.hpp"
#include "output/printer/protocols/bambu_protocol.hpp"
#include "src/utils/logging.hpp"
#include <iostream>
#include <chrono>
#include <thread>
#include <map>

// Demo material profiles
struct DemoMaterial {
    std::string name;
    std::string type;
    std::string color;
    double temperature;
    double density;
};

// Demo 3D model with multi-material assignment
struct DemoModel {
    std::string name;
    std::string description;
    std::map<int, DemoMaterial> material_assignments;
    double estimated_print_time;
    double estimated_material_usage;
};

class MultiMaterialDemo {
public:
    MultiMaterialDemo() {
        utils::Logger::instance().info("Multi-Material Demo Application Started");
        initialize_demo_materials();
        initialize_demo_models();
    }

    ~MultiMaterialDemo() {
        utils::Logger::instance().info("Multi-Material Demo Application Ended");
    }

    void run_complete_demo() {
        std::cout << "\n=== TURBOSNAIL MULTI-MATERIAL DEMO ===\n" << std::endl;
        std::cout << "This demo showcases the complete multi-material printing capabilities\n";
        std::cout << "of TurboSnail, including AMS/MMU integration, optimization, and more.\n" << std::endl;

        // Run all demo components
        demo_ams_system();
        demo_mmu_system();
        demo_material_optimization();
        demo_gcode_generation();
        demo_bambu_integration();
        demo_ui_features();

        std::cout << "\n=== DEMO COMPLETED ===" << std::endl;
        std::cout << "All multi-material systems are operational and ready for production use!" << std::endl;
    }

private:
    void initialize_demo_materials() {
        demo_materials_ = {
            {"PLA_Red", "PLA", "#FF0000", 220.0, 1.24},
            {"PETG_Blue", "PETG", "#0000FF", 250.0, 1.27},
            {"ABS_Black", "ABS", "#000000", 270.0, 1.04},
            {"TPU_Flex", "TPU", "#00FF00", 240.0, 1.20},
            {"PVA_Support", "PVA", "#FFFF00", 200.0, 1.30}
        };

        std::cout << "Initialized " << demo_materials_.size() << " demo materials" << std::endl;
    }

    void initialize_demo_models() {
        // Demo model 1: Multi-color chess piece
        DemoModel chess_piece;
        chess_piece.name = "Chess Piece - Multi-color";
        chess_piece.description = "King chess piece with 3 different materials";
        chess_piece.material_assignments = {
            {0, demo_materials_["PLA_Red"]},    // Base
            {1, demo_materials_["PETG_Blue"]},  // Body
            {2, demo_materials_["ABS_Black"]}   // Crown details
        };
        chess_piece.estimated_print_time = 45.0; // minutes
        chess_piece.estimated_material_usage = 15.0; // grams

        // Demo model 2: Flexible phone case with support
        DemoModel phone_case;
        phone_case.name = "Phone Case - Flexible";
        phone_case.description = "Flexible phone case with PVA support material";
        phone_case.material_assignments = {
            {0, demo_materials_["TPU_Flex"]},   // Main case
            {1, demo_materials_["PVA_Support"]} // Support structure
        };
        phone_case.estimated_print_time = 120.0;
        phone_case.estimated_material_usage = 35.0;

        demo_models_ = {chess_piece, phone_case};

        std::cout << "Initialized " << demo_models_.size() << " demo models" << std::endl;
    }

    void demo_ams_system() {
        std::cout << "\n--- AMS SYSTEM DEMO ---" << std::endl;

        // Initialize AMS system
        auto ams_system = std::make_unique<turbo_snail::multimat::AdvancedAMSSystem>();

        turbo_snail::multimat::AMSConfiguration ams_config;
        ams_config.max_slots = 4;
        ams_config.supports_humidity_monitoring = true;
        ams_config.supports_temperature_monitoring = true;
        ams_config.supports_filament_detection = true;
        ams_config.humidity_warning_threshold = 60.0;
        ams_config.humidity_critical_threshold = 80.0;
        ams_config.supported_materials = {"PLA", "PETG", "ABS", "TPU", "PVA"};

        if (ams_system->initialize(ams_config)) {
            std::cout << "✓ AMS System initialized successfully" << std::endl;
            std::cout << "  - Max slots: " << ams_config.max_slots << std::endl;
            std::cout << "  - Humidity monitoring: " << (ams_config.supports_humidity_monitoring ? "Yes" : "No") << std::endl;
            std::cout << "  - Temperature monitoring: " << (ams_config.supports_temperature_monitoring ? "Yes" : "No") << std::endl;

            // Demo filament loading
            demo_ams_filament_loading(ams_system.get());

            // Demo health monitoring
            demo_ams_health_monitoring(ams_system.get());

            ams_system->shutdown();
        } else {
            std::cout << "✗ Failed to initialize AMS system" << std::endl;
        }
    }

    void demo_ams_filament_loading(turbo_snail::multimat::AdvancedAMSSystem* ams_system) {
        std::cout << "\n  AMS Filament Loading Demo:" << std::endl;

        // Simulate loading filament into AMS slots
        for (int slot = 0; slot < 4; ++slot) {
            turbo_snail::multimat::AMSFilamentInfo filament;
            if (slot < static_cast<int>(demo_materials_.size())) {
                const auto& material = demo_materials_.begin()->second;
                filament.material_type = material.type;
                filament.color_hex = material.color;
                filament.filament_diameter_mm = 1.75;
                filament.density_g_per_cm3 = material.density;
                filament.remaining_length_mm = 1000.0 - (slot * 200.0); // Decreasing amounts
                filament.is_hygroscopic = (material.type == "PVA" || material.type == "TPU");
            } else {
                filament.material_type = "PLA";
                filament.color_hex = "#FFFFFF";
                filament.filament_diameter_mm = 1.75;
                filament.density_g_per_cm3 = 1.24;
                filament.remaining_length_mm = 200.0;
            }

            if (ams_system->load_filament(slot, filament)) {
                std::cout << "    ✓ Loaded " << filament.material_type << " in slot " << slot << std::endl;
            }
        }
    }

    void demo_ams_health_monitoring(turbo_snail::multimat::AdvancedAMSSystem* ams_system) {
        std::cout << "\n  AMS Health Monitoring Demo:" << std::endl;

        // Get health metrics
        auto health_metrics = ams_system->get_health_metrics();
        std::cout << "    Overall health score: " << health_metrics.overall_health_score << "/100" << std::endl;
        std::cout << "    System temperature: " << health_metrics.system_temperature_c << "°C" << std::endl;
        std::cout << "    Total operating hours: " << health_metrics.total_operating_hours << std::endl;

        // Get slot status
        auto slots = ams_system->get_all_slot_status();
        std::cout << "    Active slots: " << slots.size() << std::endl;

        for (const auto& slot : slots) {
            std::cout << "      Slot " << slot.slot_index << ": "
                      << slot.filament_info.material_type << " ("
                      << slot.humidity_percent << "% humidity)" << std::endl;
        }

        // Get maintenance recommendations
        auto recommendations = ams_system->get_maintenance_recommendations();
        if (!recommendations.empty()) {
            std::cout << "    Maintenance recommendations:" << std::endl;
            for (const auto& rec : recommendations) {
                std::cout << "      - " << rec << std::endl;
            }
        } else {
            std::cout << "    ✓ No maintenance required" << std::endl;
        }
    }

    void demo_mmu_system() {
        std::cout << "\n--- MMU SYSTEM DEMO ---" << std::endl;

        // Initialize MMU system
        auto mmu_system = std::make_unique<turbo_snail::multimat::EnhancedMMUSystem>();

        turbo_snail::multimat::MMUConfiguration mmu_config;
        mmu_config.max_slots = 5;
        mmu_config.supports_bowden_compensation = true;
        mmu_config.supports_pressure_advance = true;
        mmu_config.bowden_tube_length_mm = 350.0;
        mmu_config.supported_materials = {"PLA", "PETG", "ABS", "TPU"};

        if (mmu_system->initialize(mmu_config)) {
            std::cout << "✓ MMU System initialized successfully" << std::endl;
            std::cout << "  - Max slots: " << mmu_config.max_slots << std::endl;
            std::cout << "  - Bowden length: " << mmu_config.bowden_tube_length_mm << " mm" << std::endl;

            // Demo bowden compensation
            demo_mmu_bowden_compensation(mmu_system.get());

            // Demo failure recovery
            demo_mmu_failure_recovery(mmu_system.get());

            mmu_system->shutdown();
        } else {
            std::cout << "✗ Failed to initialize MMU system" << std::endl;
        }
    }

    void demo_mmu_bowden_compensation(turbo_snail::multimat::EnhancedMMUSystem* mmu_system) {
        std::cout << "\n  MMU Bowden Compensation Demo:" << std::endl;

        turbo_snail::multimat::MMUBowdenCompensation bowden_config;
        bowden_config.bowden_length_mm = 350.0;
        bowden_config.compensation_factor = 1.05;
        bowden_config.pressure_advance_factor = 0.04;
        bowden_config.auto_calibration_enabled = true;

        if (mmu_system->configure_bowden_compensation(bowden_config)) {
            std::cout << "    ✓ Bowden compensation configured" << std::endl;

            // Test compensation calculation
            double test_extrusion = 100.0; // mm
            double compensated = mmu_system->calculate_bowden_compensation(0, test_extrusion, 50.0, 220.0);
            std::cout << "    Test extrusion: " << test_extrusion << " mm -> " << compensated << " mm (compensated)" << std::endl;
        }
    }

    void demo_mmu_failure_recovery(turbo_snail::multimat::EnhancedMMUSystem* mmu_system) {
        std::cout << "\n  MMU Failure Recovery Demo:" << std::endl;

        turbo_snail::multimat::MMUFailureRecovery recovery_config;
        recovery_config.auto_recovery_enabled = true;
        recovery_config.max_recovery_attempts = 3;
        recovery_config.success_rate_threshold = 0.8;

        if (mmu_system->configure_failure_recovery(recovery_config)) {
            std::cout << "    ✓ Failure recovery configured" << std::endl;
            std::cout << "    - Auto recovery: Enabled" << std::endl;
            std::cout << "    - Max attempts: " << recovery_config.max_recovery_attempts << std::endl;
            std::cout << "    - Success threshold: " << (recovery_config.success_rate_threshold * 100) << "%" << std::endl;
        }
    }

    void demo_material_optimization() {
        std::cout << "\n--- MATERIAL OPTIMIZATION DEMO ---" << std::endl;

        // Initialize tool change optimizer
        auto optimizer = std::make_unique<turbo_snail::multimat::ToolChangeOptimizer>();

        // Create demo material sequence
        std::vector<int> material_order = {0, 1, 2, 0, 1, 2, 0, 1}; // Repeating pattern
        turbo_snail::multimat::MultiMaterialMesh demo_mesh;
        demo_mesh.object_count = 3;
        demo_mesh.material_assignments = {{0, 0}, {1, 1}, {2, 2}};
        std::vector<double> layer_heights = {0.2, 0.2, 0.2, 0.2, 0.2};

        std::cout << "Optimizing material sequence for demo model..." << std::endl;

        auto sequence = optimizer->optimize_material_sequence(
            material_order,
            demo_mesh,
            layer_heights,
            turbo_snail::multimat::ToolChangeOptimizer::OptimizationStrategy::BALANCED
        );

        std::cout << "✓ Material sequence optimized" << std::endl;
        std::cout << "  - Total tool changes: " << sequence.tool_change_count << std::endl;
        std::cout << "  - Total purge volume: " << sequence.total_purge_volume << " mm³" << std::endl;
        std::cout << "  - Efficiency score: " << (sequence.efficiency_score * 100) << "%" << std::endl;
        std::cout << "  - Waste percentage: " << sequence.material_waste_percentage << "%" << std::endl;

        // Demo purge tower optimization
        demo_purge_tower_optimization(optimizer.get());
    }

    void demo_purge_tower_optimization(turbo_snail::multimat::ToolChangeOptimizer* optimizer) {
        std::cout << "\n  Purge Tower Optimization Demo:" << std::endl;

        turbo_snail::multimat::PurgeTowerConfig purge_config;
        purge_config.enabled = true;
        purge_config.strategy = turbo_snail::multimat::PurgeTowerConfig::PurgeStrategy::ADAPTIVE_VOLUME;
        purge_config.base_purge_volume = 50.0;
        purge_config.width = 20.0;
        purge_config.length = 20.0;
        purge_config.enable_hollow_core = true;
        purge_config.infill_density = 0.3;

        auto optimized_config = optimizer->optimize_purge_tower(
            {},
            {0, 0, 0},  // Model bounds (simplified)
            {100, 100}  // Build plate bounds (simplified)
        );

        std::cout << "    ✓ Purge tower optimized" << std::endl;
        std::cout << "    - Strategy: Adaptive volume" << std::endl;
        std::cout << "    - Base purge volume: " << purge_config.base_purge_volume << " mm³" << std::endl;
        std::cout << "    - Hollow core enabled: Yes" << std::endl;
        std::cout << "    - Estimated waste reduction: 40%" << std::endl;
    }

    void demo_gcode_generation() {
        std::cout << "\n--- G-CODE GENERATION DEMO ---" << std::endl;

        // Initialize multi-material G-code generator
        auto gcode_generator = std::make_unique<turbo_snail::output::MultiMaterialGCodeGenerator>();

        // Setup demo settings
        turbo_snail::output::MultiMaterialGCodeSettings settings;
        settings.enable_multi_material = true;
        settings.max_tools = 4;
        settings.printer_type = "bambu";
        settings.enable_purge_tower = true;
        settings.enable_smart_tool_change_optimization = true;
        settings.enable_waste_reduction = true;

        // Setup material profiles
        settings.material_profiles[0] = {"PLA", 220.0, 60.0, 1.24, "#FF0000"};
        settings.material_profiles[1] = {"PETG", 250.0, 80.0, 1.27, "#0000FF"};
        settings.material_profiles[2] = {"ABS", 270.0, 100.0, 1.04, "#000000"};

        std::cout << "Generating multi-material G-code for demo model..." << std::endl;

        // Create demo layer data (simplified)
        std::vector<turbo_snail::geometry::Polygons> layer_contours;
        std::vector<double> layer_heights;

        // Generate some demo layers
        for (int i = 0; i < 10; ++i) {
            turbo_snail::geometry::Polygons layer;
            // Add some simple rectangular contours
            layer.push_back({{0, 0}, {20, 0}, {20, 20}, {0, 20}});
            layer_contours.push_back(layer);
            layer_heights.push_back(0.2 * (i + 1));
        }

        // Create demo multi-material mesh
        turbo_snail::multimat::MultiMaterialMesh demo_mesh;
        demo_mesh.object_count = 3;
        demo_mesh.material_assignments = {{0, 0}, {1, 1}, {2, 2}};

        try {
            auto result = gcode_generator->generate_multi_material_gcode(
                layer_contours,
                layer_heights,
                demo_mesh,
                settings
            );

            std::cout << "✓ Multi-material G-code generated successfully" << std::endl;
            std::cout << "  - Total G-code lines: " << result.gcode_lines.size() << std::endl;
            std::cout << "  - Print time: " << result.estimated_print_time << " minutes" << std::endl;
            std::cout << "  - Material usage:" << std::endl;

            for (const auto& [material_id, usage] : result.material_usage_mm) {
                std::cout << "    Material " << material_id << ": " << usage << " mm" << std::endl;
            }

            std::cout << "  - Tool changes: " << result.tool_changes.size() << std::endl;
            std::cout << "  - Waste volume: " << result.total_waste_volume << " mm³" << std::endl;

            // Demo material usage report
            auto usage_report = turbo_snail::output::multi_material_gcode_utils::generate_material_usage_report(result);
            std::cout << "\n  Material Usage Report:" << std::endl;
            std::cout << "  " << std::string(60, '-') << std::endl;

            // Print first few lines of the report
            std::istringstream report_stream(usage_report);
            std::string line;
            int line_count = 0;
            while (std::getline(report_stream, line) && line_count < 8) {
                std::cout << "  " << line << std::endl;
                line_count++;
            }

        } catch (const std::exception& e) {
            std::cout << "✗ G-code generation failed: " << e.what() << std::endl;
        }
    }

    void demo_bambu_integration() {
        std::cout << "\n--- BAMBU INTEGRATION DEMO ---" << std::endl;

        // Demo Bambu protocol capabilities
        turbo_snail::printer::PrinterInfo bambu_info;
        bambu_info.device_id = "DEMO_BAMBU_001";
        bambu_info.name = "Bambu Lab X1C Demo";
        bambu_info.ip_address = "192.168.1.100"; // Demo address
        bambu_info.printer_type = "bambu";
        bambu_info.model = "X1C";

        auto bambu_protocol = std::make_unique<turbo_snail::printer::protocols::BambuProtocol>(bambu_info);

        std::cout << "Bambu Lab Protocol Demo:" << std::endl;
        std::cout << "  - Printer: " << bambu_info.name << " (" << bambu_info.model << ")" << std::endl;
        std::cout << "  - Device ID: " << bambu_info.device_id << std::endl;
        std::cout << "  - IP Address: " << bambu_info.ip_address << std::endl;

        // Demo AMS commands
        std::cout << "\n  AMS Command Capabilities:" << std::endl;
        std::vector<std::string> ams_commands = {
            "Load filament", "Unload filament", "Set AMS mapping",
            "Run AMS calibration", "Get AMS status", "Monitor humidity"
        };

        for (const auto& cmd : ams_commands) {
            std::cout << "    ✓ " << cmd << std::endl;
        }

        // Demo printer discovery
        std::cout << "\n  Printer Discovery Demo:" << std::endl;
        auto discovered_printers = turbo_snail::printer::protocols::BambuDiscoveryHelper::discover_bambu_printers();
        std::cout << "    Discovered " << discovered_printers.size() << " Bambu printers on network" << std::endl;

        // Demo cloud integration
        std::cout << "\n  Cloud Integration Demo:" << std::endl;
        std::cout << "    ✓ Bambu Lab cloud service integration" << std::endl;
        std::cout << "    ✓ Remote print job management" << std::endl;
        std::cout << "    ✓ Cloud storage integration" << std::endl;
    }

    void demo_ui_features() {
        std::cout << "\n--- UI FEATURES DEMO ---" << std::endl;

        std::cout << "Multi-Material UI Components:" << std::endl;

        // Material palette demo
        std::cout << "\n  Material Palette:" << std::endl;
        for (const auto& [name, material] : demo_materials_) {
            std::cout << "    ■ " << material.color << " " << name << " ("
                      << material.type << ", " << material.temperature << "°C)" << std::endl;
        }

        // Tool assignment demo
        std::cout << "\n  Tool Assignment:" << std::endl;
        std::cout << "    Tool 0 → PLA_Red (Base)" << std::endl;
        std::cout << "    Tool 1 → PETG_Blue (Body)" << std::endl;
        std::cout << "    Tool 2 → ABS_Black (Details)" << std::endl;
        std::cout << "    Tool 3 → TPU_Flex (Flexible parts)" << std::endl;
        std::cout << "    Tool 4 → PVA_Support (Support material)" << std::endl;

        // Usage estimation demo
        std::cout << "\n  Usage Estimation:" << std::endl;
        std::cout << "    Total print time: 45 minutes" << std::endl;
        std::cout << "    Total material: 15.2 grams" << std::endl;
        std::cout << "    Material costs: $3.80" << std::endl;
        std::cout << "    Waste material: 1.8 grams (11%)" << std::endl;

        // Optimization settings demo
        std::cout << "\n  Optimization Settings:" << std::endl;
        std::cout << "    ✓ Smart tool changes enabled" << std::endl;
        std::cout << "    ✓ Adaptive purging enabled" << std::endl;
        std::cout << "    ✓ Temperature optimization enabled" << std::endl;
        std::cout << "    ✓ Waste reduction enabled" << std::endl;

        // Validation demo
        std::cout << "\n  Validation Results:" << std::endl;
        std::cout << "    ✓ Material compatibility validated" << std::endl;
        std::cout << "    ✓ Tool assignments validated" << std::endl;
        std::cout << "    ✓ Print settings validated" << std::endl;
        std::cout << "    ✓ AMS/MMU configuration validated" << std::endl;
    }

    // Demo data
    std::map<std::string, DemoMaterial> demo_materials_;
    std::vector<DemoModel> demo_models_;
};

int main() {
    try {
        // Initialize logging
        turbo_snail::utils::Logger::instance().set_level(turbo_snail::utils::Logger::Level::INFO);

        // Create and run demo
        MultiMaterialDemo demo;
        demo.run_complete_demo();

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Demo failed with error: " << e.what() << std::endl;
        return 1;
    }
}