#include "profile_manager.hpp"
#include "../../utils/logging.hpp"
#include <filesystem>
#include <algorithm>

namespace mako::settings {

ProfileManager::ProfileManager() {
    utils::Logger::instance().info("Initializing ProfileManager");
}

ProfileManager::~ProfileManager() = default;

bool ProfileManager::initialize(const std::filesystem::path& profiles_directory) {
    profiles_directory_ = profiles_directory;
    
    // Create profiles directory if it doesn't exist
    std::error_code ec;
    std::filesystem::create_directories(profiles_directory_, ec);
    if (ec) {
        utils::Logger::instance().error("Failed to create profiles directory: " + ec.message());
        return false;
    }
    
    utils::Logger::instance().info("Profiles directory: " + profiles_directory_.string());
    
    // Initialize with system profiles
    create_default_print_profiles();
    create_default_material_profiles(); 
    create_default_printer_profiles();
    
    // Scan for user profiles
    return scan_profiles();
}

bool ProfileManager::scan_profiles() {
    utils::Logger::instance().info("Scanning for existing user profiles");
    
    // TODO: Implement directory scanning for user profiles
    // This would scan the profiles directory and load existing INI/JSON files
    
    return true;
}

bool ProfileManager::load_system_profiles() {
    utils::Logger::instance().info("Loading system profiles");
    
    // System profiles are created in-memory by the create_default_*() methods
    // They don't need to be loaded from files
    
    return true;
}

std::vector<std::string> ProfileManager::list_profiles(ProfileType type) {
    std::vector<std::string> names;
    
    if (profiles_.find(type) != profiles_.end()) {
        for (const auto& [name, profile] : profiles_[type]) {
            names.push_back(name);
        }
    }
    
    // Sort alphabetically
    std::sort(names.begin(), names.end());
    
    return names;
}

std::shared_ptr<Profile> ProfileManager::get_profile(const std::string& name, ProfileType type) {
    auto type_it = profiles_.find(type);
    if (type_it == profiles_.end()) {
        return nullptr;
    }
    
    auto profile_it = type_it->second.find(name);
    if (profile_it == type_it->second.end()) {
        return nullptr;
    }
    
    return profile_it->second;
}

bool ProfileManager::create_profile(const std::string& name, ProfileType type, const std::string& parent) {
    utils::Logger::instance().info("Creating new profile: " + name + " (type: " + get_profile_type_string(type) + ")");
    
    auto profile = std::make_shared<Profile>();
    profile->info.name = name;
    profile->info.display_name = name;
    profile->info.type = type;
    profile->info.is_custom = true;
    profile->info.parent_profile = parent;
    profile->info.created = std::chrono::system_clock::now();
    profile->info.modified = profile->info.created;
    
    // If parent specified, inherit settings
    if (!parent.empty()) {
        auto parent_profile = get_profile(parent, type);
        if (parent_profile) {
            profile->settings = parent_profile->settings;
            utils::Logger::instance().info("Inherited settings from parent: " + parent);
        }
    }
    
    profiles_[type][name] = profile;
    return true;
}

bool ProfileManager::save_profile(const Profile& profile) {
    std::filesystem::path file_path = get_profile_path(profile.info.name, profile.info.type);
    return save_profile_to_file(profile, file_path);
}

std::filesystem::path ProfileManager::get_profile_path(const std::string& name, ProfileType type) {
    std::string extension = get_profile_extension(type);
    return profiles_directory_ / (name + extension);
}

std::string ProfileManager::get_profile_extension(ProfileType type) {
    switch (type) {
        case ProfileType::PRINT: return ".print";
        case ProfileType::MATERIAL: return ".filament";
        case ProfileType::PRINTER: return ".printer";
        default: return ".profile";
    }
}

bool ProfileManager::save_profile_to_file(const Profile& profile, const std::filesystem::path& file_path) {
    // Use INI format for now
    return write_ini_format(profile.settings, file_path);
}

bool ProfileManager::load_profile_from_file(const std::filesystem::path& file_path, Profile& profile) {
    // Use INI format for now
    return parse_ini_format(file_path, profile.settings);
}

// Placeholder implementations for remaining methods
bool ProfileManager::validate_profile(Profile& profile) {
    profile.is_valid = true;
    return true;
}

std::vector<std::string> ProfileManager::search_profiles(const std::string& query, ProfileType type) {
    std::vector<std::string> results;
    // TODO: Implement profile search
    return results;
}

bool ProfileManager::import_orca_slicer_profiles(const std::filesystem::path& orca_config_dir) {
    utils::Logger::instance().info("Importing OrcaSlicer profiles from: " + orca_config_dir.string());
    // TODO: Implement OrcaSlicer import
    return false;
}

void ProfileManager::set_profile_change_callback(ProfileChangeCallback callback) {
    change_callback_ = callback;
}

} // namespace mako::settings

// Utility functions implementation
namespace mako::settings::profile_utils {

std::string generate_profile_id() {
    // Simple ID generation
    static int counter = 1;
    return "profile_" + std::to_string(counter++);
}

std::string get_profile_type_string(ProfileType type) {
    switch (type) {
        case ProfileType::PRINT: return "print";
        case ProfileType::MATERIAL: return "material";
        case ProfileType::PRINTER: return "printer";
        default: return "unknown";
    }
}

ProfileType get_profile_type_from_string(const std::string& type_str) {
    if (type_str == "print") return ProfileType::PRINT;
    if (type_str == "material") return ProfileType::MATERIAL;
    if (type_str == "printer") return ProfileType::PRINTER;
    return ProfileType::PRINT; // Default
}

double estimate_print_time(const Profile& print_profile, const Profile& material_profile, double model_volume) {
    // Simplified estimation
    double layer_height = std::get<double>(print_profile.settings.at("layer_height"));
    double infill_speed = std::get<double>(print_profile.settings.at("sparse_infill_speed"));
    
    // Very rough estimation based on volume and speed
    return model_volume / (layer_height * infill_speed) * 0.1; // hours
}

} // namespace mako::settings::profile_utils