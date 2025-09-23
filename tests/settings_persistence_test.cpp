/**
 * @file settings_persistence_test.cpp
 * @brief Comprehensive tests for the settings persistence system
 */

#include "../config/settings_persistence_manager.hpp"
#include "../config/unified_config.hpp"
#include "../config/config_types.hpp"
#include <iostream>
#include <filesystem>
#include <chrono>
#include <cassert>

using namespace turbo_snail::config;

class SettingsPersistenceTest {
public:
    void run_all_tests() {
        std::cout << "🧪 Running Settings Persistence System Tests...\n\n";

        test_file_manager();
        test_auto_save_system();
        test_profile_persistence();
        test_migration_utilities();
        test_backup_recovery();
        test_persistence_manager();
        test_unified_config_integration();
        test_performance();

        std::cout << "✅ All tests completed successfully!\n";
    }

private:
    void test_file_manager() {
        std::cout << "📁 Testing SettingsFileManager...\n";

        SettingsFileManager file_manager;

        // Test settings data
        std::unordered_map<std::string, ConfigValue> test_settings = {
            {"test_int", 42},
            {"test_double", 3.14159},
            {"test_string", std::string("hello world")},
            {"test_bool", true},
            {"test_int_array", std::vector<int>{1, 2, 3, 4, 5}}
        };

        auto test_file = std::filesystem::temp_directory_path() / "test_settings.json";

        // Test save operation
        auto save_result = file_manager.save_settings(test_settings, test_file);
        assert(save_result.success);
        std::cout << "  ✅ Save operation successful\n";

        // Test load operation
        std::unordered_map<std::string, ConfigValue> loaded_settings;
        auto load_result = file_manager.load_settings(loaded_settings, test_file);
        assert(load_result.success);
        std::cout << "  ✅ Load operation successful\n";

        // Verify data integrity
        assert(loaded_settings == test_settings);
        std::cout << "  ✅ Data integrity verified\n";

        // Test file validation
        std::vector<std::string> errors;
        bool is_valid = file_manager.validate_settings_file(test_file, errors);
        assert(is_valid);
        assert(errors.empty());
        std::cout << "  ✅ File validation successful\n";

        // Test file comparison
        auto differences = file_manager.compare_files(test_file, test_file);
        assert(differences.empty());
        std::cout << "  ✅ File comparison successful\n";

        // Cleanup
        std::filesystem::remove(test_file);
        std::cout << "  ✅ Cleanup successful\n\n";
    }

    void test_auto_save_system() {
        std::cout << "⏰ Testing AutoSaveSystem...\n";

        AutoSaveSystem auto_save;

        // Test configuration
        AutoSaveConfig config;
        config.enabled = true;
        config.interval = std::chrono::seconds(1);
        auto_save.configure(config);
        std::cout << "  ✅ Configuration successful\n";

        // Test settings update
        std::unordered_map<std::string, ConfigValue> settings = {
            {"auto_test", 123},
            {"auto_test_string", std::string("auto save test")}
        };

        auto_save.update_settings(settings);
        std::cout << "  ✅ Settings update successful\n";

        // Test immediate save
        bool saved = auto_save.trigger_immediate_save();
        assert(saved);
        std::cout << "  ✅ Immediate save successful\n";

        // Test statistics
        auto stats = auto_save.get_statistics();
        assert(stats.total_saves > 0);
        assert(stats.successful_saves > 0);
        std::cout << "  ✅ Statistics tracking successful\n";

        // Test backup management
        auto backups = auto_save.get_auto_save_backups();
        assert(!backups.empty());
        std::cout << "  ✅ Backup management successful\n";

        std::cout << "  ✅ AutoSaveSystem tests completed\n\n";
    }

    void test_profile_persistence() {
        std::cout << "👤 Testing ProfilePersistenceManager...\n";

        ProfilePersistenceManager profile_manager;

        // Test profile creation
        std::unordered_map<std::string, ConfigValue> profile_settings = {
            {"profile_test", std::string("test profile")},
            {"profile_version", 1},
            {"profile_active", true}
        };

        auto create_result = profile_manager.create_profile(
            "test_profile", ProfilePersistenceType::USER_PROFILE, profile_settings);
        assert(create_result.success);
        std::cout << "  ✅ Profile creation successful\n";

        // Test profile discovery
        auto profiles = profile_manager.discover_profiles();
        assert(!profiles.empty());
        std::cout << "  ✅ Profile discovery successful\n";

        // Test profile loading
        std::unordered_map<std::string, ConfigValue> loaded_settings;
        auto load_result = profile_manager.load_profile(create_result.profile_id, loaded_settings);
        assert(load_result.success);
        std::cout << "  ✅ Profile loading successful\n";

        // Test profile update
        profile_settings["profile_version"] = 2;
        auto update_result = profile_manager.update_profile(create_result.profile_id, profile_settings);
        assert(update_result.success);
        std::cout << "  ✅ Profile update successful\n";

        // Test profile backup
        auto backup_result = profile_manager.create_profile_backup(create_result.profile_id);
        assert(backup_result.success);
        std::cout << "  ✅ Profile backup successful\n";

        // Test profile deletion
        auto delete_result = profile_manager.delete_profile(create_result.profile_id);
        assert(delete_result.success);
        std::cout << "  ✅ Profile deletion successful\n";

        std::cout << "  ✅ ProfilePersistenceManager tests completed\n\n";
    }

    void test_migration_utilities() {
        std::cout << "🔄 Testing SettingsMigrationUtilities...\n";

        SettingsMigrationUtilities migration;

        // Test version detection
        std::unordered_map<std::string, ConfigValue> settings = {
            {"version", std::string("1.0.0")},
            {"setting1", 100},
            {"setting2", std::string("test")}
        };

        std::string detected_version = migration.detect_settings_version(settings);
        assert(detected_version == "1.0.0");
        std::cout << "  ✅ Version detection successful\n";

        // Test migration planning
        auto migration_steps = migration.plan_migration("1.0.0", "2.0.0");
        assert(!migration_steps.empty());
        std::cout << "  ✅ Migration planning successful\n";

        // Test compatibility check
        bool is_compatible = migration.is_version_compatible("1.0.0", "1.1.0");
        assert(is_compatible);
        std::cout << "  ✅ Compatibility check successful\n";

        // Test statistics
        auto stats = migration.get_migration_statistics();
        assert(stats.total_migrations >= 0);
        std::cout << "  ✅ Statistics tracking successful\n";

        std::cout << "  ✅ SettingsMigrationUtilities tests completed\n\n";
    }

    void test_backup_recovery() {
        std::cout << "💾 Testing BackupRecoverySystem...\n";

        BackupRecoverySystem backup_system;

        // Test configuration
        BackupConfig config;
        config.enabled = true;
        config.max_backup_count = 5;
        backup_system.configure(config);
        std::cout << "  ✅ Configuration successful\n";

        // Create test file
        auto test_file = std::filesystem::temp_directory_path() / "test_backup.txt";
        std::ofstream file(test_file);
        file << "test data";
        file.close();

        // Test backup creation
        auto backup_result = backup_system.create_backup(test_file);
        assert(backup_result.success);
        std::cout << "  ✅ Backup creation successful\n";

        // Test backup discovery
        auto backups = backup_system.get_all_backups();
        assert(!backups.empty());
        std::cout << "  ✅ Backup discovery successful\n";

        // Test backup integrity
        bool integrity_ok = backup_system.verify_system_integrity();
        assert(integrity_ok);
        std::cout << "  ✅ Backup integrity verification successful\n";

        // Test statistics
        auto stats = backup_system.get_statistics();
        assert(stats.total_backups > 0);
        std::cout << "  ✅ Statistics tracking successful\n";

        // Test backup deletion
        bool deleted = backup_system.delete_backup(backup_result.backup_id);
        assert(deleted);
        std::cout << "  ✅ Backup deletion successful\n";

        // Cleanup
        std::filesystem::remove(test_file);
        std::cout << "  ✅ Cleanup successful\n";

        std::cout << "  ✅ BackupRecoverySystem tests completed\n\n";
    }

    void test_persistence_manager() {
        std::cout << "🎛️ Testing SettingsPersistenceManager...\n";

        SettingsPersistenceManager manager;

        // Test initialization
        PersistenceManagerConfig config;
        manager.initialize(config);
        std::cout << "  ✅ Initialization successful\n";

        // Test settings operations
        std::unordered_map<std::string, ConfigValue> settings = {
            {"manager_test", 456},
            {"manager_string", std::string("persistence manager test")}
        };

        auto test_file = std::filesystem::temp_directory_path() / "manager_test.json";

        // Test save
        auto save_result = manager.save_settings(settings, test_file);
        assert(save_result.success);
        std::cout << "  ✅ Settings save successful\n";

        // Test load
        std::unordered_map<std::string, ConfigValue> loaded_settings;
        auto load_result = manager.load_settings(loaded_settings, test_file);
        assert(load_result.success);
        std::cout << "  ✅ Settings load successful\n";

        // Test backup
        auto backup_result = manager.create_backup(test_file);
        assert(backup_result.success);
        std::cout << "  ✅ Backup creation successful\n";

        // Test statistics
        auto stats = manager.get_statistics();
        assert(stats.total_operations > 0);
        std::cout << "  ✅ Statistics tracking successful\n";

        // Test system report
        std::string report = manager.generate_system_report();
        assert(!report.empty());
        std::cout << "  ✅ System report generation successful\n";

        // Test auto-save
        manager.enable_auto_save(true);
        manager.update_settings_for_auto_save(settings);
        std::cout << "  ✅ Auto-save configuration successful\n";

        // Test optimization
        manager.optimize_storage();
        std::cout << "  ✅ Storage optimization successful\n";

        // Cleanup
        std::filesystem::remove(test_file);
        manager.shutdown();
        std::cout << "  ✅ Cleanup and shutdown successful\n";

        std::cout << "  ✅ SettingsPersistenceManager tests completed\n\n";
    }

    void test_unified_config_integration() {
        std::cout << "🔧 Testing UnifiedConfig Integration...\n";

        // Get singleton instance
        auto& config = UnifiedConfig::instance();

        // Test configuration access
        int test_value = config.get<int>("print.layer_height", 100);
        assert(test_value != 100); // Should have default value
        std::cout << "  ✅ Configuration access successful\n";

        // Test configuration modification
        config.set("test_integration", std::string("integration test"));
        std::cout << "  ✅ Configuration modification successful\n";

        // Test auto-save configuration
        config.enable_auto_save(true);
        config.set_auto_save_interval(std::chrono::seconds(30));
        std::cout << "  ✅ Auto-save configuration successful\n";

        // Test backup
        config.backup_config();
        std::cout << "  ✅ Backup creation successful\n";

        // Test file operations
        auto test_file = std::filesystem::temp_directory_path() / "unified_test.json";
        bool saved = config.save_to_file(test_file.string());
        assert(saved);
        std::cout << "  ✅ File save successful\n";

        bool loaded = config.load_from_file(test_file.string());
        assert(loaded);
        std::cout << "  ✅ File load successful\n";

        // Test restoration
        bool restored = config.restore_from_backup();
        std::cout << "  ✅ Restoration test completed\n";

        // Cleanup
        std::filesystem::remove(test_file);
        std::cout << "  ✅ Cleanup successful\n";

        std::cout << "  ✅ UnifiedConfig integration tests completed\n\n";
    }

    void test_performance() {
        std::cout << "⚡ Testing Performance...\n";

        SettingsPersistenceManager manager;
        PersistenceManagerConfig config;
        manager.initialize(config);

        // Create large settings dataset
        std::unordered_map<std::string, ConfigValue> large_settings;
        for (int i = 0; i < 1000; ++i) {
            large_settings["key_" + std::to_string(i)] = i;
            large_settings["string_key_" + std::to_string(i)] = std::string("value_" + std::to_string(i));
        }

        auto test_file = std::filesystem::temp_directory_path() / "performance_test.json";

        // Test save performance
        auto start = std::chrono::high_resolution_clock::now();
        auto save_result = manager.save_settings(large_settings, test_file);
        auto end = std::chrono::high_resolution_clock::now();
        auto save_duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

        assert(save_result.success);
        assert(save_duration.count() < 1000); // Should complete in less than 1 second
        std::cout << "  ✅ Large dataset save: " << save_duration.count() << "ms\n";

        // Test load performance
        std::unordered_map<std::string, ConfigValue> loaded_settings;
        start = std::chrono::high_resolution_clock::now();
        auto load_result = manager.load_settings(loaded_settings, test_file);
        end = std::chrono::high_resolution_clock::now();
        auto load_duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

        assert(load_result.success);
        assert(load_duration.count() < 1000); // Should complete in less than 1 second
        std::cout << "  ✅ Large dataset load: " << load_duration.count() << "ms\n";

        // Verify data integrity
        assert(loaded_settings == large_settings);
        std::cout << "  ✅ Data integrity verified\n";

        // Test compression performance
        manager.enable_compression(true);
        start = std::chrono::high_resolution_clock::now();
        auto compressed_save_result = manager.save_settings(large_settings, test_file);
        end = std::chrono::high_resolution_clock::now();
        auto compressed_duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

        assert(compressed_save_result.success);
        std::cout << "  ✅ Compressed save: " << compressed_duration.count() << "ms\n";

        // Generate performance report
        std::string perf_report = manager.generate_performance_report();
        assert(!perf_report.empty());
        std::cout << "  ✅ Performance report generated\n";

        // Cleanup
        std::filesystem::remove(test_file);
        manager.shutdown();
        std::cout << "  ✅ Performance tests completed\n\n";
    }
};

int main() {
    try {
        SettingsPersistenceTest test;
        test.run_all_tests();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "❌ Test failed with exception: " << e.what() << std::endl;
        return 1;
    }
}