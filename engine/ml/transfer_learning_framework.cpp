/**
 * @file transfer_learning_framework.cpp
 * @brief Transfer learning system for new materials and printers
 */

#include "ml_optimization_system.hpp"
#include "../../utils/logging.hpp"
#include "../../utils/performance_timer.hpp"
#include <algorithm>
#include <numeric>
#include <cmath>
#include <fstream>

namespace turbo_snail {
namespace ml {

// =============================================================================
// Transfer Learning Manager Implementation
// =============================================================================

struct TransferLearningManager::Impl {
    struct MaterialProfile {
        std::string name;
        std::map<std::string, double> properties;
        std::vector<TrainingSample> training_data;
        double adaptation_score = 0.0;
        bool is_adapted = false;
    };

    struct PrinterProfile {
        std::string name;
        std::map<std::string, double> specifications;
        std::vector<TrainingSample> training_data;
        double adaptation_score = 0.0;
        bool is_adapted = false;
    };

    std::map<std::string, MaterialProfile> material_profiles;
    std::map<std::string, PrinterProfile> printer_profiles;

    // Pre-trained base models
    std::map<std::string, std::vector<double>> material_embeddings;
    std::map<std::string, std::vector<double>> printer_embeddings;

    // Transfer learning parameters
    double transfer_threshold = 0.7;
    double adaptation_rate = 0.1;
    int min_few_shot_samples = 5;

    void initialize_base_profiles() {
        // Initialize common material profiles with typical properties
        material_profiles["PLA"] = {
            "PLA",
            {
                {"melting_point", 180.0},
                {"glass_transition", 60.0},
                {"thermal_expansion", 68e-6},
                {"tensile_strength", 60.0},
                {"flexural_strength", 105.0},
                {"density", 1.24},
                {"shrinkage", 0.3},
                {"bed_adhesion", 0.8},
                {"warping_resistance", 0.7},
                {"layer_adhesion", 0.8}
            },
            {},
            1.0,
            true
        };

        material_profiles["ABS"] = {
            "ABS",
            {
                {"melting_point", 220.0},
                {"glass_transition", 105.0},
                {"thermal_expansion", 95e-6},
                {"tensile_strength", 40.0},
                {"flexural_strength", 65.0},
                {"density", 1.04},
                {"shrinkage", 1.5},
                {"bed_adhesion", 0.6},
                {"warping_resistance", 0.4},
                {"layer_adhesion", 0.7}
            },
            {},
            1.0,
            true
        };

        material_profiles["PETG"] = {
            "PETG",
            {
                {"melting_point", 230.0},
                {"glass_transition", 80.0},
                {"thermal_expansion", 75e-6},
                {"tensile_strength", 50.0},
                {"flexural_strength", 85.0},
                {"density", 1.27},
                {"shrinkage", 0.8},
                {"bed_adhesion", 0.7},
                {"warping_resistance", 0.6},
                {"layer_adhesion", 0.75}
            },
            {},
            1.0,
            true
        };

        // Initialize common printer profiles
        printer_profiles["Ender_3"] = {
            "Ender_3",
            {
                {"build_volume_x", 220.0},
                {"build_volume_y", 220.0},
                {"build_volume_z", 250.0},
                {"nozzle_size", 0.4},
                {"max_temp", 260.0},
                {"max_bed_temp", 110.0},
                {"max_speed", 180.0},
                {"precision_x", 0.012},
                {"precision_y", 0.012},
                {"precision_z", 0.0025},
                {"vibration_score", 0.3},
                {"thermal_stability", 0.6}
            },
            {},
            1.0,
            true
        };

        printer_profiles["Prusa_i3"] = {
            "Prusa_i3",
            {
                {"build_volume_x", 250.0},
                {"build_volume_y", 210.0},
                {"build_volume_z", 210.0},
                {"nozzle_size", 0.4},
                {"max_temp", 280.0},
                {"max_bed_temp", 120.0},
                {"max_speed", 200.0},
                {"precision_x", 0.010},
                {"precision_y", 0.010},
                {"precision_z", 0.0025},
                {"vibration_score", 0.2},
                {"thermal_stability", 0.8}
            },
            {},
            1.0,
            true
        };

        // Generate embeddings for known materials and printers
        generate_embeddings();
    }

    void generate_embeddings() {
        // Generate material embeddings based on properties
        for (auto& [name, profile] : material_profiles) {
            std::vector<double> embedding;
            for (const auto& [key, value] : profile.properties) {
                embedding.push_back(value);
            }
            material_embeddings[name] = normalize_embedding(embedding);
        }

        // Generate printer embeddings based on specifications
        for (auto& [name, profile] : printer_profiles) {
            std::vector<double> embedding;
            for (const auto& [key, value] : profile.specifications) {
                embedding.push_back(value);
            }
            printer_embeddings[name] = normalize_embedding(embedding);
        }
    }

    std::vector<double> normalize_embedding(const std::vector<double>& embedding) {
        if (embedding.empty()) return embedding;

        double magnitude = 0.0;
        for (double val : embedding) {
            magnitude += val * val;
        }
        magnitude = std::sqrt(magnitude);

        if (magnitude < 1e-10) return embedding;

        std::vector<double> normalized;
        for (double val : embedding) {
            normalized.push_back(val / magnitude);
        }

        return normalized;
    }

    double cosine_similarity(const std::vector<double>& a, const std::vector<double>& b) {
        if (a.size() != b.size() || a.empty()) return 0.0;

        double dot_product = 0.0;
        double magnitude_a = 0.0;
        double magnitude_b = 0.0;

        for (size_t i = 0; i < a.size(); ++i) {
            dot_product += a[i] * b[i];
            magnitude_a += a[i] * a[i];
            magnitude_b += b[i] * b[i];
        }

        magnitude_a = std::sqrt(magnitude_a);
        magnitude_b = std::sqrt(magnitude_b);

        if (magnitude_a < 1e-10 || magnitude_b < 1e-10) return 0.0;

        return dot_product / (magnitude_a * magnitude_b);
    }

    std::string find_most_similar_material(const std::map<std::string, double>& properties) {
        std::vector<double> target_embedding;
        for (const auto& [key, value] : properties) {
            target_embedding.push_back(value);
        }
        target_embedding = normalize_embedding(target_embedding);

        double max_similarity = 0.0;
        std::string most_similar;

        for (const auto& [name, embedding] : material_embeddings) {
            double similarity = cosine_similarity(target_embedding, embedding);
            if (similarity > max_similarity) {
                max_similarity = similarity;
                most_similar = name;
            }
        }

        return most_similar;
    }

    std::string find_most_similar_printer(const std::map<std::string, double>& specifications) {
        std::vector<double> target_embedding;
        for (const auto& [key, value] : specifications) {
            target_embedding.push_back(value);
        }
        target_embedding = normalize_embedding(target_embedding);

        double max_similarity = 0.0;
        std::string most_similar;

        for (const auto& [name, embedding] : printer_embeddings) {
            double similarity = cosine_similarity(target_embedding, embedding);
            if (similarity > max_similarity) {
                max_similarity = similarity;
                most_similar = name;
            }
        }

        return most_similar;
    }

    void adapt_parameters(MaterialProfile& target, const MaterialProfile& source, double adaptation_rate) {
        // Adapt parameters based on property differences
        if (target.properties.count("melting_point") && source.properties.count("melting_point")) {
            double temp_diff = target.properties["melting_point"] - source.properties["melting_point"];
            target.adaptation_score = std::max(0.0, 1.0 - std::abs(temp_diff) / 100.0);
        }

        if (target.properties.count("shrinkage") && source.properties.count("shrinkage")) {
            double shrinkage_diff = target.properties["shrinkage"] - source.properties["shrinkage"];
            target.adaptation_score *= std::max(0.0, 1.0 - std::abs(shrinkage_diff) / 2.0);
        }

        // Transfer training data with adaptation
        for (const auto& sample : source.training_data) {
            TrainingSample adapted_sample = sample;
            adapted_sample.material_type = target.name;

            // Adapt parameters based on property differences
            if (sample.parameters.nozzle_temperature > 0 &&
                target.properties.count("melting_point") && source.properties.count("melting_point")) {
                double temp_ratio = target.properties["melting_point"] / source.properties["melting_point"];
                adapted_sample.parameters.nozzle_temperature *= temp_ratio;
            }

            target.training_data.push_back(adapted_sample);
        }
    }

    void adapt_parameters(PrinterProfile& target, const PrinterProfile& source, double adaptation_rate) {
        // Adapt based on build volume differences
        if (target.specifications.count("build_volume_x") && source.specifications.count("build_volume_x")) {
            double volume_ratio = (target.specifications["build_volume_x"] * target.specifications["build_volume_y"]) /
                                 (source.specifications["build_volume_x"] * source.specifications["build_volume_y"]);
            target.adaptation_score = std::min(1.0, volume_ratio);
        }

        // Transfer training data with adaptation
        for (const auto& sample : source.training_data) {
            TrainingSample adapted_sample = sample;
            adapted_sample.printer_model = target.name;

            // Adapt speeds based on precision differences
            if (target.specifications.count("precision_x") && source.specifications.count("precision_x")) {
                double precision_ratio = source.specifications["precision_x"] / target.specifications["precision_x"];
                adapted_sample.parameters.print_speed *= std::min(1.5, std::max(0.5, precision_ratio));
            }

            target.training_data.push_back(adapted_sample);
        }
    }
};

TransferLearningManager::TransferLearningManager() : pimpl(std::make_unique<Impl>()) {
    pimpl->initialize_base_profiles();
}

TransferLearningManager::~TransferLearningManager() = default;

TransferLearningManager::TransferResult TransferLearningManager::transfer_to_new_material(
    const std::string& base_material,
    const std::string& new_material,
    const std::map<std::string, double>& material_properties) {

    TransferResult result;
    LOG_INFO("Transferring knowledge from " + base_material + " to " + new_material);

    utils::PerformanceTimer timer;
    timer.start();

    auto base_it = pimpl->material_profiles.find(base_material);
    if (base_it == pimpl->material_profiles.end()) {
        LOG_ERROR("Base material " + base_material + " not found");
        result.transfer_successful = false;
        return result;
    }

    // Create new material profile
    Impl::MaterialProfile new_profile;
    new_profile.name = new_material;
    new_profile.properties = material_properties;
    new_profile.is_adapted = false;

    // Calculate similarity score
    std::vector<double> base_embedding, new_embedding;
    for (const auto& [key, value] : base_it->second.properties) {
        base_embedding.push_back(value);
        if (material_properties.count(key)) {
            new_embedding.push_back(material_properties.at(key));
        }
    }

    if (!base_embedding.empty() && !new_embedding.empty() && base_embedding.size() == new_embedding.size()) {
        result.transfer_confidence = pimpl->cosine_similarity(base_embedding, new_embedding);
    }

    // Perform transfer if confidence is sufficient
    if (result.transfer_confidence >= pimpl->transfer_threshold) {
        pimpl->adapt_parameters(new_profile, base_it->second, pimpl->adaptation_rate);
        new_profile.is_adapted = true;
        new_profile.adaptation_score = result.transfer_confidence;

        pimpl->material_profiles[new_material] = new_profile;
        result.transfer_successful = true;

        // Generate embedding for new material
        std::vector<double> embedding;
        for (const auto& [key, value] : material_properties) {
            embedding.push_back(value);
        }
        pimpl->material_embeddings[new_material] = pimpl->normalize_embedding(embedding);

        result.transferred_features = {"temperature_profile", "cooling_requirements", "adhesion_characteristics"};
        result.adaptation_needed = {"fine_tuning_layer_height", "optimize_retraction_settings"};
        result.expected_performance = result.transfer_confidence * 0.9; // Slight performance penalty

        LOG_INFO("Material transfer successful with confidence: " + std::to_string(result.transfer_confidence));
    } else {
        result.transfer_successful = false;
        result.adaptation_needed = {"full_manual_calibration", "extensive_testing_required"};
        LOG_WARNING("Material transfer failed - low confidence: " + std::to_string(result.transfer_confidence));
    }

    double transfer_time = timer.elapsed_seconds();
    LOG_DEBUG("Material transfer completed in " + std::to_string(transfer_time) + "s");

    return result;
}

TransferLearningManager::TransferResult TransferLearningManager::transfer_to_new_printer(
    const std::string& base_printer,
    const std::string& new_printer,
    const std::map<std::string, double>& printer_specs) {

    TransferResult result;
    LOG_INFO("Transferring knowledge from " + base_printer + " to " + new_printer);

    utils::PerformanceTimer timer;
    timer.start();

    auto base_it = pimpl->printer_profiles.find(base_printer);
    if (base_it == pimpl->printer_profiles.end()) {
        LOG_ERROR("Base printer " + base_printer + " not found");
        result.transfer_successful = false;
        return result;
    }

    // Create new printer profile
    Impl::PrinterProfile new_profile;
    new_profile.name = new_printer;
    new_profile.specifications = printer_specs;
    new_profile.is_adapted = false;

    // Calculate similarity score
    std::vector<double> base_embedding, new_embedding;
    for (const auto& [key, value] : base_it->second.specifications) {
        base_embedding.push_back(value);
        if (printer_specs.count(key)) {
            new_embedding.push_back(printer_specs.at(key));
        }
    }

    if (!base_embedding.empty() && !new_embedding.empty() && base_embedding.size() == new_embedding.size()) {
        result.transfer_confidence = pimpl->cosine_similarity(base_embedding, new_embedding);
    }

    // Perform transfer if confidence is sufficient
    if (result.transfer_confidence >= pimpl->transfer_threshold) {
        pimpl->adapt_parameters(new_profile, base_it->second, pimpl->adaptation_rate);
        new_profile.is_adapted = true;
        new_profile.adaptation_score = result.transfer_confidence;

        pimpl->printer_profiles[new_printer] = new_profile;
        result.transfer_successful = true;

        // Generate embedding for new printer
        std::vector<double> embedding;
        for (const auto& [key, value] : printer_specs) {
            embedding.push_back(value);
        }
        pimpl->printer_embeddings[new_printer] = pimpl->normalize_embedding(embedding);

        result.transferred_features = {"motion_planning", "temperature_control", "calibration_profiles"};
        result.adaptation_needed = {"acceleration_tuning", "jerk_optimization", "vibration_compensation"};
        result.expected_performance = result.transfer_confidence * 0.85;

        LOG_INFO("Printer transfer successful with confidence: " + std::to_string(result.transfer_confidence));
    } else {
        result.transfer_successful = false;
        result.adaptation_needed = {"full_manual_calibration", "extensive_testing_required"};
        LOG_WARNING("Printer transfer failed - low confidence: " + std::to_string(result.transfer_confidence));
    }

    double transfer_time = timer.elapsed_seconds();
    LOG_DEBUG("Printer transfer completed in " + std::to_string(transfer_time) + "s");

    return result;
}

void TransferLearningManager::fine_tune_with_few_shot(const std::vector<TrainingSample>& few_shot_data,
                                                     const std::string& target_domain) {
    if (few_shot_data.size() < pimpl->min_few_shot_samples) {
        LOG_WARNING("Insufficient few-shot data: " + std::to_string(few_shot_data.size()) + " < " + std::to_string(pimpl->min_few_shot_samples));
        return;
    }

    LOG_INFO("Fine-tuning with " + std::to_string(few_shot_data.size()) + " few-shot samples for " + target_domain);

    // Check if target is material or printer
    bool is_material = pimpl->material_profiles.count(target_domain) > 0;
    bool is_printer = pimpl->printer_profiles.count(target_domain) > 0;

    if (!is_material && !is_printer) {
        LOG_ERROR("Target domain " + target_domain + " not found");
        return;
    }

    // Update the target profile with few-shot data
    if (is_material) {
        auto& profile = pimpl->material_profiles[target_domain];
        profile.training_data.insert(profile.training_data.end(), few_shot_data.begin(), few_shot_data.end());

        // Update adaptation score based on few-shot performance
        double avg_quality = 0.0;
        for (const auto& sample : few_shot_data) {
            avg_quality += sample.actual_outcome.overall_quality_score;
        }
        avg_quality /= few_shot_data.size();

        profile.adaptation_score = std::min(1.0, profile.adaptation_score + avg_quality * 0.1);
    } else if (is_printer) {
        auto& profile = pimpl->printer_profiles[target_domain];
        profile.training_data.insert(profile.training_data.end(), few_shot_data.begin(), few_shot_data.end());

        // Update adaptation score
        double avg_quality = 0.0;
        for (const auto& sample : few_shot_data) {
            avg_quality += sample.actual_outcome.overall_quality_score;
        }
        avg_quality /= few_shot_data.size();

        profile.adaptation_score = std::min(1.0, profile.adaptation_score + avg_quality * 0.1);
    }

    LOG_INFO("Few-shot fine-tuning completed for " + target_domain);
}

void TransferLearningManager::save_transfer_model(const std::string& filepath) {
    std::ofstream file(filepath, std::ios::binary);
    if (!file) {
        LOG_ERROR("Cannot save transfer model to " + filepath);
        return;
    }

    // Save material profiles
    size_t num_materials = pimpl->material_profiles.size();
    file.write(reinterpret_cast<const char*>(&num_materials), sizeof(num_materials));

    for (const auto& [name, profile] : pimpl->material_profiles) {
        size_t name_size = name.size();
        file.write(reinterpret_cast<const char*>(&name_size), sizeof(name_size));
        file.write(name.c_str(), name_size);

        size_t num_properties = profile.properties.size();
        file.write(reinterpret_cast<const char*>(&num_properties), sizeof(num_properties));

        for (const auto& [key, value] : profile.properties) {
            size_t key_size = key.size();
            file.write(reinterpret_cast<const char*>(&key_size), sizeof(key_size));
            file.write(key.c_str(), key_size);
            file.write(reinterpret_cast<const char*>(&value), sizeof(value));
        }

        file.write(reinterpret_cast<const char*>(&profile.adaptation_score), sizeof(profile.adaptation_score));
        file.write(reinterpret_cast<const char*>(&profile.is_adapted), sizeof(profile.is_adapted));
    }

    // Save printer profiles
    size_t num_printers = pimpl->printer_profiles.size();
    file.write(reinterpret_cast<const char*>(&num_printers), sizeof(num_printers));

    for (const auto& [name, profile] : pimpl->printer_profiles) {
        size_t name_size = name.size();
        file.write(reinterpret_cast<const char*>(&name_size), sizeof(name_size));
        file.write(name.c_str(), name_size);

        size_t num_specs = profile.specifications.size();
        file.write(reinterpret_cast<const char*>(&num_specs), sizeof(num_specs));

        for (const auto& [key, value] : profile.specifications) {
            size_t key_size = key.size();
            file.write(reinterpret_cast<const char*>(&key_size), sizeof(key_size));
            file.write(key.c_str(), key_size);
            file.write(reinterpret_cast<const char*>(&value), sizeof(value));
        }

        file.write(reinterpret_cast<const char*>(&profile.adaptation_score), sizeof(profile.adaptation_score));
        file.write(reinterpret_cast<const char*>(&profile.is_adapted), sizeof(profile.is_adapted));
    }

    // Save transfer learning parameters
    file.write(reinterpret_cast<const char*>(&pimpl->transfer_threshold), sizeof(pimpl->transfer_threshold));
    file.write(reinterpret_cast<const char*>(&pimpl->adaptation_rate), sizeof(pimpl->adaptation_rate));
    file.write(reinterpret_cast<const char*>(&pimpl->min_few_shot_samples), sizeof(pimpl->min_few_shot_samples));

    LOG_INFO("Transfer learning model saved to " + filepath);
}

void TransferLearningManager::load_transfer_model(const std::string& filepath) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file) {
        LOG_ERROR("Cannot load transfer model from " + filepath);
        return;
    }

    // Load material profiles
    size_t num_materials;
    file.read(reinterpret_cast<char*>(&num_materials), sizeof(num_materials));

    pimpl->material_profiles.clear();
    for (size_t i = 0; i < num_materials; ++i) {
        Impl::MaterialProfile profile;

        size_t name_size;
        file.read(reinterpret_cast<char*>(&name_size), sizeof(name_size));
        profile.name.resize(name_size);
        file.read(&profile.name[0], name_size);

        size_t num_properties;
        file.read(reinterpret_cast<char*>(&num_properties), sizeof(num_properties));

        for (size_t j = 0; j < num_properties; ++j) {
            std::string key;
            double value;

            size_t key_size;
            file.read(reinterpret_cast<char*>(&key_size), sizeof(key_size));
            key.resize(key_size);
            file.read(&key[0], key_size);

            file.read(reinterpret_cast<char*>(&value), sizeof(value));
            profile.properties[key] = value;
        }

        file.read(reinterpret_cast<char*>(&profile.adaptation_score), sizeof(profile.adaptation_score));
        file.read(reinterpret_cast<char*>(&profile.is_adapted), sizeof(profile.is_adapted));

        pimpl->material_profiles[profile.name] = profile;
    }

    // Load printer profiles
    size_t num_printers;
    file.read(reinterpret_cast<char*>(&num_printers), sizeof(num_printers));

    pimpl->printer_profiles.clear();
    for (size_t i = 0; i < num_printers; ++i) {
        Impl::PrinterProfile profile;

        size_t name_size;
        file.read(reinterpret_cast<char*>(&name_size), sizeof(name_size));
        profile.name.resize(name_size);
        file.read(&profile.name[0], name_size);

        size_t num_specs;
        file.read(reinterpret_cast<char*>(&num_specs), sizeof(num_specs));

        for (size_t j = 0; j < num_specs; ++j) {
            std::string key;
            double value;

            size_t key_size;
            file.read(reinterpret_cast<char*>(&key_size), sizeof(key_size));
            key.resize(key_size);
            file.read(&key[0], key_size);

            file.read(reinterpret_cast<char*>(&value), sizeof(value));
            profile.specifications[key] = value;
        }

        file.read(reinterpret_cast<char*>(&profile.adaptation_score), sizeof(profile.adaptation_score));
        file.read(reinterpret_cast<char*>(&profile.is_adapted), sizeof(profile.is_adapted));

        pimpl->printer_profiles[profile.name] = profile;
    }

    // Load transfer learning parameters
    file.read(reinterpret_cast<char*>(&pimpl->transfer_threshold), sizeof(pimpl->transfer_threshold));
    file.read(reinterpret_cast<char*>(&pimpl->adaptation_rate), sizeof(pimpl->adaptation_rate));
    file.read(reinterpret_cast<char*>(&pimpl->min_few_shot_samples), sizeof(pimpl->min_few_shot_samples));

    // Regenerate embeddings
    pimpl->generate_embeddings();

    LOG_INFO("Transfer learning model loaded from " + filepath);
}

// =============================================================================
// Main ML Optimization System Implementation
// =============================================================================

MLOptimizationSystem::MLOptimizationSystem() {
    neural_network_ = std::make_unique<NeuralNetworkModel>();
    rl_agent_ = std::make_unique<RLAgent>();
    vision_analyzer_ = std::make_unique<ComputerVisionAnalyzer>();
    time_series_analyzer_ = std::make_unique<TimeSeriesAnalyzer>();
    transfer_manager_ = std::make_unique<TransferLearningManager>();

    initialize_system();
}

MLOptimizationSystem::~MLOptimizationSystem() = default;

void MLOptimizationSystem::initialize_system() {
    LOG_INFO("Initializing ML optimization system");

    // Try to load pre-trained models
    try {
        load_all_models("models/ml_models");
        initialized_ = true;
        LOG_INFO("ML models loaded successfully");
    } catch (...) {
        LOG_WARNING("No pre-trained models found, system will use default parameters");
        initialized_ = false;
    }

    validate_system_consistency();
}

MLEngineeringFeatures MLOptimizationSystem::extract_features(const geometry::Mesh& mesh) {
    utils::PerformanceTimer timer;
    timer.start();

    MLEngineeringFeatures features;

    if (mesh.triangles.empty()) {
        LOG_WARNING("Empty mesh provided for feature extraction");
        return features;
    }

    // Basic geometric features
    features.surface_area = mesh.get_surface_area();
    features.bounding_box_volume = mesh.get_bounding_box().size().x *
                                  mesh.get_bounding_box().size().y *
                                  mesh.get_bounding_box().size().z;

    // Estimate volume using bounding box and surface area ratio
    features.volume = features.bounding_box_volume * 0.6; // Conservative estimate

    // Calculate aspect ratios
    auto bbox_size = mesh.get_bounding_box().size();
    features.aspect_ratio_xy = bbox_size.x / (bbox_size.y + 1e-10);
    features.aspect_ratio_xz = bbox_size.x / (bbox_size.z + 1e-10);
    features.aspect_ratio_yz = bbox_size.y / (bbox_size.z + 1e-10);

    // Complexity features
    features.triangle_count = static_cast<int>(mesh.triangles.size());
    features.vertex_count = static_cast<int>(mesh.vertices.size());
    features.edge_density = features.triangle_count / features.surface_area;

    // Calculate curvature variance (simplified)
    double total_curvature = 0.0;
    int curvature_samples = 0;
    for (const auto& triangle : mesh.triangles) {
        if (curvature_samples < 100) { // Sample limited triangles for performance
            total_curvature += std::abs(triangle.get_normal().z);
            curvature_samples++;
        }
    }
    features.curvature_variance = curvature_samples > 0 ? total_curvature / curvature_samples : 0.0;

    // Printability features
    double overhang_area = 0.0;
    double total_area = 0.0;
    for (const auto& triangle : mesh.triangles) {
        double area = triangle.area();
        total_area += area;

        // Check for overhangs (simplified - normal pointing downward)
        if (triangle.get_normal().z < -0.5) {
            overhang_area += area;
        }
    }

    features.overhang_ratio = total_area > 0 ? overhang_area / total_area : 0.0;
    features.support_complexity = features.overhang_ratio * features.volume / 1000.0;

    // Simplified hole detection (based on mesh topology)
    features.hole_count = static_cast<int>(mesh.triangles.size() / 1000); // Rough estimate

    // Calculate other derived features
    features.genus_estimate = features.hole_count > 0 ? std::log(features.hole_count + 1) : 0.0;
    features.connectivity_score = 1.0 - (features.hole_count / 10.0); // More holes = less connected
    features.manifold_score = 1.0; // Assume manifold unless detected otherwise

    // Size and stability scores
    features.size_score = std::min(1.0, features.volume / 1000.0); // Normalize to 1L volume
    features.stability_score = 1.0 / (1.0 + features.aspect_ratio_xy * features.overhang_ratio);
    features.thermal_stress_score = features.overhang_ratio * 0.5 + features.size_score * 0.3;

    double extraction_time = timer.elapsed_seconds();
    LOG_DEBUG("Feature extraction completed in " + std::to_string(extraction_time) + "s for " +
              std::to_string(features.triangle_count) + " triangles");

    return features;
}

QualityPrediction MLOptimizationSystem::predict_print_quality(const geometry::Mesh& mesh) {
    if (!initialized_) {
        LOG_WARNING("ML system not initialized, returning default prediction");
        return QualityPrediction{};
    }

    auto features = extract_features(mesh);

    // Get predictions from multiple models and ensemble them
    auto nn_prediction = neural_network_->predict_quality(features);
    auto rl_prediction = rl_agent_->predict_quality(features);

    // Ensemble prediction (weighted average)
    QualityPrediction ensemble_prediction;
    double nn_weight = neural_network_->get_confidence();
    double rl_weight = rl_agent_->get_confidence();
    double total_weight = nn_weight + rl_weight;

    if (total_weight > 0) {
        ensemble_prediction.overall_quality_score =
            (nn_prediction.overall_quality_score * nn_weight +
             rl_prediction.overall_quality_score * rl_weight) / total_weight;

        ensemble_prediction.success_probability =
            (nn_prediction.success_probability * nn_weight +
             rl_prediction.success_probability * rl_weight) / total_weight;

        ensemble_prediction.estimated_surface_roughness =
            (nn_prediction.estimated_surface_roughness * nn_weight +
             rl_prediction.estimated_surface_roughness * rl_weight) / total_weight;

        ensemble_prediction.dimensional_accuracy =
            (nn_prediction.dimensional_accuracy * nn_weight +
             rl_prediction.dimensional_accuracy * rl_weight) / total_weight;

        ensemble_prediction.strength_estimate =
            (nn_prediction.strength_estimate * nn_weight +
             rl_prediction.strength_estimate * rl_weight) / total_weight;

        ensemble_prediction.warping_risk =
            (nn_prediction.warping_risk * nn_weight +
             rl_prediction.warping_risk * rl_weight) / total_weight;

        ensemble_prediction.layer_separation_risk =
            (nn_prediction.layer_separation_risk * nn_weight +
             rl_prediction.layer_separation_risk * rl_weight) / total_weight;

        ensemble_prediction.print_time_estimate =
            (nn_prediction.print_time_estimate * nn_weight +
             rl_prediction.print_time_estimate * rl_weight) / total_weight;
    }

    ensemble_prediction.overall_quality_score = std::max(0.0, std::min(1.0, ensemble_prediction.overall_quality_score));

    return ensemble_prediction;
}

OptimizedParameters MLOptimizationSystem::optimize_print_parameters(
    const geometry::Mesh& mesh,
    const config::PrintConfig& base_config) {

    if (!initialized_) {
        LOG_WARNING("ML system not initialized, returning default parameters");
        return OptimizedParameters{};
    }

    auto features = extract_features(mesh);

    // Get optimized parameters from both models
    auto nn_params = neural_network_->optimize_parameters(features);
    auto rl_params = rl_agent_->optimize_parameters(features);

    // Ensemble parameters with confidence weighting
    OptimizedParameters ensemble_params;
    double nn_weight = neural_network_->get_confidence();
    double rl_weight = rl_agent_->get_confidence();
    double total_weight = nn_weight + rl_weight;

    if (total_weight > 0) {
        ensemble_params.layer_height =
            (nn_params.layer_height * nn_weight + rl_params.layer_height * rl_weight) / total_weight;
        ensemble_params.nozzle_temperature =
            (nn_params.nozzle_temperature * nn_weight + rl_params.nozzle_temperature * rl_weight) / total_weight;
        ensemble_params.bed_temperature =
            (nn_params.bed_temperature * nn_weight + rl_params.bed_temperature * rl_weight) / total_weight;
        ensemble_params.print_speed =
            (nn_params.print_speed * nn_weight + rl_params.print_speed * rl_weight) / total_weight;
        ensemble_params.travel_speed =
            (nn_params.travel_speed * nn_weight + rl_params.travel_speed * rl_weight) / total_weight;
        ensemble_params.extrusion_multiplier =
            (nn_params.extrusion_multiplier * nn_weight + rl_params.extrusion_multiplier * rl_weight) / total_weight;
        ensemble_params.fan_speed =
            (nn_params.fan_speed * nn_weight + rl_params.fan_speed * rl_weight) / total_weight;
        ensemble_params.support_density =
            (nn_params.support_density * nn_weight + rl_params.support_density * rl_weight) / total_weight;
        ensemble_params.support_angle =
            (nn_params.support_angle * nn_weight + rl_params.support_angle * rl_weight) / total_weight;
        ensemble_params.perimeter_speed =
            (nn_params.perimeter_speed * nn_weight + rl_params.perimeter_speed * rl_weight) / total_weight;
        ensemble_params.infill_speed =
            (nn_params.infill_speed * nn_weight + rl_params.infill_speed * rl_weight) / total_weight;

        ensemble_params.optimization_confidence = total_weight / 2.0; // Average confidence
    }

    // Validate parameters against base config constraints
    ensemble_params.nozzle_temperature = std::min(ensemble_params.nozzle_temperature, 300.0);
    ensemble_params.print_speed = std::min(ensemble_params.print_speed, 150.0);
    ensemble_params.layer_height = std::max(0.05, std::min(ensemble_params.layer_height, 0.5));

    return ensemble_params;
}

FailurePrediction MLOptimizationSystem::predict_print_failure(
    const geometry::Mesh& mesh,
    const OptimizedParameters& params) {

    if (!initialized_) {
        LOG_WARNING("ML system not initialized, returning default failure prediction");
        return FailurePrediction{};
    }

    auto features = extract_features(mesh);

    // Get failure predictions from both models
    auto nn_failure = neural_network_->predict_failure(features, params);
    auto rl_failure = rl_agent_->predict_failure(features, params);

    // Ensemble failure prediction
    FailurePrediction ensemble_failure;
    double nn_weight = neural_network_->get_confidence();
    double rl_weight = rl_agent_->get_confidence();
    double total_weight = nn_weight + rl_weight;

    if (total_weight > 0) {
        ensemble_failure.failure_probability =
            (nn_failure.failure_probability * nn_weight +
             rl_failure.failure_probability * rl_weight) / total_weight;
    }

    ensemble_failure.will_fail = ensemble_failure.failure_probability > confidence_threshold_;

    // Combine causes from both models
    ensemble_failure.failure_causes = nn_failure.failure_causes;
    ensemble_failure.failure_causes.insert(ensemble_failure.failure_causes.end(),
                                          rl_failure.failure_causes.begin(),
                                          rl_failure.failure_causes.end());

    // Remove duplicates
    std::sort(ensemble_failure.failure_causes.begin(), ensemble_failure.failure_causes.end());
    ensemble_failure.failure_causes.erase(
        std::unique(ensemble_failure.failure_causes.begin(), ensemble_failure.failure_causes.end()),
        ensemble_failure.failure_causes.end());

    // Set failure type based on probability
    if (ensemble_failure.failure_probability > 0.8) {
        ensemble_failure.failure_type = "High Risk";
    } else if (ensemble_failure.failure_probability > 0.6) {
        ensemble_failure.failure_type = "Medium Risk";
    } else if (ensemble_failure.failure_probability > 0.4) {
        ensemble_failure.failure_type = "Low Risk";
    } else {
        ensemble_failure.failure_type = "Minimal Risk";
    }

    return ensemble_failure;
}

void MLOptimizationSystem::update_with_print_feedback(
    const QualityPrediction& prediction,
    const QualityPrediction& actual_result) {

    if (!auto_learning_enabled_) {
        return;
    }

    LOG_INFO("Updating ML models with print feedback");

    // Create training sample from feedback
    TrainingSample sample;
    sample.actual_outcome = actual_result;

    // Add to training buffer
    training_buffer_.push_back(sample);

    // Retrain models if we have enough samples
    if (training_buffer_.size() >= 100) {
        train_all_models(training_buffer_);
        training_buffer_.clear();
    }
}

void MLOptimizationSystem::adapt_parameters_during_print(
    const TimeSeriesAnalyzer::PerformanceMetrics& metrics) {

    if (!auto_learning_enabled_) {
        return;
    }

    // Add performance data to time series analyzer
    time_series_analyzer_->add_performance_data(metrics);

    // Check for anomalies
    auto anomaly_result = time_series_analyzer_->detect_anomalies();

    if (anomaly_result.anomaly_detected) {
        LOG_WARNING("Anomaly detected during print: " + anomaly_result.anomaly_type +
                   " (score: " + std::to_string(anomaly_result.anomaly_score) + ")");

        // Get parameter recommendations
        auto recommendations = time_series_analyzer_->recommend_parameter_adjustments();

        for (const auto& recommendation : recommendations) {
            LOG_INFO("Parameter adjustment recommendation: " + recommendation);
        }
    }
}

void MLOptimizationSystem::train_all_models(const std::vector<TrainingSample>& training_data) {
    if (training_data.empty()) {
        LOG_WARNING("No training data provided");
        return;
    }

    LOG_INFO("Training all ML models with " + std::to_string(training_data.size()) + " samples");

    utils::PerformanceTimer timer;
    timer.start();

    // Train neural network
    try {
        neural_network_->train(training_data);
        LOG_INFO("Neural network training completed");
    } catch (const std::exception& e) {
        LOG_ERROR("Neural network training failed: " + std::string(e.what()));
    }

    // Train RL agent
    try {
        rl_agent_->train(training_data);
        LOG_INFO("RL agent training completed");
    } catch (const std::exception& e) {
        LOG_ERROR("RL agent training failed: " + std::string(e.what()));
    }

    double training_time = timer.elapsed_seconds();
    LOG_INFO("All models trained in " + std::to_string(training_time) + "s");
}

void MLOptimizationSystem::save_all_models(const std::string& directory) {
    LOG_INFO("Saving all ML models to " + directory);

    // Create directory if it doesn't exist
    #ifdef _WIN32
    _mkdir(directory.c_str());
    #else
    mkdir(directory.c_str(), 0777);
    #endif

    try {
        neural_network_->save_model(directory + "/neural_network.dat");
        rl_agent_->save_model(directory + "/rl_agent.dat");
        vision_analyzer_->save_models(directory);
        time_series_analyzer_->save_model(directory + "/time_series.dat");
        transfer_manager_->save_transfer_model(directory + "/transfer_learning.dat");

        LOG_INFO("All models saved successfully");
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to save models: " + std::string(e.what()));
    }
}

void MLOptimizationSystem::load_all_models(const std::string& directory) {
    LOG_INFO("Loading all ML models from " + directory);

    try {
        neural_network_->load_model(directory + "/neural_network.dat");
        rl_agent_->load_model(directory + "/rl_agent.dat");
        vision_analyzer_->load_models(directory);
        time_series_analyzer_->load_model(directory + "/time_series.dat");
        transfer_manager_->load_transfer_model(directory + "/transfer_learning.dat");

        initialized_ = true;
        LOG_INFO("All models loaded successfully");
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to load models: " + std::string(e.what()));
        initialized_ = false;
    }
}

void MLOptimizationSystem::analyze_print_images(const std::vector<std::string>& image_paths) {
    LOG_INFO("Analyzing " + std::to_string(image_paths.size()) + " print images");

    for (const auto& image_path : image_paths) {
        try {
            auto result = vision_analyzer_->analyze_print_quality(image_path);

            LOG_DEBUG("Image analysis for " + image_path + ":");
            LOG_DEBUG("  Surface quality: " + std::to_string(result.surface_quality_score));
            LOG_DEBUG("  Layer adhesion: " + std::to_string(result.layer_adhesion_score));
            LOG_DEBUG("  Defects detected: " + std::to_string(result.defects.size()));

            for (const auto& defect : result.defects) {
                LOG_DEBUG("    - " + defect);
            }
        } catch (const std::exception& e) {
            LOG_ERROR("Failed to analyze image " + image_path + ": " + std::string(e.what()));
        }
    }
}

void MLOptimizationSystem::setup_for_new_material(const std::string& material_name) {
    LOG_INFO("Setting up ML system for new material: " + material_name);

    // Check if we have a similar material to transfer from
    auto similar_material = transfer_manager_->find_most_similar_material({});

    if (!similar_material.empty()) {
        LOG_INFO("Found similar material: " + similar_material);
        // This would require material properties - for now, just log the intent
        LOG_INFO("Would perform transfer learning from " + similar_material + " to " + material_name);
    } else {
        LOG_WARNING("No similar material found for transfer learning");
    }
}

void MLOptimizationSystem::setup_for_new_printer(const std::string& printer_name) {
    LOG_INFO("Setting up ML system for new printer: " + printer_name);

    // Check if we have a similar printer to transfer from
    auto similar_printer = transfer_manager_->find_most_similar_printer({});

    if (!similar_printer.empty()) {
        LOG_INFO("Found similar printer: " + similar_printer);
        // This would require printer specifications - for now, just log the intent
        LOG_INFO("Would perform transfer learning from " + similar_printer + " to " + printer_name);
    } else {
        LOG_WARNING("No similar printer found for transfer learning");
    }
}

double MLOptimizationSystem::get_system_confidence() const {
    if (!initialized_) return 0.0;

    double nn_confidence = neural_network_->get_confidence();
    double rl_confidence = rl_agent_->get_confidence();

    return (nn_confidence + rl_confidence) / 2.0;
}

std::string MLOptimizationSystem::get_system_status() const {
    std::stringstream ss;
    ss << "ML Optimization System Status:\n";
    ss << "Initialized: " << (initialized_ ? "Yes" : "No") << "\n";
    ss << "System Confidence: " << get_system_confidence() << "\n";
    ss << "Auto Learning: " << (auto_learning_enabled_ ? "Enabled" : "Disabled") << "\n";
    ss << "Training Buffer Size: " << training_buffer_.size() << "\n";
    ss << "Confidence Threshold: " << confidence_threshold_ << "\n";
    ss << "Max Training Samples: " << max_training_samples_ << "\n";

    if (initialized_) {
        ss << "\nNeural Network: " << neural_network_->get_model_info() << "\n";
        ss << "RL Agent: " << rl_agent_->get_model_info();
    }

    return ss.str();
}

void MLOptimizationSystem::validate_system_consistency() {
    LOG_DEBUG("Validating ML system consistency");

    // Check if all models are in a consistent state
    bool nn_ready = neural_network_->get_confidence() > 0.1;
    bool rl_ready = rl_agent_->get_confidence() > 0.1;

    if (nn_ready && rl_ready) {
        initialized_ = true;
        LOG_INFO("ML system validation passed - all models ready");
    } else if (nn_ready || rl_ready) {
        initialized_ = true; // Partial functionality
        LOG_WARNING("ML system validation partial - some models ready");
    } else {
        initialized_ = false;
        LOG_WARNING("ML system validation failed - no models ready");
    }
}

void MLOptimizationSystem::auto_update_models() {
    if (!auto_learning_enabled_ || training_buffer_.size() < 50) {
        return;
    }

    LOG_INFO("Performing automatic model update");

    // Sample from training buffer to avoid catastrophic forgetting
    std::vector<TrainingSample> update_data;
    int sample_size = std::min(500, static_cast<int>(training_buffer_.size()));

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dist(0, training_buffer_.size() - 1);

    for (int i = 0; i < sample_size; ++i) {
        update_data.push_back(training_buffer_[dist(gen)]);
    }

    train_all_models(update_data);
}

// Factory functions
std::unique_ptr<MLOptimizationSystem> create_ml_optimization_system() {
    return std::make_unique<MLOptimizationSystem>();
}

} // namespace ml
} // namespace turbo_snail