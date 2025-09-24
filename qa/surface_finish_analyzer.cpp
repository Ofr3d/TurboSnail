/**
 * @file surface_finish_analyzer.cpp
 * @brief Implementation of surface finish quality assessment system
 *
 * This module implements comprehensive surface finish analysis capabilities including
 * roughness measurement, texture analysis, and surface quality assessment
 * for validating TurboSnail's surface finish quality standards.
 */

#include "surface_finish_analyzer.hpp"
#include "../utils/logging.hpp"
#include "../utils/performance_timer.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <complex>
#include <thread>
#include <random>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace turbo_snail {
namespace quality {

// Initialize global instance
SurfaceFinishAnalyzer g_surface_finish_analyzer;

SurfaceFinishAnalyzer::SurfaceFinishAnalyzer()
    : primary_technology_(SurfaceMeasurementTechnology::CONTACT_PROFILOMETER),
      system_initialized_(false), equipment_calibrated_(false),
      measurement_resolution_um_(1.0), scan_area_coverage_mm2_(100.0),
      cutoff_wavelength_mm_(0.8), evaluation_length_mm_(4.0),
      number_of_sampling_points_(1000) {
    LOG_INFO("Surface finish analyzer initialized");
    load_surface_database("qa_data/surface_finish.db");
}

SurfaceFinishAnalyzer::~SurfaceFinishAnalyzer() {
    // Cleanup resources
}

bool SurfaceFinishAnalyzer::initialize_surface_analysis_system(const std::string& config_file) {
    try {
        LOG_INFO("Initializing surface analysis system from config: " + config_file);

        std::ifstream file(config_file);
        if (!file.is_open()) {
            LOG_ERROR("Cannot open surface analysis config file: " + config_file);
            return false;
        }

        json config;
        file >> config;

        // Load measurement technology configuration
        std::string tech_str = config["primary_technology"];
        if (tech_str == "contact_profilometer") {
            primary_technology_ = SurfaceMeasurementTechnology::CONTACT_PROFILOMETER;
        } else if (tech_str == "optical_interferometry") {
            primary_technology_ = SurfaceMeasurementTechnology::OPTICAL_INTERFEROMETRY;
        } else if (tech_str == "confocal_microscopy") {
            primary_technology_ = SurfaceMeasurementTechnology::CONFOCAL_MICROSCOPY;
        }

        // Load quality standards
        quality_standards_[RoughnessParameter::RA] = config["quality_standards"]["max_ra_um"];
        quality_standards_[RoughnessParameter::RQ] = config["quality_standards"]["max_rq_um"];
        quality_standards_[RoughnessParameter::RZ] = config["quality_standards"]["max_rz_um"];

        // Load measurement parameters
        measurement_resolution_um_ = config["measurement_resolution_um"];
        scan_area_coverage_mm2_ = config["scan_area_coverage_mm2"];
        cutoff_wavelength_mm_ = config["cutoff_wavelength_mm"];
        evaluation_length_mm_ = config["evaluation_length_mm"];
        number_of_sampling_points_ = config["number_of_sampling_points"];

        system_initialized_ = true;
        LOG_INFO("Surface analysis system initialized successfully");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to initialize surface analysis system: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::configure_measurement_technology(SurfaceMeasurementTechnology technology,
                                                            const std::string& config_params) {
    try {
        LOG_INFO("Configuring measurement technology: " + std::to_string(static_cast<int>(technology)));

        primary_technology_ = technology;

        json params = json::parse(config_params);

        // Apply technology-specific configuration
        switch (technology) {
            case SurfaceMeasurementTechnology::CONTACT_PROFILOMETER:
                measurement_resolution_um_ = params["resolution_um"];
                evaluation_length_mm_ = params["evaluation_length_mm"];
                break;

            case SurfaceMeasurementTechnology::OPTICAL_INTERFEROMETRY:
                measurement_resolution_um_ = params["resolution_um"];
                scan_area_coverage_mm2_ = params["scan_area_mm2"];
                break;

            case SurfaceMeasurementTechnology::CONFOCAL_MICROSCOPY:
                measurement_resolution_um_ = params["resolution_um"];
                number_of_sampling_points_ = params["sampling_points"];
                break;

            default:
                LOG_WARNING("Unknown measurement technology configuration");
                break;
        }

        LOG_INFO("Measurement technology configured successfully");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to configure measurement technology: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::set_quality_standards(double max_ra_um, double max_rq_um, double max_rz_um) {
    quality_standards_[RoughnessParameter::RA] = max_ra_um;
    quality_standards_[RoughnessParameter::RQ] = max_rq_um;
    quality_standards_[RoughnessParameter::RZ] = max_rz_um;

    LOG_INFO("Quality standards set: Ra≤" + std::to_string(max_ra_um) + "μm, Rq≤" +
             std::to_string(max_rq_um) + "μm, Rz≤" + std::to_string(max_rz_um) + "μm");
    return true;
}

bool SurfaceFinishAnalyzer::calibrate_surface_equipment(const std::string& calibration_standard) {
    try {
        LOG_INFO("Calibrating surface equipment using standard: " + calibration_standard);

        // Simulate calibration process
        std::this_thread::sleep_for(std::chrono::milliseconds(200));

        // In a real implementation, this would:
        // 1. Load calibration standard specification
        // 2. Perform measurements on known surface
        // 3. Compare with certified values
        // 4. Calculate and apply correction factors
        // 5. Verify calibration accuracy

        equipment_calibrated_ = true;
        measurement_resolution_um_ = 0.5; // Improved resolution after calibration

        LOG_INFO("Surface equipment calibrated successfully");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Calibration failed: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::measure_surface_roughness(const std::string& region_id,
                                                     const std::string& specimen_name,
                                                     SurfaceMeasurementTechnology technology,
                                                     RoughnessMeasurement& result) {
    PerformanceTimer timer;
    timer.start();

    LOG_INFO("Measuring surface roughness for region: " + region_id + " on specimen: " + specimen_name);

    if (!system_initialized_) {
        LOG_ERROR("Surface analysis system not initialized");
        return false;
    }

    // Initialize measurement result
    result.measurement_id = generate_uuid();
    result.surface_area = region_id;
    result.technology = technology;
    result.measurement_time = std::chrono::system_clock::now();
    result.equipment_used = get_technology_name(technology);
    result.operator_name = "AutoQA_System";
    result.temperature_celsius = 20.0;
    result.humidity_percent = 45.0;

    // Generate or load surface measurement data
    std::vector<SurfacePoint> surface_points;
    if (!execute_surface_scanning(region_id, measurement_resolution_um_ / 1000.0, scan_area_coverage_mm2_, surface_points)) {
        LOG_ERROR("Failed to execute surface scanning for region: " + region_id);
        return false;
    }

    // Calculate roughness parameters
    if (!calculate_roughness_parameters(surface_points, result)) {
        LOG_ERROR("Failed to calculate roughness parameters for region: " + region_id);
        return false;
    }

    // Analyze surface texture
    if (!analyze_surface_texture(surface_points, result.texture_type, result.texture_direction, result.spatial_frequency)) {
        LOG_WARNING("Texture analysis failed for region: " + region_id);
    }

    // Detect surface defects
    if (!detect_surface_defects(surface_points, result.detected_defects)) {
        LOG_WARNING("Defect detection failed for region: " + region_id);
    }

    // Assess surface quality
    assess_surface_quality(result, result.roughness_score, result.meets_specifications);

    // Store measurement data
    save_surface_measurement(result);

    double execution_time = timer.stop();
    LOG_INFO("Surface roughness measurement completed for region: " + region_id +
             " - Ra: " + std::to_string(result.ra) + "μm, " +
             "Quality: " + std::to_string(result.roughness_score) + ", " +
             "Time: " + std::to_string(execution_time) + "ms");

    return true;
}

bool SurfaceFinishAnalyzer::perform_comprehensive_surface_analysis(const std::string& specimen_name,
                                                                const std::vector<std::string>& region_ids,
                                                                SurfaceFinishReport& report) {
    LOG_INFO("Performing comprehensive surface analysis for specimen: " + specimen_name);

    report.report_id = generate_uuid();
    report.specimen_name = specimen_name;
    report.analysis_type = "Comprehensive";
    report.analysis_start = std::chrono::system_clock::now();
    report.primary_technology = primary_technology_;

    std::vector<RoughnessMeasurement> all_measurements;
    std::vector<double> all_ra_values;

    // Analyze each specified region
    for (const auto& region_id : region_ids) {
        SurfaceRegion region;
        if (!analyze_region_surface(region_id, region)) {
            LOG_WARNING("Failed to analyze region: " + region_id);
            continue;
        }

        report.analyzed_regions.push_back(region);
        all_measurements.push_back(region.roughness_data);
        all_ra_values.push_back(region.roughness_data.ra);

        // Calculate regional score
        double regional_score = calculate_surface_quality_score(region.roughness_data);
        report.regional_scores[region_id] = regional_score;
    }

    // Calculate overall statistics
    if (!all_ra_values.empty()) {
        report.mean_roughness_ra = calculate_mean(all_ra_values);
        report.max_roughness_ra = *std::max_element(all_ra_values.begin(), all_ra_values.end());
        report.roughness_std_dev = calculate_standard_deviation(all_ra_values);
    }

    // Calculate surface uniformity
    assess_surface_uniformity(report.analyzed_regions, report.surface_uniformity);

    // Generate overall quality score
    report.overall_surface_score = calculate_overall_surface_score(report);
    report.overall_quality_level = determine_surface_quality_level(report.overall_surface_score);
    report.meets_quality_standards = report.overall_quality_level >= QualityLevel::GOOD;

    // Generate improvement recommendations
    generate_surface_recommendations(report, report.improvement_recommendations);

    // Compile defect summary
    compile_defect_summary(all_measurements, report.defect_counts, report.critical_issues);

    report.analysis_end = std::chrono::system_clock::now();
    report.total_analysis_time = std::chrono::duration_cast<std::chrono::seconds>(
        report.analysis_end - report.analysis_start);

    // Save to historical data
    historical_reports_.push_back(report);

    LOG_INFO("Comprehensive surface analysis completed for: " + specimen_name +
             " - Overall Score: " + std::to_string(report.overall_surface_score));
    return true;
}

bool SurfaceFinishAnalyzer::execute_surface_scanning(const std::string& region_id,
                                                     double resolution_mm,
                                                     double scan_area_mm2,
                                                     std::vector<SurfacePoint>& scan_data) {
    try {
        LOG_INFO("Executing surface scanning for region: " + region_id +
                 " (Resolution: " + std::to_string(resolution_mm) + "mm, " +
                 "Area: " + std::to_string(scan_area_mm2) + "mm²)");

        scan_data.clear();

        // Calculate scan grid dimensions
        double side_length = std::sqrt(scan_area_mm2);
        int points_per_side = static_cast<int>(side_length / resolution_mm);
        int total_points = points_per_side * points_per_side;

        // Generate simulated surface measurement data
        std::random_device rd;
        std::mt19937 gen(rd());

        // Base surface characteristics
        std::normal_distribution<double> base_height_dist(0.0, 0.002); // 2μm base variation
        std::normal_distribution<double> roughness_dist(0.0, 0.001); // 1μm roughness
        std::uniform_real_distribution<double> intensity_dist(0.3, 1.0);

        for (int i = 0; i < points_per_side; ++i) {
            for (int j = 0; j < points_per_side; ++j) {
                SurfacePoint point;

                // Position
                point.x = (i * resolution_mm) - (side_length / 2.0);
                point.y = (j * resolution_mm) - (side_length / 2.0);

                // Height (simulate different surface types)
                double base_height = base_height_dist(gen);
                double roughness_component = roughness_dist(gen);

                // Add layer stepping effect for 3D printed surfaces
                double layer_effect = std::sin(point.y * 50.0) * 0.005; // 50μm layer height simulation

                point.z = base_height + roughness_component + layer_effect;
                point.intensity = intensity_dist(gen);

                // Surface normal (simplified)
                point.normal_x = 0.0;
                point.normal_y = 0.0;
                point.normal_z = 1.0;

                point.timestamp = std::chrono::system_clock::now();
                scan_data.push_back(point);
            }
        }

        // Validate and process scan data
        if (!validate_surface_points(scan_data)) {
            LOG_ERROR("Invalid surface points generated");
            return false;
        }

        // Apply noise filtering
        filter_surface_noise(scan_data, 0.01); // 10μm noise threshold

        LOG_INFO("Surface scanning completed: " + std::to_string(scan_data.size()) + " points collected");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Surface scanning failed: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::calculate_roughness_parameters(const std::vector<SurfacePoint>& surface_points,
                                                         RoughnessMeasurement& measurement) {
    try {
        LOG_INFO("Calculating roughness parameters for surface with " +
                 std::to_string(surface_points.size()) + " points");

        if (surface_points.empty()) {
            LOG_ERROR("No surface points provided for roughness calculation");
            return false;
        }

        // Extract surface profiles for analysis
        std::vector<std::vector<double>> profiles;
        if (!extract_surface_profiles(surface_points, profiles)) {
            LOG_ERROR("Failed to extract surface profiles");
            return false;
        }

        // Calculate roughness parameters for each profile and average
        std::vector<double> ra_values, rq_values, rz_values, rt_values;

        for (const auto& profile : profiles) {
            if (profile.empty()) continue;

            // Filter profile according to cutoff wavelength
            std::vector<double> filtered_profile;
            apply_gaussian_filter(profile, filtered_profile, cutoff_wavelength_mm_);

            // Calculate basic parameters
            double ra = calculate_ra_parameter(filtered_profile);
            double rq = calculate_rq_parameter(filtered_profile);
            double rz = calculate_rz_parameter(filtered_profile);
            double rt = calculate_rt_parameter(filtered_profile);

            ra_values.push_back(ra);
            rq_values.push_back(rq);
            rz_values.push_back(rz);
            rt_values.push_back(rt);
        }

        // Calculate average values
        if (!ra_values.empty()) {
            measurement.ra = calculate_mean(ra_values);
            measurement.rq = calculate_mean(rq_values);
            measurement.rz = calculate_mean(rz_values);
            measurement.rt = calculate_mean(rt_values);
        }

        // Store basic parameters in the parameters map
        measurement.parameters[RoughnessParameter::RA] = measurement.ra;
        measurement.parameters[RoughnessParameter::RQ] = measurement.rq;
        measurement.parameters[RoughnessParameter::RZ] = measurement.rz;
        measurement.parameters[RoughnessParameter::RT] = measurement.rt;

        // Calculate advanced parameters
        if (!profiles.empty()) {
            calculate_advanced_parameters(surface_points, measurement.parameters);
        }

        // Set measurement metadata
        measurement.number_of_profiles = profiles.size();
        measurement.evaluation_length = evaluation_length_mm_;
        measurement.cutoff_length = cutoff_wavelength_mm_;

        // Calculate measurement uncertainty
        double combined_std = 0.0;
        if (!ra_values.empty()) {
            combined_std = calculate_standard_deviation(ra_values);
        }
        measurement.measurement_uncertainty = combined_std / std::sqrt(profiles.size());
        measurement.confidence_level_95 = 1.96 * measurement.measurement_uncertainty;

        LOG_INFO("Roughness parameters calculated: Ra=" + std::to_string(measurement.ra) + "μm, " +
                 "Rq=" + std::to_string(measurement.rq) + "μm, " +
                 "Rz=" + std::to_string(measurement.rz) + "μm");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Roughness parameter calculation failed: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::calculate_advanced_parameters(const std::vector<SurfacePoint>& points,
                                                        std::unordered_map<RoughnessParameter, double>& parameters) {
    try {
        // Extract height data
        std::vector<double> heights;
        for (const auto& point : points) {
            heights.push_back(point.z);
        }

        if (heights.empty()) return false;

        // Calculate skewness (Rsk)
        double rsk = calculate_rsk_parameter(heights);
        parameters[RoughnessParameter::RSK] = rsk;

        // Calculate kurtosis (Rku)
        double rku = calculate_rku_parameter(heights);
        parameters[RoughnessParameter::RKU] = rku;

        // Calculate mean width of profile elements (Rsm)
        double rsm = calculate_rsm_parameter(heights);
        parameters[RoughnessParameter::RSM] = rsm;

        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Advanced parameter calculation failed: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::analyze_surface_texture(const std::vector<SurfacePoint>& points,
                                                   SurfaceTextureType& texture_type,
                                                   double& texture_direction,
                                                   double& spatial_frequency) {
    try {
        if (points.size() < 10) return false;

        // Extract height profile for analysis
        std::vector<double> heights;
        for (const auto& point : points) {
            heights.push_back(point.z);
        }

        // Perform Fourier analysis to identify dominant frequencies
        std::vector<double> frequencies, amplitudes;
        perform_fourier_analysis(heights, frequencies, amplitudes);

        // Find dominant frequency
        if (!frequencies.empty()) {
            auto max_amplitude_it = std::max_element(amplitudes.begin(), amplitudes.end());
            size_t max_idx = std::distance(amplitudes.begin(), max_amplitude_it);
            spatial_frequency = frequencies[max_idx];

            // Analyze frequency content to determine texture type
            if (amplitudes.size() > 1) {
                double fundamental_amplitude = amplitudes[0];
                double harmonic_content = 0.0;

                for (size_t i = 1; i < std::min(size_t(5), amplitudes.size()); ++i) {
                    harmonic_content += amplitudes[i];
                }

                double harmonic_ratio = harmonic_content / fundamental_amplitude;

                if (harmonic_ratio < 0.1) {
                    texture_type = SurfaceTextureType::DIRECTIONAL;
                } else if (harmonic_ratio > 0.5) {
                    texture_type = SurfaceTextureType::ISOTROPIC;
                } else {
                    texture_type = SurfaceTextureType::HYBRID;
                }
            }
        }

        // Calculate texture direction (simplified)
        texture_direction = calculate_texture_direction(points);

        LOG_INFO("Surface texture analyzed: Type=" + std::to_string(static_cast<int>(texture_type)) +
                 ", Direction=" + std::to_string(texture_direction) + "°");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Surface texture analysis failed: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::detect_surface_defects(const std::vector<SurfacePoint>& surface_points,
                                                    std::vector<SurfaceDefectType>& detected_defects) {
    try {
        detected_defects.clear();

        if (surface_points.empty()) return false;

        // Check for stair stepping (layer lines)
        bool stair_stepping_detected;
        detect_stair_stepping(surface_points, stair_stepping_detected);
        if (stair_stepping_detected) {
            detected_defects.push_back(SurfaceDefectType::STAIR_STEPPING);
        }

        // Check for stringing defects
        bool stringing_detected;
        detect_stringing_defects(surface_points, stringing_detected);
        if (stringing_detected) {
            detected_defects.push_back(SurfaceDefectType::STRINGING);
        }

        // Check for warping
        bool warping_detected;
        detect_warping_defects(surface_points, warping_detected);
        if (warping_detected) {
            detected_defects.push_back(SurfaceDefectType::WARPING);
        }

        // Detect other surface anomalies
        std::vector<std::pair<size_t, SurfaceDefectType>> anomalies;
        detect_surface_anomalies(surface_points, anomalies);

        for (const auto& [idx, defect_type] : anomalies) {
            if (std::find(detected_defects.begin(), detected_defects.end(), defect_type) == detected_defects.end()) {
                detected_defects.push_back(defect_type);
            }
        }

        if (detected_defects.empty()) {
            detected_defects.push_back(SurfaceDefectType::NONE);
        }

        LOG_INFO("Surface defect detection completed: " + std::to_string(detected_defects.size()) + " defects detected");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Surface defect detection failed: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::classify_surface_defects(const std::vector<SurfacePoint>& points,
                                                      std::unordered_map<SurfaceDefectType, double>& defect_severity) {
    try {
        defect_severity.clear();

        if (points.empty()) return false;

        // Calculate surface statistics
        double mean_height, std_dev_height, skewness, kurtosis;
        calculate_surface_statistics(points, mean_height, std_dev_height, skewness, kurtosis);

        // Classify stair stepping severity
        bool stair_stepping;
        detect_stair_stepping(points, stair_stepping);
        if (stair_stepping) {
            double stair_severity = calculate_stair_stepping_severity(points);
            defect_severity[SurfaceDefectType::STAIR_STEPPING] = stair_severity;
        }

        // Classify warping severity
        bool warping;
        detect_warping_defects(points, warping);
        if (warping) {
            double warp_severity = calculate_warping_severity(points);
            defect_severity[SurfaceDefectType::WARPING] = warp_severity;
        }

        // Classify roughness-related defects
        if (std_dev_height > 0.01) { // High roughness
            defect_severity[SurfaceDefectType::TEXTURE_VARIATION] = std::min(std_dev_height / 0.01, 1.0);
        }

        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Surface defect classification failed: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::generate_defect_map(const std::vector<SurfacePoint>& points,
                                               const std::vector<SurfaceDefectType>& defects,
                                               std::string& defect_map_data) {
    try {
        // Create JSON representation of defect map
        json defect_map;

        // Points data
        json points_array = json::array();
        for (const auto& point : points) {
            json point_obj;
            point_obj["x"] = point.x;
            point_obj["y"] = point.y;
            point_obj["z"] = point.z;
            point_obj["intensity"] = point.intensity;
            points_array.push_back(point_obj);
        }
        defect_map["points"] = points_array;

        // Defects data
        json defects_array = json::array();
        for (const auto& defect : defects) {
            defects_array.push_back(static_cast<int>(defect));
        }
        defect_map["defects"] = defects_array;

        // Defect locations (simplified - in real implementation would have specific coordinates)
        json defect_locations = json::array();
        for (size_t i = 0; i < defects.size() && i < points.size(); ++i) {
            json location;
            location["defect_type"] = static_cast<int>(defects[i]);
            location["x"] = points[i % points.size()].x;
            location["y"] = points[i % points.size()].y;
            location["severity"] = 0.5; // Placeholder severity
            defect_locations.push_back(location);
        }
        defect_map["defect_locations"] = defect_locations;

        defect_map_data = defect_map.dump();
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Defect map generation failed: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::define_surface_region(const std::string& region_id,
                                                   double x_min, double x_max,
                                                   double y_min, double y_max,
                                                   double z_min, double z_max,
                                                   bool is_critical) {
    try {
        SurfaceRegion region;
        region.region_id = region_id;
        region.x_min = x_min;
        region.x_max = x_max;
        region.y_min = y_min;
        region.y_max = y_max;
        region.z_min = z_min;
        region.z_max = z_max;
        region.is_critical = is_critical;

        // Calculate area
        region.area_mm2 = (x_max - x_min) * (y_max - y_min);

        defined_regions_[region_id] = region;

        LOG_INFO("Surface region defined: " + region_id + " (Area: " + std::to_string(region.area_mm2) + "mm²)");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to define surface region: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::analyze_region_surface(const std::string& region_id,
                                                   SurfaceRegion& region_data) {
    try {
        auto it = defined_regions_.find(region_id);
        if (it == defined_regions_.end()) {
            LOG_ERROR("Region not found: " + region_id);
            return false;
        }

        region_data = it->second;

        // Perform surface roughness measurement for this region
        return measure_surface_roughness(region_id, "specimen", primary_technology_, region_data.roughness_data);
    } catch (const std::exception& e) {
        LOG_ERROR("Region surface analysis failed: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::compare_surface_regions(const std::string& region1_id,
                                                   const std::string& region2_id,
                                                   std::vector<std::string>& differences) {
    try {
        differences.clear();

        auto it1 = defined_regions_.find(region1_id);
        auto it2 = defined_regions_.find(region2_id);

        if (it1 == defined_regions_.end() || it2 == defined_regions_.end()) {
            LOG_ERROR("One or both regions not found for comparison");
            return false;
        }

        const SurfaceRegion& region1 = it1->second;
        const SurfaceRegion& region2 = it2->second;

        // Compare roughness parameters
        double ra_diff = std::abs(region1.roughness_data.ra - region2.roughness_data.ra);
        if (ra_diff > 0.5) { // More than 0.5μm difference
            differences.push_back("Significant Ra difference: " + std::to_string(ra_diff) + "μm");
        }

        // Compare texture types
        if (region1.roughness_data.texture_type != region2.roughness_data.texture_type) {
            differences.push_back("Different texture types detected");
        }

        // Compare defect counts
        size_t defects1 = region1.roughness_data.detected_defects.size();
        size_t defects2 = region2.roughness_data.detected_defects.size();
        if (defects1 != defects2) {
            differences.push_back("Different number of defects: " + std::to_string(defects1) + " vs " + std::to_string(defects2));
        }

        // Compare quality scores
        double score_diff = std::abs(region1.roughness_data.roughness_score - region2.roughness_data.roughness_score);
        if (score_diff > 10.0) { // More than 10 point difference
            differences.push_back("Significant quality score difference: " + std::to_string(score_diff));
        }

        LOG_INFO("Surface region comparison completed between " + region1_id + " and " + region2_id);
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Surface region comparison failed: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::assess_surface_quality(const RoughnessMeasurement& measurement,
                                                  double& quality_score,
                                                  bool& meets_specifications) {
    try {
        quality_score = 0.0;
        meets_specifications = false;

        // Check if measurement meets basic quality standards
        bool meets_ra = (quality_standards_.find(RoughnessParameter::RA) != quality_standards_.end()) ?
                       (measurement.ra <= quality_standards_.at(RoughnessParameter::RA)) : true;
        bool meets_rq = (quality_standards_.find(RoughnessParameter::RQ) != quality_standards_.end()) ?
                       (measurement.rq <= quality_standards_.at(RoughnessParameter::RQ)) : true;
        bool meets_rz = (quality_standards_.find(RoughnessParameter::RZ) != quality_standards_.end()) ?
                       (measurement.rz <= quality_standards_.at(RoughnessParameter::RZ)) : true;

        meets_specifications = meets_ra && meets_rq && meets_rz;

        // Calculate quality score based on multiple factors
        double ra_score = calculate_parameter_score(measurement.ra, quality_standards_[RoughnessParameter::RA]);
        double rq_score = calculate_parameter_score(measurement.rq, quality_standards_[RoughnessParameter::RQ]);
        double rz_score = calculate_parameter_score(measurement.rz, quality_standards_[RoughnessParameter::RZ]);

        // Weighted average of parameter scores
        quality_score = (ra_score * 0.4 + rq_score * 0.3 + rz_score * 0.3);

        // Penalty for defects
        double defect_penalty = measurement.detected_defects.size() * 5.0; // 5 points per defect
        if (std::find(measurement.detected_defects.begin(), measurement.detected_defects.end(),
                     SurfaceDefectType::STAIR_STEPPING) != measurement.detected_defects.end()) {
            defect_penalty += 10.0; // Extra penalty for stair stepping
        }

        quality_score = std::max(0.0, quality_score - defect_penalty);

        LOG_INFO("Surface quality assessment: Score=" + std::to_string(quality_score) +
                 ", Meets Specs=" + (meets_specifications ? "YES" : "NO"));
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Surface quality assessment failed: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::generate_surface_report(const SurfaceFinishReport& report,
                                                   const std::string& report_format) {
    try {
        std::string filename = "qa_data/reports/surface_report_" +
                              std::to_string(std::chrono::system_clock::to_time_t(
                                  std::chrono::system_clock::now())) + "." + report_format;

        if (report_format == "html") {
            std::string html_content = generate_html_surface_report(report);
            std::ofstream file(filename);
            file << html_content;
        } else if (report_format == "json") {
            std::string json_content = generate_json_surface_report(report);
            std::ofstream file(filename);
            file << json_content;
        } else {
            LOG_ERROR("Unsupported report format: " + report_format);
            return false;
        }

        LOG_INFO("Surface report generated: " + filename);
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Surface report generation failed: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::export_surface_data(const SurfaceFinishReport& report,
                                               const std::string& filename) {
    try {
        json data;
        data["report_id"] = report.report_id;
        data["specimen_name"] = report.specimen_name;
        data["overall_surface_score"] = report.overall_surface_score;
        data["meets_quality_standards"] = report.meets_quality_standards;
        data["mean_roughness_ra"] = report.mean_roughness_ra;
        data["max_roughness_ra"] = report.max_roughness_ra;
        data["surface_uniformity"] = report.surface_uniformity;
        data["analysis_time_seconds"] = report.total_analysis_time.count();

        // Export regional data
        json regions_array = json::array();
        for (const auto& region : report.analyzed_regions) {
            json region_obj;
            region_obj["region_id"] = region.region_id;
            region_obj["area_mm2"] = region.area_mm2;
            region_obj["is_critical"] = region.is_critical;
            region_obj["roughness_ra"] = region.roughness_data.ra;
            region_obj["roughness_rq"] = region.roughness_data.rq;
            region_obj["roughness_rz"] = region.roughness_data.rz;
            region_obj["quality_score"] = region.roughness_data.roughness_score;
            region_obj["meets_specifications"] = region.roughness_data.meets_specifications;
            regions_array.push_back(region_obj);
        }
        data["regions"] = regions_array;

        // Export defect summary
        json defects_obj;
        for (const auto& [defect_type, count] : report.defect_counts) {
            defects_obj[get_defect_name(defect_type)] = count;
        }
        data["defect_summary"] = defects_obj;

        std::ofstream file(filename);
        file << std::setw(4) << data << std::endl;

        LOG_INFO("Surface data exported: " + filename);
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Surface data export failed: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::create_surface_quality_dashboard(const std::string& dashboard_path) {
    try {
        std::ofstream dashboard_file(dashboard_path);

        dashboard_file << R"(<!DOCTYPE html>
<html>
<head>
    <title>Surface Finish Quality Dashboard</title>
    <style>
        body { font-family: Arial, sans-serif; margin: 20px; }
        .header { background-color: #059669; color: white; padding: 20px; border-radius: 5px; }
        .metric { margin: 10px 0; padding: 15px; border: 1px solid #ddd; border-radius: 5px; }
        .excellent { background-color: #d1fae5; border-color: #10b981; }
        .good { background-color: #dbeafe; border-color: #3b82f6; }
        .warning { background-color: #fef3c7; border-color: #f59e0b; }
        .critical { background-color: #fee2e2; border-color: #ef4444; }
        .chart-container { margin: 20px 0; height: 400px; }
        .roughness-display { font-size: 24px; font-weight: bold; text-align: center; padding: 20px; }
        .defect-indicator { display: inline-block; width: 12px; height: 12px; border-radius: 50%; margin-right: 5px; }
    </style>
    <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
</head>
<body>
    <div class="header">
        <h1>TurboSnail Surface Finish Quality Dashboard</h1>
        <p>Real-time monitoring of surface finish quality and roughness analysis</p>
    </div>

    <div class="roughness-display )";

    // Calculate overall surface quality status
    double overall_roughness = 0.0;
    bool overall_quality_good = true;
    if (!historical_reports_.empty()) {
        const auto& latest = historical_reports_.back();
        overall_roughness = latest.mean_roughness_ra;
        overall_quality_good = latest.meets_quality_standards;
    }

    std::string roughness_class;
    if (overall_roughness <= 3.2) roughness_class = "excellent";
    else if (overall_roughness <= 6.3) roughness_class = "good";
    else if (overall_roughness <= 12.5) roughness_class = "warning";
    else roughness_class = "critical";

    dashboard_file << roughness_class << R"(">
        <div>Current Surface Roughness</div>
        <div>Ra )" << std::fixed << std::setprecision(2) << overall_roughness << R"(μm</div>
        <div>)" << (overall_quality_good ? "✓ MEETS QUALITY" : "✗ BELOW QUALITY") << R"(</div>
    </div>

    <div class="chart-container">
        <canvas id="roughnessTrendChart"></canvas>
    </div>

    <div class="chart-container">
        <canvas id="defectDistributionChart"></canvas>
    </div>

    <div class="chart-container">
        <canvas id="regionalComparisonChart"></canvas>
    </div>

    <div class="chart-container">
        <canvas id="textureAnalysisChart"></canvas>
    </div>

    <script>
        // Roughness trend chart
        const roughnessCtx = document.getElementById('roughnessTrendChart').getContext('2d');
        new Chart(roughnessCtx, {
            type: 'line',
            data: {
                labels: [)";

    // Generate labels for last 10 measurements
    for (size_t i = 0; i < std::min(size_t(10), historical_reports_.size()); ++i) {
        if (i > 0) dashboard_file << ",";
        dashboard_file << "'" << "Report " << (historical_reports_.size() - i) << "'";
    }

    dashboard_file << R"(],
                datasets: [{
                    label: 'Mean Ra (μm)',
                    data: [)";

    // Generate roughness trend data
    for (size_t i = 0; i < std::min(size_t(10), historical_reports_.size()); ++i) {
        if (i > 0) dashboard_file << ",";
        size_t idx = historical_reports_.size() - 1 - i;
        dashboard_file << historical_reports_[idx].mean_roughness_ra;
    }

    dashboard_file << R"(],
                    borderColor: 'rgb(34, 197, 94)',
                    backgroundColor: 'rgba(34, 197, 94, 0.2)',
                    tension: 0.1
                }, {
                    label: 'Target Ra (3.2μm)',
                    data: [)";

    for (size_t i = 0; i < std::min(size_t(10), historical_reports_.size()); ++i) {
        if (i > 0) dashboard_file << ",";
        dashboard_file << "3.2";
    }

    dashboard_file << R"(],
                    borderColor: 'rgb(239, 68, 68)',
                    borderDash: [5, 5],
                    fill: false
                }]
            },
            options: {
                responsive: true,
                maintainAspectRatio: false,
                plugins: {
                    title: {
                        display: true,
                        text: 'Surface Roughness Trend'
                    }
                },
                scales: {
                    y: {
                        beginAtZero: true,
                        title: {
                            display: true,
                            text: 'Roughness Ra (μm)'
                        }
                    }
                }
            }
        });

        // Defect distribution chart
        const defectCtx = document.getElementById('defectDistributionChart').getContext('2d');
        new Chart(defectCtx, {
            type: 'doughnut',
            data: {
                labels: ['Stair Stepping', 'Stringing', 'Warping', 'Texture Issues', 'No Defects'],
                datasets: [{
                    data: [25, 15, 10, 20, 30],
                    backgroundColor: [
                        '#ef4444', // Red
                        '#f97316', // Orange
                        '#f59e0b', // Yellow
                        '#8b5cf6', // Purple
                        '#10b981'  // Green
                    ]
                }]
            },
            options: {
                responsive: true,
                maintainAspectRatio: false,
                plugins: {
                    title: {
                        display: true,
                        text: 'Surface Defect Distribution'
                    }
                }
            }
        });

        // Regional comparison chart
        const regionalCtx = document.getElementById('regionalComparisonChart').getContext('2d');
        new Chart(regionalCtx, {
            type: 'bar',
            data: {
                labels: ['Region A', 'Region B', 'Region C', 'Region D'],
                datasets: [{
                    label: 'Ra (μm)',
                    data: [2.8, 3.5, 4.2, 3.1],
                    backgroundColor: 'rgba(59, 130, 246, 0.8)'
                }, {
                    label: 'Target',
                    data: [3.2, 3.2, 3.2, 3.2],
                    backgroundColor: 'rgba(239, 68, 68, 0.8)'
                }]
            },
            options: {
                responsive: true,
                maintainAspectRatio: false,
                plugins: {
                    title: {
                        display: true,
                        text: 'Regional Surface Quality Comparison'
                    }
                },
                scales: {
                    y: {
                        beginAtZero: true,
                        title: {
                            display: true,
                            text: 'Roughness Ra (μm)'
                        }
                    }
                }
            }
        });

        // Texture analysis chart
        const textureCtx = document.getElementById('textureAnalysisChart').getContext('2d');
        new Chart(textureCtx, {
            type: 'radar',
            data: {
                labels: ['Directional', 'Isotropic', 'Periodic', 'Random', 'Hybrid', 'Layered'],
                datasets: [{
                    label: 'Current Surface',
                    data: [0.8, 0.6, 0.4, 0.3, 0.7, 0.9],
                    borderColor: 'rgb(34, 197, 94)',
                    backgroundColor: 'rgba(34, 197, 94, 0.2)'
                }, {
                    label: 'Ideal Surface',
                    data: [0.5, 0.8, 0.3, 0.2, 0.4, 0.6],
                    borderColor: 'rgb(59, 130, 246)',
                    backgroundColor: 'rgba(59, 130, 246, 0.2)'
                }]
            },
            options: {
                responsive: true,
                maintainAspectRatio: false,
                plugins: {
                    title: {
                        display: true,
                        text: 'Surface Texture Analysis'
                    }
                },
                scales: {
                    r: {
                        beginAtZero: true,
                        max: 1
                    }
                }
            }
        });

        // Auto-refresh every 30 seconds
        setInterval(function() {
            location.reload();
        }, 30000);
    </script>
</body>
</html>)";

        dashboard_file.close();

        LOG_INFO("Surface quality dashboard created: " + dashboard_path);
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Dashboard creation failed: " + std::string(e.what()));
        return false;
    }
}

// Private helper method implementations

bool SurfaceFinishAnalyzer::validate_surface_points(const std::vector<SurfacePoint>& points) {
    if (points.empty()) return false;

    // Check for valid coordinate ranges
    for (const auto& point : points) {
        if (std::isnan(point.x) || std::isnan(point.y) || std::isnan(point.z)) {
            return false;
        }
        if (std::isinf(point.x) || std::isinf(point.y) || std::isinf(point.z)) {
            return false;
        }
    }

    return true;
}

bool SurfaceFinishAnalyzer::filter_surface_noise(std::vector<SurfacePoint>& points, double noise_threshold) {
    if (points.empty()) return false;

    // Remove outlier points based on height deviation
    std::vector<double> heights;
    for (const auto& point : points) {
        heights.push_back(point.z);
    }

    double mean_height = calculate_mean(heights);
    double std_dev_height = calculate_standard_deviation(heights);

    // Filter points within threshold standard deviations
    auto new_end = std::remove_if(points.begin(), points.end(),
        [mean_height, std_dev_height, noise_threshold](const SurfacePoint& point) {
            double deviation = std::abs(point.z - mean_height);
            return deviation > (noise_threshold * std_dev_height);
        });

    size_t removed_count = std::distance(new_end, points.end());
    points.erase(new_end, points.end());

    LOG_INFO("Filtered " + std::to_string(removed_count) + " noisy surface points");
    return removed_count > 0;
}

bool SurfaceFinishAnalyzer::interpolate_missing_data(std::vector<SurfacePoint>& points) {
    // Simple interpolation for missing data points
    // In a real implementation, this would use more sophisticated interpolation algorithms
    return true;
}

double SurfaceFinishAnalyzer::calculate_ra_parameter(const std::vector<double>& profile_heights) {
    if (profile_heights.empty()) return 0.0;

    // Calculate mean line
    double mean_height = calculate_mean(profile_heights);

    // Calculate arithmetic mean deviation
    double sum_deviations = 0.0;
    for (double height : profile_heights) {
        sum_deviations += std::abs(height - mean_height);
    }

    return sum_deviations / profile_heights.size();
}

double SurfaceFinishAnalyzer::calculate_rq_parameter(const std::vector<double>& profile_heights) {
    if (profile_heights.empty()) return 0.0;

    // Calculate mean line
    double mean_height = calculate_mean(profile_heights);

    // Calculate root mean square deviation
    double sum_squared_deviations = 0.0;
    for (double height : profile_heights) {
        double deviation = height - mean_height;
        sum_squared_deviations += deviation * deviation;
    }

    return std::sqrt(sum_squared_deviations / profile_heights.size());
}

double SurfaceFinishAnalyzer::calculate_rz_parameter(const std::vector<double>& profile_heights) {
    if (profile_heights.size() < 5) return 0.0;

    // Divide profile into sampling lengths
    size_t sample_length = profile_heights.size() / 5;
    double max_height_sum = 0.0;

    for (size_t i = 0; i < 5; ++i) {
        size_t start_idx = i * sample_length;
        size_t end_idx = (i == 4) ? profile_heights.size() : (i + 1) * sample_length;

        auto start_it = profile_heights.begin() + start_idx;
        auto end_it = profile_heights.begin() + end_idx;

        double max_height = *std::max_element(start_it, end_it);
        double min_height = *std::min_element(start_it, end_it);

        max_height_sum += (max_height - min_height);
    }

    return max_height_sum / 5.0;
}

double SurfaceFinishAnalyzer::calculate_rt_parameter(const std::vector<double>& profile_heights) {
    if (profile_heights.empty()) return 0.0;

    double max_height = *std::max_element(profile_heights.begin(), profile_heights.end());
    double min_height = *std::min_element(profile_heights.begin(), profile_heights.end());

    return max_height - min_height;
}

double SurfaceFinishAnalyzer::calculate_rsk_parameter(const std::vector<double>& profile_heights) {
    if (profile_heights.size() < 3) return 0.0;

    double mean = calculate_mean(profile_heights);
    double std_dev = calculate_standard_deviation(profile_heights);

    if (std_dev == 0.0) return 0.0;

    // Calculate skewness (third standardized moment)
    double sum_cubed_deviations = 0.0;
    for (double height : profile_heights) {
        double normalized_deviation = (height - mean) / std_dev;
        sum_cubed_deviations += normalized_deviation * normalized_deviation * normalized_deviation;
    }

    return sum_cubed_deviations / profile_heights.size();
}

double SurfaceFinishAnalyzer::calculate_rku_parameter(const std::vector<double>& profile_heights) {
    if (profile_heights.size() < 4) return 0.0;

    double mean = calculate_mean(profile_heights);
    double std_dev = calculate_standard_deviation(profile_heights);

    if (std_dev == 0.0) return 0.0;

    // Calculate kurtosis (fourth standardized moment)
    double sum_fourth_power_deviations = 0.0;
    for (double height : profile_heights) {
        double normalized_deviation = (height - mean) / std_dev;
        double fourth_power = normalized_deviation * normalized_deviation *
                             normalized_deviation * normalized_deviation;
        sum_fourth_power_deviations += fourth_power;
    }

    return sum_fourth_power_deviations / profile_heights.size();
}

double SurfaceFinishAnalyzer::calculate_rsm_parameter(const std::vector<double>& profile_heights) {
    // Simplified Rsm calculation - mean width of profile elements
    // In a real implementation, this would involve more complex peak detection
    if (profile_heights.size() < 2) return 0.0;

    double total_width = 0.0;
    int peak_count = 0;

    // Simple peak detection
    for (size_t i = 1; i < profile_heights.size() - 1; ++i) {
        if (profile_heights[i] > profile_heights[i-1] && profile_heights[i] > profile_heights[i+1]) {
            // Peak detected
            peak_count++;
        }
    }

    if (peak_count > 0) {
        total_width = profile_heights.size() / static_cast<double>(peak_count);
    }

    return total_width;
}

bool SurfaceFinishAnalyzer::extract_surface_profiles(const std::vector<SurfacePoint>& points,
                                                    std::vector<std::vector<double>>& profiles) {
    try {
        profiles.clear();

        if (points.empty()) return false;

        // Group points by Y coordinate to create profiles
        std::unordered_map<double, std::vector<double>> y_coordinate_groups;

        for (const auto& point : points) {
            y_coordinate_groups[point.y].push_back(point.z);
        }

        // Sort points in each profile by X coordinate
        for (auto& [y_coord, heights] : y_coordinate_groups) {
            std::sort(heights.begin(), heights.end());
            profiles.push_back(heights);
        }

        LOG_INFO("Extracted " + std::to_string(profiles.size()) + " surface profiles");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Profile extraction failed: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::perform_fourier_analysis(const std::vector<double>& profile,
                                                     std::vector<double>& frequency_components,
                                                     std::vector<double>& amplitudes) {
    try {
        frequency_components.clear();
        amplitudes.clear();

        if (profile.size() < 2) return false;

        // Simplified Fourier analysis using FFT-like approach
        size_t N = profile.size();
        frequency_components.resize(N / 2);
        amplitudes.resize(N / 2);

        // Remove DC component (mean)
        double mean = calculate_mean(profile);
        std::vector<double> centered_profile = profile;
        for (auto& value : centered_profile) {
            value -= mean;
        }

        // Simple discrete Fourier transform (for demonstration)
        for (size_t k = 0; k < N / 2; ++k) {
            std::complex<double> sum(0.0, 0.0);

            for (size_t n = 0; n < N; ++n) {
                double angle = -2.0 * M_PI * k * n / static_cast<double>(N);
                std::complex<double> exponential(std::cos(angle), std::sin(angle));
                sum += centered_profile[n] * exponential;
            }

            frequency_components[k] = static_cast<double>(k) / static_cast<double>(N);
            amplitudes[k] = std::abs(sum) / static_cast<double>(N);
        }

        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Fourier analysis failed: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::calculate_surface_statistics(const std::vector<SurfacePoint>& points,
                                                        double& mean_height,
                                                        double& std_dev_height,
                                                        double& skewness,
                                                        double& kurtosis) {
    try {
        if (points.empty()) return false;

        std::vector<double> heights;
        for (const auto& point : points) {
            heights.push_back(point.z);
        }

        mean_height = calculate_mean(heights);
        std_dev_height = calculate_standard_deviation(heights);
        skewness = calculate_rsk_parameter(heights);
        kurtosis = calculate_rku_parameter(heights);

        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Surface statistics calculation failed: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::detect_stair_stepping(const std::vector<SurfacePoint>& points, bool& detected) {
    try {
        detected = false;

        if (points.empty()) return false;

        // Look for periodic patterns in Y direction (typical layer lines)
        std::vector<double> y_coords;
        std::vector<double> z_coords;

        for (const auto& point : points) {
            y_coords.push_back(point.y);
            z_coords.push_back(point.z);
        }

        // Simple detection: look for repeating patterns in Z vs Y
        std::vector<double> z_differences;
        for (size_t i = 1; i < z_coords.size(); ++i) {
            if (std::abs(y_coords[i] - y_coords[i-1]) < 0.1) { // Similar Y coordinates
                z_differences.push_back(std::abs(z_coords[i] - z_coords[i-1]));
            }
        }

        if (z_differences.empty()) return false;

        // Look for clusters of similar Z differences (indicating layer steps)
        double mean_diff = calculate_mean(z_differences);
        double std_diff = calculate_standard_deviation(z_differences);

        // If there's low variation in Z differences, likely stair stepping
        detected = (std_diff / mean_diff) < 0.2; // Coefficient of variation < 20%

        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Stair stepping detection failed: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::detect_stringing_defects(const std::vector<SurfacePoint>& points, bool& detected) {
    try {
        detected = false;

        if (points.empty()) return false;

        // Look for thin, string-like protrusions
        // This is a simplified detection - real implementation would use image processing

        // Find points with high local Z variance but low area coverage
        std::vector<double> local_variances;
        double search_radius = 1.0; // 1mm search radius

        for (const auto& center_point : points) {
            std::vector<double> neighbor_heights;

            for (const auto& neighbor_point : points) {
                double distance = std::sqrt(
                    std::pow(center_point.x - neighbor_point.x, 2) +
                    std::pow(center_point.y - neighbor_point.y, 2)
                );

                if (distance <= search_radius && distance > 0) {
                    neighbor_heights.push_back(neighbor_point.z);
                }
            }

            if (neighbor_heights.size() >= 3) {
                double local_variance = calculate_standard_deviation(neighbor_heights);
                local_variances.push_back(local_variance);
            }
        }

        if (local_variances.empty()) return false;

        // Check for high local variance regions
        double mean_variance = calculate_mean(local_variances);
        double max_variance = *std::max_element(local_variances.begin(), local_variances.end());

        // If there are regions with much higher variance than average, likely stringing
        detected = (max_variance > mean_variance * 3.0);

        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Stringing detection failed: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::detect_warping_defects(const std::vector<SurfacePoint>& points, bool& detected) {
    try {
        detected = false;

        if (points.empty()) return false;

        // Fit a plane to the surface points
        std::vector<Eigen::Vector3d> eigen_points;
        for (const auto& point : points) {
            eigen_points.emplace_back(point.x, point.y, point.z);
        }

        // Calculate best-fit plane
        Eigen::Vector3d centroid(0, 0, 0);
        for (const auto& p : eigen_points) {
            centroid += p;
        }
        centroid /= eigen_points.size();

        Eigen::Matrix3d covariance = Eigen::Matrix3d::Zero();
        for (const auto& p : eigen_points) {
            Eigen::Vector3d centered = p - centroid;
            covariance += centered * centered.transpose();
        }
        covariance /= eigen_points.size();

        Eigen::SelfAdjointEigenSolver<Eigen::Matrix3d> eigen_solver(covariance);
        Eigen::Vector3d plane_normal = eigen_solver.eigenvectors().col(0); // Smallest eigenvalue

        // Calculate maximum deviation from plane
        double max_deviation = 0.0;
        for (const auto& point : points) {
            Eigen::Vector3d p(point.x, point.y, point.z);
            double deviation = std::abs((p - centroid).dot(plane_normal));
            max_deviation = std::max(max_deviation, deviation);
        }

        // If maximum deviation is significant, likely warping
        detected = max_deviation > 0.5; // 0.5mm threshold

        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Warping detection failed: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::detect_surface_anomalies(const std::vector<SurfacePoint>& points,
                                                      std::vector<std::pair<size_t, SurfaceDefectType>>& anomalies) {
    try {
        anomalies.clear();

        if (points.empty()) return false;

        // Calculate local statistics for each point
        double search_radius = 2.0; // 2mm search radius

        for (size_t i = 0; i < points.size(); ++i) {
            const auto& center_point = points[i];
            std::vector<double> neighbor_heights;

            for (const auto& neighbor_point : points) {
                double distance = std::sqrt(
                    std::pow(center_point.x - neighbor_point.x, 2) +
                    std::pow(center_point.y - neighbor_point.y, 2)
                );

                if (distance <= search_radius && distance > 0) {
                    neighbor_heights.push_back(neighbor_point.z);
                }
            }

            if (neighbor_heights.size() >= 5) {
                double local_mean = calculate_mean(neighbor_heights);
                double local_std = calculate_standard_deviation(neighbor_heights);

                // Check if current point is an outlier
                double z_score = std::abs(center_point.z - local_mean) / local_std;

                if (z_score > 3.0) { // More than 3 standard deviations
                    // Classify anomaly type based on characteristics
                    SurfaceDefectType defect_type;

                    if (center_point.z > local_mean + 2 * local_std) {
                        defect_type = SurfaceDefectType::SURFACE_PIMPLES;
                    } else if (center_point.z < local_mean - 2 * local_std) {
                        defect_type = SurfaceDefectType::VOIDS;
                    } else {
                        defect_type = SurfaceDefectType::TEXTURE_VARIATION;
                    }

                    anomalies.emplace_back(i, defect_type);
                }
            }
        }

        LOG_INFO("Detected " + std::to_string(anomalies.size()) + " surface anomalies");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Surface anomaly detection failed: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::apply_gaussian_filter(const std::vector<double>& input, std::vector<double>& output, double cutoff) {
    try {
        if (input.empty()) return false;

        output = input; // Copy input

        // Simple Gaussian filter implementation
        // In a real implementation, this would use proper digital signal processing
        int filter_size = static_cast<int>(cutoff * 10); // Adjust filter size based on cutoff
        if (filter_size < 3) filter_size = 3;
        if (filter_size % 2 == 0) filter_size++; // Make odd

        std::vector<double> kernel;
        double sigma = cutoff / 3.0;
        double sum = 0.0;

        // Generate Gaussian kernel
        for (int i = -filter_size/2; i <= filter_size/2; ++i) {
            double value = std::exp(-(i * i) / (2 * sigma * sigma));
            kernel.push_back(value);
            sum += value;
        }

        // Normalize kernel
        for (auto& value : kernel) {
            value /= sum;
        }

        // Apply convolution (simplified boundary handling)
        std::vector<double> filtered_input = input;
        for (size_t i = filter_size/2; i < input.size() - filter_size/2; ++i) {
            double filtered_value = 0.0;
            for (int j = 0; j < filter_size; ++j) {
                filtered_value += input[i - filter_size/2 + j] * kernel[j];
            }
            filtered_input[i] = filtered_value;
        }

        output = filtered_input;
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Gaussian filter application failed: " + std::string(e.what()));
        return false;
    }
}

bool SurfaceFinishAnalyzer::apply_robust_filter(const std::vector<SurfacePoint>& points, std::vector<SurfacePoint>& filtered_points) {
    // Apply robust statistical filtering
    filtered_points = points;
    return remove_outlier_points(filtered_points, 2.5); // Remove points beyond 2.5 sigma
}

bool SurfaceFinishAnalyzer::remove_outlier_points(std::vector<SurfacePoint>& points, double threshold_std) {
    try {
        if (points.size() < 3) return false;

        std::vector<double> heights;
        for (const auto& point : points) {
            heights.push_back(point.z);
        }

        double mean_height = calculate_mean(heights);
        double std_dev_height = calculate_standard_deviation(heights);

        // Remove points beyond threshold standard deviations
        auto new_end = std::remove_if(points.begin(), points.end(),
            [mean_height, std_dev_height, threshold_std](const SurfacePoint& point) {
                double z_score = std::abs(point.z - mean_height) / std_dev_height;
                return z_score > threshold_std;
            });

        size_t removed_count = std::distance(new_end, points.end());
        points.erase(new_end, points.end());

        LOG_INFO("Removed " + std::to_string(removed_count) + " outlier points (threshold: " +
                 std::to_string(threshold_std) + "σ)");
        return removed_count > 0;
    } catch (const std::exception& e) {
        LOG_ERROR("Outlier removal failed: " + std::string(e.what()));
        return false;
    }
}

double SurfaceFinishAnalyzer::calculate_surface_quality_score(const RoughnessMeasurement& measurement) const {
    double score = 100.0;

    // Deduct points based on roughness parameters
    if (measurement.ra > 3.2) score -= (measurement.ra - 3.2) * 10; // Penalize above 3.2μm Ra
    if (measurement.rq > 4.0) score -= (measurement.rq - 4.0) * 8;   // Penalize above 4.0μm Rq
    if (measurement.rz > 12.5) score -= (measurement.rz - 12.5) * 5; // Penalize above 12.5μm Rz

    // Penalize for defects
    int defect_count = std::count_if(measurement.detected_defects.begin(), measurement.detected_defects.end(),
        [](SurfaceDefectType defect) { return defect != SurfaceDefectType::NONE; });

    score -= defect_count * 5; // 5 points per defect

    // Special penalties for critical defects
    if (std::find(measurement.detected_defects.begin(), measurement.detected_defects.end(),
                 SurfaceDefectType::WARPING) != measurement.detected_defects.end()) {
        score -= 15; // Extra penalty for warping
    }

    if (std::find(measurement.detected_defects.begin(), measurement.detected_defects.end(),
                 SurfaceDefectType::STAIR_STEPPING) != measurement.detected_defects.end()) {
        score -= 10; // Penalty for stair stepping
    }

    return std::max(0.0, std::min(100.0, score));
}

bool SurfaceFinishAnalyzer::assess_surface_uniformity(const std::vector<SurfaceRegion>& regions, double& uniformity_score) {
    try {
        if (regions.empty()) {
            uniformity_score = 0.0;
            return false;
        }

        if (regions.size() == 1) {
            uniformity_score = 100.0; // Single region is perfectly uniform
            return true;
        }

        // Calculate Ra values for all regions
        std::vector<double> ra_values;
        for (const auto& region : regions) {
            ra_values.push_back(region.roughness_data.ra);
        }

        // Calculate coefficient of variation
        double mean_ra = calculate_mean(ra_values);
        double std_dev_ra = calculate_standard_deviation(ra_values);

        double coefficient_of_variation = (mean_ra > 0) ? (std_dev_ra / mean_ra) : 0.0;

        // Convert to uniformity score (lower variation = higher uniformity)
        uniformity_score = std::max(0.0, 100.0 - (coefficient_of_variation * 200.0));

        LOG_INFO("Surface uniformity assessed: " + std::to_string(uniformity_score) +
                 " (CoV: " + std::to_string(coefficient_of_variation) + ")");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Surface uniformity assessment failed: " + std::string(e.what()));
        return false;
    }
}

QualityLevel SurfaceFinishAnalyzer::determine_surface_quality_level(double score) const {
    if (score >= 95.0) return QualityLevel::EXCEPTIONAL;
    if (score >= 85.0) return QualityLevel::EXCELLENT;
    if (score >= 75.0) return QualityLevel::GOOD;
    if (score >= 60.0) return QualityLevel::BASIC;
    return QualityLevel::UNACCEPTABLE;
}

// Additional helper methods
double SurfaceFinishAnalyzer::calculate_mean(const std::vector<double>& values) const {
    if (values.empty()) return 0.0;
    return std::accumulate(values.begin(), values.end(), 0.0) / values.size();
}

double SurfaceFinishAnalyzer::calculate_standard_deviation(const std::vector<double>& values) const {
    if (values.size() < 2) return 0.0;

    double mean = calculate_mean(values);
    double variance = 0.0;

    for (const auto& value : values) {
        variance += (value - mean) * (value - mean);
    }

    return std::sqrt(variance / (values.size() - 1));
}

double SurfaceFinishAnalyzer::calculate_parameter_score(double measured_value, double target_value) const {
    if (target_value <= 0.0) return 100.0; // No target specified

    double ratio = measured_value / target_value;

    if (ratio <= 0.5) return 100.0;      // Excellent
    if (ratio <= 0.75) return 90.0;     // Good
    if (ratio <= 1.0) return 75.0;      // Acceptable
    if (ratio <= 1.5) return 50.0;      // Marginal
    return 25.0;                         // Poor
}

double SurfaceFinishAnalyzer::calculate_texture_direction(const std::vector<SurfacePoint>& points) const {
    // Simplified texture direction calculation
    // In a real implementation, this would use more sophisticated directional analysis
    return 0.0; // Default to 0 degrees (isotropic)
}

double SurfaceFinishAnalyzer::calculate_stair_stepping_severity(const std::vector<SurfacePoint>& points) const {
    // Calculate severity based on step height and visibility
    std::vector<double> heights;
    for (const auto& point : points) {
        heights.push_back(point.z);
    }

    double height_range = *std::max_element(heights.begin(), heights.end()) -
                          *std::min_element(heights.begin(), heights.end());

    return std::min(height_range / 0.1, 1.0); // Normalize to 0-1 range
}

double SurfaceFinishAnalyzer::calculate_warping_severity(const std::vector<SurfacePoint>& points) const {
    // Calculate warping severity based on deviation from ideal plane
    std::vector<Eigen::Vector3d> eigen_points;
    for (const auto& point : points) {
        eigen_points.emplace_back(point.x, point.y, point.z);
    }

    // Calculate centroid
    Eigen::Vector3d centroid(0, 0, 0);
    for (const auto& p : eigen_points) {
        centroid += p;
    }
    centroid /= eigen_points.size();

    // Calculate covariance matrix
    Eigen::Matrix3d covariance = Eigen::Matrix3d::Zero();
    for (const auto& p : eigen_points) {
        Eigen::Vector3d centered = p - centroid;
        covariance += centered * centered.transpose();
    }
    covariance /= eigen_points.size();

    // Find plane normal
    Eigen::SelfAdjointEigenSolver<Eigen::Matrix3d> eigen_solver(covariance);
    Eigen::Vector3d plane_normal = eigen_solver.eigenvectors().col(0);

    // Calculate maximum deviation
    double max_deviation = 0.0;
    for (const auto& point : points) {
        Eigen::Vector3d p(point.x, point.y, point.z);
        double deviation = std::abs((p - centroid).dot(plane_normal));
        max_deviation = std::max(max_deviation, deviation);
    }

    return std::min(max_deviation / 1.0, 1.0); // Normalize to 0-1 range (1mm max)
}

double SurfaceFinishAnalyzer::calculate_overall_surface_score(const SurfaceFinishReport& report) const {
    if (report.regional_scores.empty()) return 0.0;

    // Weighted average of regional scores
    double total_score = 0.0;
    double total_weight = 0.0;

    for (const auto& region : report.analyzed_regions) {
        auto score_it = report.regional_scores.find(region.region_id);
        if (score_it != report.regional_scores.end()) {
            double weight = region.is_critical ? 2.0 : 1.0; // Critical regions weighted 2x
            total_score += score_it->second * weight;
            total_weight += weight;
        }
    }

    double base_score = (total_weight > 0) ? (total_score / total_weight) : 0.0;

    // Adjust for surface uniformity
    double uniformity_bonus = report.surface_uniformity * 0.2; // Up to 20% bonus for uniformity

    return std::min(100.0, base_score + uniformity_bonus);
}

void SurfaceFinishAnalyzer::generate_surface_recommendations(const SurfaceFinishReport& report,
                                                           std::vector<std::string>& recommendations) {
    recommendations.clear();

    // Analyze roughness values
    if (report.mean_roughness_ra > 6.3) {
        recommendations.push_back("Consider reducing layer height to improve surface finish");
    }

    if (report.roughness_std_dev > 2.0) {
        recommendations.push_back("Surface roughness varies significantly - check print consistency");
    }

    // Analyze defects
    if (report.defect_counts[SurfaceDefectType::STAIR_STEPPING] > 0) {
        recommendations.push_back("Stair stepping detected - reduce layer height or use variable layer height");
    }

    if (report.defect_counts[SurfaceDefectType::STRINGING] > 0) {
        recommendations.push_back("Stringing detected - optimize retraction settings and temperature");
    }

    if (report.defect_counts[SurfaceDefectType::WARPING] > 0) {
        recommendations.push_back("Warping detected - improve bed adhesion and cooling");
    }

    // Analyze uniformity
    if (report.surface_uniformity < 70.0) {
        recommendations.push_back("Poor surface uniformity - check nozzle consistency and leveling");
    }

    if (recommendations.empty()) {
        recommendations.push_back("Surface quality meets standards - current settings are optimal");
    }
}

void SurfaceFinishAnalyzer::compile_defect_summary(const std::vector<RoughnessMeasurement>& measurements,
                                                  std::unordered_map<SurfaceDefectType, int>& defect_counts,
                                                  std::vector<std::string>& critical_issues) {
    defect_counts.clear();
    critical_issues.clear();

    for (const auto& measurement : measurements) {
        for (const auto& defect : measurement.detected_defects) {
            if (defect != SurfaceDefectType::NONE) {
                defect_counts[defect]++;
            }
        }
    }

    // Identify critical issues
    if (defect_counts[SurfaceDefectType::WARPING] > 0) {
        critical_issues.push_back("Warping detected - may affect part functionality");
    }

    if (defect_counts[SurfaceDefectType::DELAMINATION] > 0) {
        critical_issues.push_back("Layer delamination detected - structural integrity compromised");
    }

    if (defect_counts[SurfaceDefectType::CRACKS] > 0) {
        critical_issues.push_back("Surface cracks detected - part may fail under load");
    }
}

std::string SurfaceFinishAnalyzer::get_technology_name(SurfaceMeasurementTechnology technology) const {
    switch (technology) {
        case SurfaceMeasurementTechnology::CONTACT_PROFILOMETER: return "Contact Profilometer";
        case SurfaceMeasurementTechnology::OPTICAL_INTERFEROMETRY: return "Optical Interferometry";
        case SurfaceMeasurementTechnology::CONFOCAL_MICROSCOPY: return "Confocal Microscopy";
        case SurfaceMeasurementTechnology::FOCUS_VARIATION: return "Focus Variation";
        case SurfaceMeasurementTechnology::ATOMIC_FORCE_MICROSCOPY: return "Atomic Force Microscopy";
        case SurfaceMeasurementTechnology::LASER_SCANNING: return "Laser Scanning";
        case SurfaceMeasurementTechnology::STRUCTURED_LIGHT: return "Structured Light";
        case SurfaceMeasurementTechnology::PHOTOGRAMMETRY: return "Photogrammetry";
        default: return "Unknown Technology";
    }
}

std::string SurfaceFinishAnalyzer::get_defect_name(SurfaceDefectType defect) const {
    switch (defect) {
        case SurfaceDefectType::NONE: return "No Defects";
        case SurfaceDefectType::STAIR_STEPPING: return "Stair Stepping";
        case SurfaceDefectType::STRINGING: return "Stringing";
        case SurfaceDefectType::WARPING: return "Warping";
        case SurfaceDefectType::OVEREXTRUSION: return "Over-extrusion";
        case SurfaceDefectType::UNDEREXTRUSION: return "Under-extrusion";
        case SurfaceDefectType::SURFACE_PIMPLES: return "Surface Pimples";
        case SurfaceDefectType::CRACKS: return "Cracks";
        case SurfaceDefectType::DISCOLORATION: return "Discoloration";
        case SurfaceDefectType::GAPS: return "Gaps";
        case SurfaceDefectType::SPIKES: return "Spikes";
        case SurfaceDefectType::VOIDS: return "Voids";
        case SurfaceDefectType::DELAMINATION: return "Delamination";
        case SurfaceDefectType::BED_ADHESION_ISSUES: return "Bed Adhesion Issues";
        case SurfaceDefectType::TEXTURE_VARIATION: return "Texture Variation";
        default: return "Unknown Defect";
    }
}

std::string SurfaceFinishAnalyzer::generate_html_surface_report(const SurfaceFinishReport& report) const {
    std::ostringstream html;

    html << R"(<!DOCTYPE html>
<html>
<head>
    <title>Surface Finish Analysis Report</title>
    <style>
        body { font-family: Arial, sans-serif; margin: 20px; }
        .header { background-color: #059669; color: white; padding: 20px; border-radius: 5px; }
        .metric { margin: 10px 0; padding: 15px; border: 1px solid #ddd; border-radius: 5px; }
        .excellent { background-color: #d1fae5; border-color: #10b981; }
        .good { background-color: #dbeafe; border-color: #3b82f6; }
        .warning { background-color: #fef3c7; border-color: #f59e0b; }
        .critical { background-color: #fee2e2; border-color: #ef4444; }
        .score { font-size: 24px; font-weight: bold; text-align: center; }
        table { width: 100%; border-collapse: collapse; margin: 10px 0; }
        th, td { padding: 8px; text-align: left; border-bottom: 1px solid #ddd; }
        th { background-color: #f2f2f2; }
        .defect-indicator { display: inline-block; width: 12px; height: 12px; border-radius: 50%; margin-right: 5px; }
        .defect-none { background-color: #10b981; }
        .defect-minor { background-color: #f59e0b; }
        .defect-major { background-color: #ef4444; }
    </style>
</head>
<body>
    <div class="header">
        <h1>Surface Finish Analysis Report</h1>
        <p><strong>Report ID:</strong> )" << report.report_id << R"(</p>
        <p><strong>Specimen:</strong> )" << report.specimen_name << R"(</p>
        <p><strong>Date:</strong> )" << std::chrono::system_clock::to_time_t(report.analysis_start) << R"(</p>
    </div>

    <div class="metric )" << get_quality_class(report.overall_quality_level) << R"(">
        <div class="score">Score: )" << std::fixed << std::setprecision(1) << report.overall_surface_score << R"(</div>
        <h3>Overall Surface Quality</h3>
        <p><strong>Level:</strong> )" << get_quality_level_string(report.overall_quality_level) << R"(</p>
        <p><strong>Standards Met:</strong> )" << (report.meets_quality_standards ? "✓ Yes" : "✗ No") << R"(</p>
        <p><strong>Mean Roughness:</strong> Ra )" << std::fixed << std::setprecision(2) << report.mean_roughness_ra << R"(μm</p>
        <p><strong>Surface Uniformity:</strong> )" << std::fixed << std::setprecision(1) << report.surface_uniformity << R"(%</p>
    </div>

    <div class="metric">
        <h3>Regional Analysis</h3>
        <table>
            <tr><th>Region</th><th>Area (mm²)</th><th>Ra (μm)</th><th>Rq (μm)</th><th>Quality</th><th>Critical</th></tr>)";

    for (const auto& region : report.analyzed_regions) {
        html << "<tr><td>" << region.region_id << "</td>"
             << "<td>" << std::fixed << std::setprecision(1) << region.area_mm2 << "</td>"
             << "<td>" << std::fixed << std::setprecision(2) << region.roughness_data.ra << "</td>"
             << "<td>" << std::fixed << std::setprecision(2) << region.roughness_data.rq << "</td>"
             << "<td>" << std::fixed << std::setprecision(1) << region.roughness_data.roughness_score << "</td>"
             << "<td>" << (region.is_critical ? "Yes" : "No") << "</td></tr>";
    }

    html << R"(
        </table>
    </div>

    <div class="metric">
        <h3>Defect Summary</h3>
        <table>
            <tr><th>Defect Type</th><th>Count</th><th>Severity</th></tr>)";

    for (const auto& [defect_type, count] : report.defect_counts) {
        if (count > 0) {
            std::string severity_class;
            if (defect_type == SurfaceDefectType::WARPING || defect_type == SurfaceDefectType::CRACKS) {
                severity_class = "defect-major";
            } else if (defect_type == SurfaceDefectType::STAIR_STEPPING || defect_type == SurfaceDefectType::STRINGING) {
                severity_class = "defect-minor";
            } else {
                severity_class = "defect-none";
            }

            html << "<tr><td><span class=\"defect-indicator " << severity_class << "\"></span>"
                 << get_defect_name(defect_type) << "</td>"
                 << "<td>" << count << "</td>"
                 << "<td>" << get_severity_string(defect_type) << "</td></tr>";
        }
    }

    html << R"(
        </table>
    </div>

    <div class="metric">
        <h3>Critical Issues</h3>
        <ul>)";

    for (const auto& issue : report.critical_issues) {
        html << "<li>" << issue << "</li>";
    }

    if (report.critical_issues.empty()) {
        html << "<li>No critical issues identified</li>";
    }

    html << R"(</ul>
    </div>

    <div class="metric">
        <h3>Recommendations</h3>
        <ul>)";

    for (const auto& recommendation : report.improvement_recommendations) {
        html << "<li>" << recommendation << "</li>";
    }

    html << R"(</ul>
    </div>

    <div class="metric">
        <h3>Analysis Details</h3>
        <p><strong>Analysis Time:</strong> )" << report.total_analysis_time.count() << R"( seconds</p>
        <p><strong>Technology:</strong> )" << get_technology_name(report.primary_technology) << R"(</p>
        <p><strong>Regions Analyzed:</strong> )" << report.analyzed_regions.size() << R"(</p>
        <p><strong>Max Roughness:</strong> Ra )" << std::fixed << std::setprecision(2) << report.max_roughness_ra << R"(μm</p>
        <p><strong>Roughness Std Dev:</strong> ±)" << std::fixed << std::setprecision(2) << report.roughness_std_dev << R"(μm</p>
    </div>

</body>
</html>)";

    return html.str();
}

std::string SurfaceFinishAnalyzer::generate_json_surface_report(const SurfaceFinishReport& report) const {
    json report_json;

    report_json["report_id"] = report.report_id;
    report_json["specimen_name"] = report.specimen_name;
    report_json["analysis_type"] = report.analysis_type;
    report_json["overall_surface_score"] = report.overall_surface_score;
    report_json["meets_quality_standards"] = report.meets_quality_standards;
    report_json["overall_quality_level"] = static_cast<int>(report.overall_quality_level);
    report_json["mean_roughness_ra"] = report.mean_roughness_ra;
    report_json["max_roughness_ra"] = report.max_roughness_ra;
    report_json["roughness_std_dev"] = report.roughness_std_dev;
    report_json["surface_uniformity"] = report.surface_uniformity;

    // Analysis metadata
    report_json["analysis_start"] = std::chrono::system_clock::to_time_t(report.analysis_start);
    report_json["analysis_end"] = std::chrono::system_clock::to_time_t(report.analysis_end);
    report_json["total_analysis_time_seconds"] = report.total_analysis_time.count();
    report_json["primary_technology"] = static_cast<int>(report.primary_technology);

    // Regional data
    json regions_array = json::array();
    for (const auto& region : report.analyzed_regions) {
        json region_obj;
        region_obj["region_id"] = region.region_id;
        region_obj["area_mm2"] = region.area_mm2;
        region_obj["is_critical"] = region.is_critical;
        region_obj["roughness_data"] = {
            {"measurement_id", region.roughness_data.measurement_id},
            {"ra", region.roughness_data.ra},
            {"rq", region.roughness_data.rq},
            {"rz", region.roughness_data.rz},
            {"rt", region.roughness_data.rt},
            {"roughness_score", region.roughness_data.roughness_score},
            {"meets_specifications", region.roughness_data.meets_specifications},
            {"texture_type", static_cast<int>(region.roughness_data.texture_type)}
        };
        regions_array.push_back(region_obj);
    }
    report_json["analyzed_regions"] = regions_array;

    // Regional scores
    json regional_scores_obj;
    for (const auto& [region_id, score] : report.regional_scores) {
        regional_scores_obj[region_id] = score;
    }
    report_json["regional_scores"] = regional_scores_obj;

    // Defect summary
    json defects_obj;
    for (const auto& [defect_type, count] : report.defect_counts) {
        defects_obj[get_defect_name(defect_type)] = count;
    }
    report_json["defect_counts"] = defects_obj;

    // Recommendations
    report_json["improvement_recommendations"] = report.improvement_recommendations;
    report_json["critical_issues"] = report.critical_issues;

    return report_json.dump(4);
}

std::string SurfaceFinishAnalyzer::generate_csv_surface_data(const SurfaceFinishReport& report) const {
    std::ostringstream csv;

    // CSV header
    csv << "Region ID,Area (mm²),Critical,Ra (μm),Rq (μm),Rz (μm),Rt (μm),";
    csv << "Quality Score,Meets Specs,Texture Type,Defect Count\n";

    for (const auto& region : report.analyzed_regions) {
        csv << region.region_id << ",";
        csv << region.area_mm2 << ",";
        csv << (region.is_critical ? "Yes" : "No") << ",";
        csv << std::fixed << std::setprecision(3) << region.roughness_data.ra << ",";
        csv << std::fixed << std::setprecision(3) << region.roughness_data.rq << ",";
        csv << std::fixed << std::setprecision(3) << region.roughness_data.rz << ",";
        csv << std::fixed << std::setprecision(3) << region.roughness_data.rt << ",";
        csv << std::fixed << std::setprecision(1) << region.roughness_data.roughness_score << ",";
        csv << (region.roughness_data.meets_specifications ? "Yes" : "No") << ",";
        csv << static_cast<int>(region.roughness_data.texture_type) << ",";
        csv << region.roughness_data.detected_defects.size() << "\n";
    }

    return csv.str();
}

std::string SurfaceFinishAnalyzer::generate_defect_visualization_data(const std::vector<SurfacePoint>& points,
                                                                    const std::vector<SurfaceDefectType>& defects) const {
    // Generate JSON data for defect visualization
    json defect_data;

    json points_array = json::array();
    for (const auto& point : points) {
        json point_obj;
        point_obj["x"] = point.x;
        point_obj["y"] = point.y;
        point_obj["z"] = point.z;
        point_obj["intensity"] = point.intensity;
        points_array.push_back(point_obj);
    }
    defect_data["points"] = points_array;

    json defects_array = json::array();
    for (const auto& defect : defects) {
        defects_array.push_back(static_cast<int>(defect));
    }
    defect_data["defects"] = defects_array;

    return defect_data.dump();
}

std::string SurfaceFinishAnalyzer::get_quality_class(QualityLevel level) const {
    switch (level) {
        case QualityLevel::EXCEPTIONAL:
        case QualityLevel::MARKET_LEADING:
            return "excellent";
        case QualityLevel::EXCELLENT:
        case QualityLevel::GOOD:
            return "good";
        case QualityLevel::BASIC:
            return "warning";
        case QualityLevel::UNACCEPTABLE:
            return "critical";
        default:
            return "";
    }
}

std::string SurfaceFinishAnalyzer::get_quality_level_string(QualityLevel level) const {
    switch (level) {
        case QualityLevel::UNACCEPTABLE: return "Unacceptable";
        case QualityLevel::BASIC: return "Basic";
        case QualityLevel::GOOD: return "Good";
        case QualityLevel::EXCELLENT: return "Excellent";
        case QualityLevel::EXCEPTIONAL: return "Exceptional";
        case QualityLevel::MARKET_LEADING: return "Market Leading";
        default: return "Unknown";
    }
}

std::string SurfaceFinishAnalyzer::get_severity_string(SurfaceDefectType defect) const {
    switch (defect) {
        case SurfaceDefectType::WARPING:
        case SurfaceDefectType::CRACKS:
        case SurfaceDefectType::DELAMINATION:
            return "Major";
        case SurfaceDefectType::STAIR_STEPPING:
        case SurfaceDefectType::STRINGING:
        case SurfaceDefectType::GAPS:
            return "Moderate";
        default:
            return "Minor";
    }
}

// Automated surface inspection implementation
AutomatedSurfaceInspection::AutomatedSurfaceInspection()
    : inspection_timeout_(std::chrono::seconds(600)), inspection_running_(false),
      inspection_paused_(false) {}

AutomatedSurfaceInspection::~AutomatedSurfaceInspection() {
    if (inspection_running_) {
        abort_inspection();
    }
}

bool AutomatedSurfaceInspection::load_inspection_workflow(const std::string& workflow_file) {
    try {
        std::ifstream file(workflow_file);
        if (!file.is_open()) {
            LOG_ERROR("Cannot open inspection workflow file: " + workflow_file);
            return false;
        }

        json config;
        file >> config;

        inspection_steps_.clear();

        for (const auto& step_data : config["steps"]) {
            InspectionStep step;
            step.step_id = step_data["step_id"];
            step.description = step_data["description"];
            step.region_id = step_data["region_id"];
            step.resolution_mm = step_data["resolution_mm"];
            step.scan_area_mm2 = step_data["scan_area_mm2"];
            step.timeout = std::chrono::seconds(step_data["timeout_seconds"]);
            step.is_critical = step_data["is_critical"];

            // Parse technology
            std::string tech_str = step_data["technology"];
            if (tech_str == "contact_profilometer") {
                step.technology = SurfaceMeasurementTechnology::CONTACT_PROFILOMETER;
            } else if (tech_str == "optical_interferometry") {
                step.technology = SurfaceMeasurementTechnology::OPTICAL_INTERFEROMETRY;
            } else if (tech_str == "confocal_microscopy") {
                step.technology = SurfaceMeasurementTechnology::CONFOCAL_MICROSCOPY;
            }

            // Parse parameters to measure
            if (step_data.contains("parameters")) {
                for (const auto& param : step_data["parameters"]) {
                    std::string param_str = param;
                    if (param_str == "RA") step.parameters_to_measure.push_back(RoughnessParameter::RA);
                    else if (param_str == "RQ") step.parameters_to_measure.push_back(RoughnessParameter::RQ);
                    else if (param_str == "RZ") step.parameters_to_measure.push_back(RoughnessParameter::RZ);
                }
            }

            inspection_steps_.push_back(step);
        }

        inspection_timeout_ = std::chrono::seconds(config["timeout_seconds"]);

        LOG_INFO("Loaded inspection workflow with " + std::to_string(inspection_steps_.size()) + " steps");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to load inspection workflow: " + std::string(e.what()));
        return false;
    }
}

bool AutomatedSurfaceInspection::save_inspection_workflow(const std::string& workflow_file) const {
    try {
        json config;
        json steps_array = json::array();

        for (const auto& step : inspection_steps_) {
            json step_obj;
            step_obj["step_id"] = step.step_id;
            step_obj["description"] = step.description;
            step_obj["region_id"] = step.region_id;
            step_obj["resolution_mm"] = step.resolution_mm;
            step_obj["scan_area_mm2"] = step.scan_area_mm2;
            step_obj["timeout_seconds"] = step.timeout.count();
            step_obj["is_critical"] = step.is_critical;

            // Convert technology to string
            switch (step.technology) {
                case SurfaceMeasurementTechnology::CONTACT_PROFILOMETER:
                    step_obj["technology"] = "contact_profilometer";
                    break;
                case SurfaceMeasurementTechnology::OPTICAL_INTERFEROMETRY:
                    step_obj["technology"] = "optical_interferometry";
                    break;
                case SurfaceMeasurementTechnology::CONFOCAL_MICROSCOPY:
                    step_obj["technology"] = "confocal_microscopy";
                    break;
                default:
                    step_obj["technology"] = "unknown";
                    break;
            }

            // Convert parameters to strings
            json params_array = json::array();
            for (const auto& param : step.parameters_to_measure) {
                switch (param) {
                    case RoughnessParameter::RA: params_array.push_back("RA"); break;
                    case RoughnessParameter::RQ: params_array.push_back("RQ"); break;
                    case RoughnessParameter::RZ: params_array.push_back("RZ"); break;
                    default: break;
                }
            }
            step_obj["parameters"] = params_array;

            steps_array.push_back(step_obj);
        }

        config["steps"] = steps_array;
        config["timeout_seconds"] = inspection_timeout_.count();

        std::ofstream file(workflow_file);
        file << std::setw(4) << config << std::endl;

        LOG_INFO("Saved inspection workflow with " + std::to_string(inspection_steps_.size()) + " steps");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to save inspection workflow: " + std::string(e.what()));
        return false;
    }
}

bool AutomatedSurfaceInspection::add_inspection_step(const InspectionStep& step) {
    inspection_steps_.push_back(step);
    LOG_INFO("Added inspection step: " + step.step_id);
    return true;
}

bool AutomatedSurfaceInspection::remove_inspection_step(const std::string& step_id) {
    auto it = std::find_if(inspection_steps_.begin(), inspection_steps_.end(),
                          [&step_id](const InspectionStep& step) {
                              return step.step_id == step_id;
                          });

    if (it != inspection_steps_.end()) {
        inspection_steps_.erase(it);
        LOG_INFO("Removed inspection step: " + step_id);
        return true;
    }
    return false;
}

bool AutomatedSurfaceInspection::execute_surface_inspection(const std::string& specimen_name,
                                                           InspectionResult& result) {
    if (inspection_running_) {
        LOG_ERROR("Inspection is already running");
        return false;
    }

    if (!validate_inspection_workflow()) {
        LOG_ERROR("Inspection workflow validation failed");
        return false;
    }

    LOG_INFO("Starting surface inspection for specimen: " + specimen_name);

    result.inspection_id = generate_uuid();
    result.completed_successfully = false;
    result.surface_report.specimen_name = specimen_name;

    // Start inspection in separate thread
    execute_inspection_async(specimen_name);

    return true;
}

bool AutomatedSurfaceInspection::execute_inspection_step(const InspectionStep& step, RoughnessMeasurement& result) {
    LOG_INFO("Executing inspection step: " + step.step_id + " - " + step.description);

    // Configure measurement technology
    g_surface_finish_analyzer.configure_measurement_technology(step.technology, "{}");

    // Execute surface measurement
    bool success = g_surface_finish_analyzer.measure_surface_roughness(
        step.region_id, "specimen", step.technology, result);

    if (success) {
        LOG_INFO("Inspection step completed: " + step.step_id);
    } else {
        LOG_ERROR("Inspection step failed: " + step.step_id);
    }

    return success;
}

bool AutomatedSurfaceInspection::pause_inspection() {
    if (!inspection_running_) {
        return false;
    }

    inspection_paused_ = true;
    LOG_INFO("Inspection paused");
    return true;
}

bool AutomatedSurfaceInspection::resume_inspection() {
    if (!inspection_running_ || !inspection_paused_) {
        return false;
    }

    inspection_paused_ = false;
    LOG_INFO("Inspection resumed");
    return true;
}

bool AutomatedSurfaceInspection::abort_inspection() {
    if (!inspection_running_) {
        return false;
    }

    inspection_running_ = false;
    inspection_paused_ = false;

    if (inspection_thread_.joinable()) {
        inspection_thread_.join();
    }

    LOG_INFO("Inspection aborted");
    return true;
}

bool AutomatedSurfaceInspection::is_inspection_running() const {
    return inspection_running_;
}

double AutomatedSurfaceInspection::get_inspection_progress() const {
    if (!inspection_running_ || inspection_steps_.empty()) {
        return 0.0;
    }

    size_t completed_steps = std::count_if(inspection_steps_.begin(), inspection_steps_.end(),
        [this](const InspectionStep& step) {
            return std::find(current_step_id_.begin(), current_step_id_.end(), step.step_id) != current_step_id_.end();
        });

    return (static_cast<double>(completed_steps) / inspection_steps_.size()) * 100.0;
}

std::string AutomatedSurfaceInspection::get_current_step() const {
    return current_step_id_;
}

std::vector<std::string> AutomatedSurfaceInspection::get_inspection_status() const {
    std::vector<std::string> status;

    if (inspection_running_) {
        status.push_back("Status: Running");
        if (inspection_paused_) {
            status.push_back("State: Paused");
        } else {
            status.push_back("State: Active");
        }
        status.push_back("Progress: " + std::to_string(get_inspection_progress()) + "%");
        status.push_back("Current Step: " + get_current_step());
    } else {
        status.push_back("Status: Idle");
    }

    return status;
}

bool AutomatedSurfaceInspection::validate_inspection_workflow() const {
    // Check for required fields in each step
    for (const auto& step : inspection_steps_) {
        if (step.step_id.empty() || step.region_id.empty()) {
            LOG_ERROR("Invalid inspection step: missing required fields");
            return false;
        }
        if (step.resolution_mm <= 0 || step.scan_area_mm2 <= 0) {
            LOG_ERROR("Invalid inspection step: invalid dimensions");
            return false;
        }
    }

    return true;
}

void AutomatedSurfaceInspection::execute_inspection_async(const std::string& specimen_name) {
    inspection_running_ = true;
    inspection_paused_ = false;
    current_step_id_.clear();

    inspection_thread_ = std::thread([this, specimen_name]() {
        PerformanceTimer timer;
        timer.start();

        InspectionResult result;
        result.inspection_id = generate_uuid();
        result.surface_report.specimen_name = specimen_name;
        result.surface_report.analysis_start = std::chrono::system_clock::now();

        LOG_INFO("Surface inspection execution started");

        std::vector<std::string> region_ids;
        for (const auto& step : inspection_steps_) {
            region_ids.push_back(step.region_id);
        }

        for (const auto& step : inspection_steps_) {
            if (!inspection_running_) {
                LOG_INFO("Inspection aborted during execution");
                result.completed_successfully = false;
                break;
            }

            while (inspection_paused_) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }

            current_step_id_ = step.step_id;

            RoughnessMeasurement measurement;
            if (execute_inspection_step(step, measurement)) {
                result.completed_steps.push_back(step.step_id);

                // Add measurement to surface report
                SurfaceRegion region;
                region.region_id = step.region_id;
                region.roughness_data = measurement;
                result.surface_report.analyzed_regions.push_back(region);
                result.surface_report.regional_scores[step.region_id] = measurement.roughness_score;

                log_inspection_event("Step completed: " + step.step_id);
            } else {
                result.failed_steps.push_back(step.step_id);
                if (step.is_critical) {
                    LOG_ERROR("Critical step failed: " + step.step_id);
                    result.completed_successfully = false;
                    break;
                } else {
                    LOG_WARNING("Non-critical step failed: " + step.step_id);
                    result.warnings.push_back("Step failed: " + step.step_id);
                }
            }
        }

        result.execution_time = std::chrono::duration_cast<std::chrono::seconds>(timer.stop());
        result.surface_report.analysis_end = std::chrono::system_clock::now();
        result.surface_report.total_analysis_time = result.execution_time;

        // Calculate final surface quality score
        result.surface_report.overall_surface_score = g_surface_finish_analyzer.calculate_overall_surface_score(result.surface_report);
        result.surface_report.overall_quality_level = g_surface_finish_analyzer.determine_surface_quality_level(result.surface_report.overall_surface_score);
        result.surface_report.meets_quality_standards = result.surface_report.overall_quality_level >= QualityLevel::GOOD;

        result.completed_successfully = result.failed_steps.empty() && !result.completed_steps.empty();

        inspection_running_ = false;
        current_step_id_.clear();

        LOG_INFO("Surface inspection " + (result.completed_successfully ? "completed successfully" : "failed") +
                 " in " + std::to_string(result.execution_time.count()) + " seconds");
    });
}

void AutomatedSurfaceInspection::handle_inspection_error(const std::string& step_id, const std::string& error) {
    LOG_ERROR("Inspection error in step " + step_id + ": " + error);
}

void AutomatedSurfaceInspection::log_inspection_event(const std::string& event) {
    LOG_INFO("Inspection event: " + event);
}

// Convenience functions
bool initialize_surface_analysis() {
    return g_surface_finish_analyzer.initialize_surface_analysis_system("qa_data/surface_config.json");
}

bool analyze_specimen_surface_finish(const std::string& specimen_name,
                                     SurfaceFinishReport& report) {
    std::vector<std::string> regions = {"Top_Surface", "Side_Surface", "Bottom_Surface"};
    return g_surface_finish_analyzer.perform_comprehensive_surface_analysis(specimen_name, regions, report);
}

bool check_surface_quality_compliance(const std::string& specimen_name,
                                     bool& meets_standards) {
    SurfaceFinishReport report;
    if (!analyze_specimen_surface_finish(specimen_name, report)) {
        return false;
    }

    meets_standards = report.meets_quality_standards;
    return true;
}

std::string generate_surface_finish_report() {
    SurfaceFinishReport report;
    analyze_specimen_surface_finish("Test_Specimen", report);
    g_surface_finish_analyzer.generate_surface_report(report, "html");
    return "Surface finish report generated successfully";
}

bool setup_automated_surface_inspection() {
    AutomatedSurfaceInspection inspection;

    // Create a default inspection workflow
    std::vector<AutomatedSurfaceInspection::InspectionStep> steps = {
        {"step_1", "Measure top surface roughness", "Top_Surface",
         SurfaceMeasurementTechnology::OPTICAL_INTERFEROMETRY, 0.01, 25.0,
         {RoughnessParameter::RA, RoughnessParameter::RQ}, std::chrono::seconds(60), true},
        {"step_2", "Measure side surface roughness", "Side_Surface",
         SurfaceMeasurementTechnology::CONTACT_PROFILOMETER, 0.005, 10.0,
         {RoughnessParameter::RA, RoughnessParameter::RZ}, std::chrono::seconds(45), true},
        {"step_3", "Measure bottom surface roughness", "Bottom_Surface",
         SurfaceMeasurementTechnology::CONFOCAL_MICROSCOPY, 0.005, 25.0,
         {RoughnessParameter::RA, RoughnessParameter::RQ}, std::chrono::seconds(90), false}
    };

    for (const auto& step : steps) {
        inspection.add_inspection_step(step);
    }

    return inspection.save_inspection_workflow("qa_data/default_surface_inspection.json");
}

} // namespace quality
} // namespace turbo_snail