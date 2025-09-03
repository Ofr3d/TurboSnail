#include "profile_manager.hpp"
#include "../../utils/logging.hpp"

namespace mako::settings {

void ProfileManager::create_default_print_profiles() {
    utils::Logger::instance().info("Creating default print profiles");
    
    // ULTRA FINE QUALITY (0.1mm layers)
    {
        auto profile = std::make_shared<Profile>();
        profile->info.name = "ultra_fine_quality";
        profile->info.display_name = "Ultra Fine Quality";
        profile->info.description = "Highest quality settings for detailed prints (0.1mm layers)";
        profile->info.type = ProfileType::PRINT;
        profile->info.is_system = true;
        profile->info.author = "MakoSlicer";
        profile->info.version = "1.0";
        
        // Quality settings
        profile->settings["layer_height"] = 0.1;
        profile->settings["first_layer_height"] = 0.15;
        profile->settings["line_width"] = 0.4;
        profile->settings["wall_loops"] = 3;
        profile->settings["top_shell_layers"] = 5;
        profile->settings["bottom_shell_layers"] = 5;
        
        // Speed settings (slower for quality)
        profile->settings["outer_wall_speed"] = 20.0;
        profile->settings["inner_wall_speed"] = 30.0;
        profile->settings["sparse_infill_speed"] = 40.0;
        profile->settings["first_layer_speed"] = 15.0;
        profile->settings["travel_speed"] = 100.0;
        
        // Infill
        profile->settings["sparse_infill_density"] = 20.0;
        profile->settings["sparse_infill_pattern"] = std::string("gyroid");
        profile->settings["top_surface_pattern"] = std::string("monotonic");
        
        // Advanced quality features
        profile->settings["enable_variable_line_width"] = true;
        profile->settings["adaptive_layer_height"] = false; // Keep consistent for ultra-fine
        profile->settings["seam_position"] = std::string("rear");
        
        profiles_[ProfileType::PRINT]["ultra_fine_quality"] = profile;
    }
    
    // FINE QUALITY (0.15mm layers)  
    {
        auto profile = std::make_shared<Profile>();
        profile->info.name = "fine_quality";
        profile->info.display_name = "Fine Quality";
        profile->info.description = "High quality settings for detailed prints (0.15mm layers)";
        profile->info.type = ProfileType::PRINT;
        profile->info.is_system = true;
        profile->info.author = "MakoSlicer";
        
        profile->settings["layer_height"] = 0.15;
        profile->settings["first_layer_height"] = 0.2;
        profile->settings["line_width"] = 0.42;
        profile->settings["wall_loops"] = 3;
        profile->settings["top_shell_layers"] = 4;
        profile->settings["bottom_shell_layers"] = 4;
        
        profile->settings["outer_wall_speed"] = 30.0;
        profile->settings["inner_wall_speed"] = 50.0;
        profile->settings["sparse_infill_speed"] = 70.0;
        profile->settings["first_layer_speed"] = 20.0;
        
        profile->settings["sparse_infill_density"] = 18.0;
        profile->settings["sparse_infill_pattern"] = std::string("honeycomb");
        
        profiles_[ProfileType::PRINT]["fine_quality"] = profile;
    }
    
    // STANDARD QUALITY (0.2mm layers)
    {
        auto profile = std::make_shared<Profile>();
        profile->info.name = "standard_quality";  
        profile->info.display_name = "Standard Quality";
        profile->info.description = "Balanced quality and speed (0.2mm layers)";
        profile->info.type = ProfileType::PRINT;
        profile->info.is_system = true;
        profile->info.author = "MakoSlicer";
        
        profile->settings["layer_height"] = 0.2;
        profile->settings["first_layer_height"] = 0.28;
        profile->settings["line_width"] = 0.45;
        profile->settings["wall_loops"] = 2;
        profile->settings["top_shell_layers"] = 3;
        profile->settings["bottom_shell_layers"] = 3;
        
        profile->settings["outer_wall_speed"] = 40.0;
        profile->settings["inner_wall_speed"] = 80.0;
        profile->settings["sparse_infill_speed"] = 100.0;
        profile->settings["first_layer_speed"] = 20.0;
        
        profile->settings["sparse_infill_density"] = 15.0;
        profile->settings["sparse_infill_pattern"] = std::string("honeycomb");
        
        // Enable our advanced features
        profile->settings["enable_tsinghua_pathfinding"] = true; // 78% speed improvement
        profile->settings["adaptive_width_distribution"] = true;  // Variable width
        
        profiles_[ProfileType::PRINT]["standard_quality"] = profile;
    }
    
    // FAST PRINT (0.28mm layers)
    {
        auto profile = std::make_shared<Profile>();
        profile->info.name = "fast_print";
        profile->info.display_name = "Fast Print"; 
        profile->info.description = "Fast printing for prototypes (0.28mm layers)";
        profile->info.type = ProfileType::PRINT;
        profile->info.is_system = true;
        
        profile->settings["layer_height"] = 0.28;
        profile->settings["first_layer_height"] = 0.3;
        profile->settings["line_width"] = 0.5;
        profile->settings["wall_loops"] = 2;
        profile->settings["top_shell_layers"] = 2;
        profile->settings["bottom_shell_layers"] = 2;
        
        profile->settings["outer_wall_speed"] = 60.0;
        profile->settings["inner_wall_speed"] = 120.0;
        profile->settings["sparse_infill_speed"] = 150.0;
        profile->settings["first_layer_speed"] = 30.0;
        profile->settings["travel_speed"] = 150.0;
        
        profile->settings["sparse_infill_density"] = 10.0;
        profile->settings["sparse_infill_pattern"] = std::string("lightning");
        
        // Enable all speed optimizations
        profile->settings["enable_tsinghua_pathfinding"] = true;
        profile->settings["smart_crossing_elimination"] = true;
        
        profiles_[ProfileType::PRINT]["fast_print"] = profile;
    }
    
    // ULTRA FAST (0.3mm+ layers)
    {
        auto profile = std::make_shared<Profile>();
        profile->info.name = "ultra_fast";
        profile->info.display_name = "Ultra Fast";
        profile->info.description = "Maximum speed for rough prototypes (0.3mm layers)"; 
        profile->info.type = ProfileType::PRINT;
        profile->info.is_system = true;
        
        profile->settings["layer_height"] = 0.3;
        profile->settings["line_width"] = 0.6;
        profile->settings["wall_loops"] = 2;
        profile->settings["top_shell_layers"] = 2;
        profile->settings["bottom_shell_layers"] = 2;
        
        profile->settings["outer_wall_speed"] = 80.0;
        profile->settings["inner_wall_speed"] = 150.0;
        profile->settings["sparse_infill_speed"] = 200.0;
        profile->settings["travel_speed"] = 200.0;
        
        profile->settings["sparse_infill_density"] = 8.0;
        profile->settings["sparse_infill_pattern"] = std::string("lightning");
        
        profiles_[ProfileType::PRINT]["ultra_fast"] = profile;
    }
    
    // STRUCTURAL (for functional parts)
    {
        auto profile = std::make_shared<Profile>();
        profile->info.name = "structural";
        profile->info.display_name = "Structural";
        profile->info.description = "Strong parts for mechanical use";
        profile->info.type = ProfileType::PRINT;
        profile->info.is_system = true;
        
        profile->settings["layer_height"] = 0.2;
        profile->settings["line_width"] = 0.45;
        profile->settings["wall_loops"] = 4;  // More walls for strength
        profile->settings["top_shell_layers"] = 5;
        profile->settings["bottom_shell_layers"] = 5;
        
        profile->settings["sparse_infill_density"] = 40.0; // High infill for strength
        profile->settings["sparse_infill_pattern"] = std::string("honeycomb");
        
        // Enable strength analysis
        profile->settings["enable_strength_analysis"] = true;
        profile->settings["target_part_strength"] = 30.0; // 30 MPa target
        
        profiles_[ProfileType::PRINT]["structural"] = profile;
    }
    
    utils::Logger::instance().info("Created " + std::to_string(profiles_[ProfileType::PRINT].size()) + " default print profiles");
}

void ProfileManager::create_default_material_profiles() {
    utils::Logger::instance().info("Creating default material profiles");
    
    // GENERIC PLA
    {
        auto profile = std::make_shared<Profile>();
        profile->info.name = "generic_pla";
        profile->info.display_name = "Generic PLA";
        profile->info.description = "Standard PLA settings for most brands";
        profile->info.type = ProfileType::MATERIAL;
        profile->info.is_system = true;
        
        // Temperatures
        profile->settings["nozzle_temperature_initial_layer"] = 215.0;
        profile->settings["bed_temperature_initial_layer"] = 60.0;
        
        // Material properties (from our polishing work)
        profile->settings["filament_type"] = std::string("PLA");
        profile->settings["filament_density"] = 1.24;
        profile->settings["filament_cost"] = 25.0;
        profile->settings["material_shrinkage_xy"] = 0.002; // 0.2%
        profile->settings["material_shrinkage_z"] = 0.001;  // 0.1%
        
        // Flow settings
        profile->settings["filament_flow_ratio"] = 1.0;
        profile->settings["extruder_steps_per_mm"] = 415.0;
        
        // Cooling
        profile->settings["cooling"] = true;
        profile->settings["min_fan_speed"] = 50.0;
        profile->settings["max_fan_speed"] = 100.0;
        
        // Retraction
        profile->settings["retraction"] = true;
        profile->settings["retract_length"] = 0.8;
        profile->settings["retract_speed"] = 30.0;
        
        profiles_[ProfileType::MATERIAL]["generic_pla"] = profile;
    }
    
    // GENERIC ABS
    {
        auto profile = std::make_shared<Profile>();
        profile->info.name = "generic_abs";
        profile->info.display_name = "Generic ABS";
        profile->info.description = "Standard ABS settings with shrinkage compensation";
        profile->info.type = ProfileType::MATERIAL;
        profile->info.is_system = true;
        
        profile->settings["nozzle_temperature_initial_layer"] = 250.0;
        profile->settings["bed_temperature_initial_layer"] = 80.0;
        
        profile->settings["filament_type"] = std::string("ABS");
        profile->settings["filament_density"] = 1.04;
        profile->settings["material_shrinkage_xy"] = 0.008; // 0.8% - higher than PLA
        profile->settings["material_shrinkage_z"] = 0.003;  // 0.3% - more Z shrinkage
        
        // ABS needs less cooling
        profile->settings["min_fan_speed"] = 0.0;
        profile->settings["max_fan_speed"] = 30.0;
        
        profile->settings["retract_length"] = 1.0; // Slightly more retraction
        
        profiles_[ProfileType::MATERIAL]["generic_abs"] = profile;
    }
    
    // GENERIC PETG
    {
        auto profile = std::make_shared<Profile>();
        profile->info.name = "generic_petg";
        profile->info.display_name = "Generic PETG";
        profile->info.description = "PETG settings with minimal shrinkage";
        profile->info.type = ProfileType::MATERIAL;
        profile->info.is_system = true;
        
        profile->settings["nozzle_temperature_initial_layer"] = 235.0;
        profile->settings["bed_temperature_initial_layer"] = 70.0;
        
        profile->settings["filament_type"] = std::string("PETG");
        profile->settings["filament_density"] = 1.27;
        profile->settings["material_shrinkage_xy"] = 0.004; // 0.4% - moderate
        profile->settings["material_shrinkage_z"] = 0.002;  // 0.2%
        
        profile->settings["min_fan_speed"] = 30.0;
        profile->settings["max_fan_speed"] = 50.0;
        
        profile->settings["retract_length"] = 1.5; // PETG is stringy
        
        profiles_[ProfileType::MATERIAL]["generic_petg"] = profile;
    }
    
    // FLEXIBLE TPU
    {
        auto profile = std::make_shared<Profile>();
        profile->info.name = "flexible_tpu";
        profile->info.display_name = "Flexible TPU";
        profile->info.description = "Flexible filament settings";
        profile->info.type = ProfileType::MATERIAL;
        profile->info.is_system = true;
        
        profile->settings["nozzle_temperature_initial_layer"] = 220.0;
        profile->settings["bed_temperature_initial_layer"] = 50.0;
        
        profile->settings["filament_type"] = std::string("TPU");
        profile->settings["filament_density"] = 1.20;
        profile->settings["material_shrinkage_xy"] = 0.002; // 0.2% - minimal
        profile->settings["material_shrinkage_z"] = 0.001;
        
        // TPU specific settings
        profile->settings["retract_length"] = 0.2; // Minimal retraction
        profile->settings["retract_speed"] = 15.0;  // Slow retraction
        
        profiles_[ProfileType::MATERIAL]["flexible_tpu"] = profile;
    }
    
    utils::Logger::instance().info("Created " + std::to_string(profiles_[ProfileType::MATERIAL].size()) + " default material profiles");
}

void ProfileManager::create_default_printer_profiles() {
    utils::Logger::instance().info("Creating default printer profiles");
    
    // GENERIC CARTESIAN
    {
        auto profile = std::make_shared<Profile>();
        profile->info.name = "generic_cartesian";
        profile->info.display_name = "Generic Cartesian";
        profile->info.description = "Standard cartesian printer (220x220x250mm)";
        profile->info.type = ProfileType::PRINTER;
        profile->info.is_system = true;
        
        // Build volume
        profile->settings["bed_shape_x"] = 220.0;
        profile->settings["bed_shape_y"] = 220.0;
        profile->settings["max_print_height"] = 250.0;
        
        // Machine limits
        profile->settings["machine_max_speed_x"] = 300.0;
        profile->settings["machine_max_speed_y"] = 300.0;
        profile->settings["machine_max_speed_z"] = 12.0;
        profile->settings["machine_max_acceleration_x"] = 3000.0;
        profile->settings["machine_max_acceleration_y"] = 3000.0;
        profile->settings["machine_max_acceleration_z"] = 500.0;
        
        // Extruder
        profile->settings["nozzle_diameter"] = 0.4;
        profile->settings["filament_diameter"] = 1.75;
        
        // Build surface (from our polishing work)
        profile->settings["build_surface_type"] = std::string("pei_smooth");
        profile->settings["build_surface_thickness"] = 0.5;
        profile->settings["custom_z_offset"] = 0.0;
        
        profiles_[ProfileType::PRINTER]["generic_cartesian"] = profile;
    }
    
    // PRUSA I3 MK3S+
    {
        auto profile = std::make_shared<Profile>();
        profile->info.name = "prusa_i3_mk3s_plus";
        profile->info.display_name = "Prusa i3 MK3S+";
        profile->info.description = "Original Prusa i3 MK3S+ settings";
        profile->info.type = ProfileType::PRINTER;
        profile->info.is_system = true;
        
        profile->settings["bed_shape_x"] = 250.0;
        profile->settings["bed_shape_y"] = 210.0;
        profile->settings["max_print_height"] = 210.0;
        
        // Prusa-specific optimizations
        profile->settings["machine_max_speed_x"] = 200.0;
        profile->settings["machine_max_speed_y"] = 200.0;
        profile->settings["machine_max_acceleration_x"] = 1000.0;
        profile->settings["machine_max_acceleration_y"] = 1000.0;
        
        // Prusa features
        profile->settings["pressure_advance"] = 0.0; // Disabled by default
        profile->settings["build_surface_type"] = std::string("pei_textured");
        
        profiles_[ProfileType::PRINTER]["prusa_i3_mk3s_plus"] = profile;
    }
    
    // ENDER 3 V2
    {
        auto profile = std::make_shared<Profile>();
        profile->info.name = "ender_3_v2";
        profile->info.display_name = "Creality Ender 3 V2";
        profile->info.description = "Popular budget printer settings";
        profile->info.type = ProfileType::PRINTER;
        profile->info.is_system = true;
        
        profile->settings["bed_shape_x"] = 220.0;
        profile->settings["bed_shape_y"] = 220.0;
        profile->settings["max_print_height"] = 250.0;
        
        // Conservative settings for budget printer
        profile->settings["machine_max_speed_x"] = 180.0;
        profile->settings["machine_max_speed_y"] = 180.0;
        profile->settings["machine_max_acceleration_x"] = 500.0;
        profile->settings["machine_max_acceleration_y"] = 500.0;
        
        profile->settings["build_surface_type"] = std::string("glass");
        
        profiles_[ProfileType::PRINTER]["ender_3_v2"] = profile;
    }
    
    // BAMBU LAB X1 (high-end example)
    {
        auto profile = std::make_shared<Profile>();
        profile->info.name = "bambu_x1";
        profile->info.display_name = "Bambu Lab X1";
        profile->info.description = "High-speed enclosed printer";
        profile->info.type = ProfileType::PRINTER;
        profile->info.is_system = true;
        
        profile->settings["bed_shape_x"] = 256.0;
        profile->settings["bed_shape_y"] = 256.0;
        profile->settings["max_print_height"] = 256.0;
        
        // High-performance settings
        profile->settings["machine_max_speed_x"] = 500.0;
        profile->settings["machine_max_speed_y"] = 500.0;
        profile->settings["machine_max_acceleration_x"] = 10000.0;
        profile->settings["machine_max_acceleration_y"] = 10000.0;
        
        // Advanced features
        profile->settings["input_shaping_x"] = 50.0;
        profile->settings["input_shaping_y"] = 50.0;
        profile->settings["pressure_advance"] = 0.02;
        profile->settings["chamber_temperature_control"] = true;
        
        profiles_[ProfileType::PRINTER]["bambu_x1"] = profile;
    }
    
    utils::Logger::instance().info("Created " + std::to_string(profiles_[ProfileType::PRINTER].size()) + " default printer profiles");
}

} // namespace mako::settings