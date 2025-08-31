#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <chrono>
#include <QtCore/QObject>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>

namespace mako {
namespace materials {

/**
 * @brief Filament color with finish options
 */
struct FilamentColor {
    std::string color_name = "Natural";
    std::string color_code = "#F5F5DC";        // HTML color code
    std::string hex_code = "F5F5DC";           // 6-digit hex
    
    // RGB values
    int red = 245;
    int green = 245; 
    int blue = 220;
    
    // Color properties
    bool is_transparent = false;
    bool is_metallic = false;
    bool is_glow_in_dark = false;
    bool is_conductive = false;
    bool is_wood_filled = false;
    bool is_carbon_filled = false;
    
    // Finish types
    enum class Finish {
        MATTE,
        GLOSSY,
        SATIN,
        TEXTURED,
        SMOOTH,
        METALLIC,
        PEARL,
        SILK
    } finish = Finish::MATTE;
    
    // Special properties
    double opacity = 1.0;                      // 0.0 = transparent, 1.0 = opaque
    double gloss_level = 0.3;                  // 0.0 = matte, 1.0 = mirror
    std::string pantone_code = "";             // Pantone color matching
    std::string ral_code = "";                 // RAL color standard
};

/**
 * @brief Comprehensive filament specification from manufacturers
 */
struct FilamentSpec {
    // Basic identification
    std::string material_id;                   // Unique identifier
    std::string manufacturer = "Generic";
    std::string brand_name = "";               // Product line name
    std::string product_name = "";             // Specific product name
    std::string material_type = "PLA";         // PLA, ABS, PETG, etc.
    std::string sku = "";                      // Manufacturer SKU
    std::string barcode = "";                  // Product barcode
    
    // Physical properties
    double diameter = 1.75;                    // mm (1.75 or 3.0)
    double density = 1.25;                     // g/cm³
    double tolerance = 0.02;                   // ±mm diameter tolerance
    double weight_per_spool = 1000.0;          // grams
    double length_per_spool = 0.0;             // meters (calculated)
    
    // Thermal properties  
    double glass_transition_temp = 60.0;       // °C
    double melting_point = 0.0;                // °C
    double heat_deflection_temp = 0.0;         // °C
    double max_service_temp = 0.0;             // °C
    
    // Print settings (manufacturer recommended)
    double nozzle_temp_min = 190.0;            // °C
    double nozzle_temp_max = 220.0;            // °C
    double nozzle_temp_optimal = 210.0;        // °C
    double bed_temp_min = 50.0;                // °C  
    double bed_temp_max = 70.0;                // °C
    double bed_temp_optimal = 60.0;            // °C
    double chamber_temp_max = 0.0;             // °C (0 = no chamber needed)
    
    // Speed and flow settings
    double print_speed_max = 60.0;             // mm/s
    double first_layer_speed = 30.0;           // mm/s
    double flow_multiplier = 1.0;              // Flow rate adjustment
    double linear_advance_k = 0.05;            // K-factor
    
    // Cooling settings
    double fan_speed_min = 50.0;               // % minimum fan speed
    double fan_speed_max = 100.0;              // % maximum fan speed
    double bridge_fan_speed = 100.0;           // % fan speed for bridges
    int min_layer_time = 10;                   // seconds
    
    // Retraction settings
    double retraction_distance = 2.0;          // mm
    double retraction_speed = 40.0;            // mm/s
    double z_lift = 0.0;                       // mm
    
    // Material properties
    double shore_hardness = 0.0;               // Shore D hardness
    double tensile_strength = 0.0;             // MPa
    double flexural_strength = 0.0;            // MPa
    double impact_strength = 0.0;              // kJ/m²
    double elongation_at_break = 0.0;          // %
    
    // Chemical properties
    bool food_safe = false;
    bool uv_resistant = false;
    bool chemical_resistant = false;
    bool flame_retardant = false;
    std::vector<std::string> certifications;   // FDA, NSF, UL, etc.
    
    // Environmental
    bool recyclable = true;
    bool biodegradable = false;
    std::vector<std::string> disposal_methods;
    double carbon_footprint = 0.0;            // kg CO2 per kg
    
    // Color and finish
    FilamentColor color;
    
    // Compatibility and requirements
    std::vector<std::string> compatible_nozzles;   // Steel, brass, hardened
    bool requires_enclosure = false;
    bool requires_heated_chamber = false;
    bool requires_adhesion_aid = false;
    std::vector<std::string> bed_adhesion_aids;    // Glue, hairspray, etc.
    
    // Storage requirements
    double max_storage_humidity = 60.0;        // %RH
    double max_storage_temp = 25.0;            // °C
    bool hygroscopic = true;                   // Absorbs moisture
    int drying_temp = 40;                      // °C for drying
    int drying_time_hours = 8;                 // Hours to dry
    
    // Pricing and availability
    double price_per_kg = 25.0;                // USD per kg
    std::string availability_region = "Global";
    std::string purchase_url = "";
    std::vector<std::string> distributors;
    
    // Metadata
    std::string data_source = "Manufacturer";  // Source of specification
    std::string date_updated = "";             // ISO date string
    std::string specification_version = "1.0";
    std::string notes = "";
    bool verified_data = false;                // Community verified
    double user_rating = 0.0;                 // 0-5 stars
    int user_reviews_count = 0;
};

/**
 * @brief AMS (Automatic Material System) slot information
 */
struct AMSSlot {
    int slot_index = 0;                        // 0-3 for standard AMS
    bool has_filament = false;
    FilamentSpec loaded_filament;
    
    // Sensor readings
    double current_humidity = 0.0;             // %RH
    double temperature = 25.0;                 // °C
    double remaining_weight = 0.0;             // grams (estimated)
    double remaining_length = 0.0;             // meters (estimated)
    
    // RFID/NFC data (if available)
    std::string rfid_uid = "";
    bool rfid_detected = false;
    std::string manufacturer_code = "";
    std::string material_code = "";
    std::string color_code = "";
    std::string production_date = "";
    std::string expiry_date = "";
    
    // Status
    bool is_loaded_correctly = true;
    bool needs_drying = false;
    std::string status_message = "Ready";
    std::chrono::system_clock::time_point last_used;
    
    // Usage statistics
    double total_extruded_length = 0.0;        // meters
    double total_print_time_hours = 0.0;       // hours
    int successful_prints = 0;
    int failed_prints = 0;
};

/**
 * @brief Multi-material system state
 */
struct MultiMaterialSystem {
    std::string system_type = "none";          // "ams", "mmu2s", "ercf", etc.
    int total_slots = 0;
    std::vector<AMSSlot> slots;
    
    // System sensors
    double ambient_humidity = 0.0;             // %RH
    double ambient_temperature = 25.0;         // °C
    bool desiccant_active = false;
    double desiccant_remaining = 100.0;        // % remaining
    
    // System status
    bool system_online = false;
    std::string system_firmware = "";
    std::string last_error = "";
    std::chrono::system_clock::time_point last_maintenance;
    
    // Configuration
    bool auto_material_detection = true;
    bool humidity_monitoring = true;
    bool automatic_drying = false;
    int target_humidity = 15;                  // %RH target
    bool purge_optimization = true;
    double purge_volume_multiplier = 1.0;
};

/**
 * @brief Comprehensive filament database with web integration
 */
class FilamentDatabase : public QObject {
    Q_OBJECT
    
private:
    std::vector<FilamentSpec> filaments_;
    std::unordered_map<std::string, FilamentSpec> filament_lookup_;
    
    // Web integration
    QNetworkAccessManager* network_manager_;
    std::string database_url_ = "https://filamentdb.com/api/v1/";
    std::string api_key_ = "";
    
    // Local cache
    std::string cache_directory_ = "filament_cache/";
    std::chrono::hours cache_expiry_time_{24}; // 24 hours
    
    // Manufacturer endpoints
    std::unordered_map<std::string, std::string> manufacturer_apis_;
    
public:
    FilamentDatabase(QObject* parent = nullptr);
    ~FilamentDatabase();
    
    /**
     * @brief Initialize database with local and web sources
     */
    bool initialize();
    
    /**
     * @brief Search filaments by criteria
     */
    std::vector<FilamentSpec> searchFilaments(const std::string& material_type = "",
                                            const std::string& manufacturer = "",
                                            const std::string& color = "",
                                            double min_temp = 0,
                                            double max_temp = 500) const;
    
    /**
     * @brief Get filament by ID
     */
    const FilamentSpec* getFilament(const std::string& material_id) const;
    
    /**
     * @brief Get all manufacturers
     */
    std::vector<std::string> getManufacturers() const;
    
    /**
     * @brief Get material types
     */
    std::vector<std::string> getMaterialTypes() const;
    
    /**
     * @brief Get available colors for material type
     */
    std::vector<FilamentColor> getAvailableColors(const std::string& material_type = "") const;
    
    /**
     * @brief Add custom filament specification
     */
    void addCustomFilament(const FilamentSpec& filament);
    
    /**
     * @brief Update filament data from web
     */
    void updateFromWeb(const std::string& manufacturer = "");
    
    /**
     * @brief Get recommended settings for printer/material combination
     */
    std::unordered_map<std::string, double> getRecommendedSettings(
        const FilamentSpec& filament,
        const std::string& printer_profile) const;
    
    /**
     * @brief Import filament profile from file
     */
    bool importProfile(const std::string& file_path);
    
    /**
     * @brief Export filament profile to file
     */
    bool exportProfile(const std::string& material_id, const std::string& file_path) const;

signals:
    void databaseUpdated();
    void updateProgress(int percentage);
    void updateError(const QString& error);

public slots:
    void onWebUpdateFinished();
    void onWebUpdateError(QNetworkReply::NetworkError error);

private:
    void loadLocalDatabase();
    void loadManufacturerAPIs();
    void cacheFilamentData(const FilamentSpec& filament);
    FilamentSpec* loadFromCache(const std::string& material_id);
    bool isCacheValid(const std::string& cache_file) const;
    
    void parseManufacturerData(const std::string& manufacturer, const QByteArray& data);
    FilamentSpec parseFilamentJSON(const QByteArray& json_data);
    
    void loadBuiltInDatabase();
    void createCommonFilaments();
    void createPrusaFilaments();
    void createPolymakerFilaments();
    void createElegooFilaments();
    void createBambuLabFilaments();
    void createHatchboxFilaments();
    void createeSUNFilaments();
};

/**
 * @brief Material management system
 */
class MaterialManager : public QObject {
    Q_OBJECT
    
private:
    FilamentDatabase* database_;
    MultiMaterialSystem mmu_system_;
    
    // Current selections
    std::vector<std::string> selected_materials_;  // Per extruder
    FilamentSpec primary_material_;
    
    // Print job material tracking
    std::unordered_map<int, double> material_usage_; // Extruder -> volume mm³
    double total_material_cost_ = 0.0;
    double total_material_weight_ = 0.0;
    
public:
    MaterialManager(QObject* parent = nullptr);
    
    /**
     * @brief Set material for extruder
     */
    void setExtruderMaterial(int extruder_index, const std::string& material_id);
    
    /**
     * @brief Get material for extruder
     */
    const FilamentSpec* getExtruderMaterial(int extruder_index) const;
    
    /**
     * @brief Initialize multi-material system
     */
    void initializeMMU(const std::string& system_type, int num_slots);
    
    /**
     * @brief Update AMS slot information
     */
    void updateAMSSlot(int slot_index, const AMSSlot& slot_data);
    
    /**
     * @brief Get AMS system status
     */
    const MultiMaterialSystem& getMMUStatus() const { return mmu_system_; }
    
    /**
     * @brief Calculate material usage for print job
     */
    void calculateMaterialUsage(const std::vector<double>& extruder_volumes);
    
    /**
     * @brief Get print cost estimate
     */
    double getPrintCostEstimate() const { return total_material_cost_; }
    
    /**
     * @brief Get database reference
     */
    FilamentDatabase* getDatabase() { return database_; }
    
    /**
     * @brief Automatic material detection via RFID/barcode
     */
    void detectMaterial(int slot_index, const std::string& rfid_data);
    
    /**
     * @brief Check if material needs drying
     */
    bool materialNeedsDrying(const FilamentSpec& material, double current_humidity) const;
    
    /**
     * @brief Get drying recommendations
     */
    std::pair<int, int> getDryingParameters(const FilamentSpec& material) const; // temp, hours

signals:
    void materialChanged(int extruder_index, const QString& material_id);
    void amsStatusUpdated();
    void materialUsageCalculated();
    void materialNeedsDrying(int slot_index);
    void materialDetected(int slot_index, const QString& material_id);
};

/**
 * @brief Color palette management
 */
class ColorPalette {
public:
    /**
     * @brief Generate comprehensive color palette
     */
    static std::vector<FilamentColor> generateStandardPalette();
    
    /**
     * @brief Generate transition colors between two colors
     */
    static std::vector<FilamentColor> generateTransitionColors(
        const FilamentColor& start_color, 
        const FilamentColor& end_color, 
        int steps = 5);
    
    /**
     * @brief Get colors for specific finish type
     */
    static std::vector<FilamentColor> getColorsWithFinish(FilamentColor::Finish finish);
    
    /**
     * @brief Find closest color match
     */
    static FilamentColor findClosestColor(int red, int green, int blue);
    
    /**
     * @brief Convert color formats
     */
    static std::string rgbToHex(int red, int green, int blue);
    static std::tuple<int, int, int> hexToRgb(const std::string& hex);
    static std::string colorToCSS(const FilamentColor& color);
    
private:
    static std::vector<FilamentColor> standard_colors_;
    static void initializeStandardColors();
};

} // namespace materials
} // namespace mako