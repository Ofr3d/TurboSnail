/**
 * @file tree_support_generator.cpp
 * @brief Implementation of industrial-grade tree support generation
 */

#include "tree_support_generator.hpp"
#include "../config/print_config.hpp"
#include "../utils/performance_timer.hpp"
#include "../utils/logging.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <unordered_set>
#include <queue>
#include <thread>
#include <mutex>

#ifdef HAVE_CLIPPER2
#include <clipper2/clipper.h>
#endif

namespace turbo_snail {
namespace algorithms {

// ============================================================================
// TreeSupportGenerator Implementation
// ============================================================================

TreeSupportGenerator::TreeSupportGenerator(const TreeSupportConfig& config)
    : config_(config), debug_mode_(false), random_generator_(42), distribution_(0.0, 1.0) {

    // Initialize performance tracking
    stats_ = decltype(stats_)();

    // Initialize spatial acceleration structures
    initialize_acceleration_structures();

    if (debug_mode_) {
        LOG_INFO("TreeSupportGenerator initialized with strategy: " +
                std::to_string(static_cast<int>(config_.growth_strategy)));
    }
}

TreeSupportGenerator::~TreeSupportGenerator() {
    cleanup_acceleration_structures();
}

TreeSupportResult TreeSupportGenerator::generate_tree_supports(
    const geometry::TriangleMesh& model,
    const geometry::Layers& sliced_layers) {

    PerformanceTimer timer;
    timer.start();

    TreeSupportResult result;

    if (model.is_empty() || sliced_layers.empty()) {
        LOG_WARNING("Empty model or layers provided to tree support generator");
        return result;
    }

    LOG_INFO("Starting tree support generation for " + std::to_string(model.triangle_count()) + " triangles");

    // Step 1: Detect support requirements
    update_progress(0.1);
    auto contact_points = detect_support_requirements(model, sliced_layers);
    result.total_contact_points = contact_points.size();

    if (contact_points.empty()) {
        LOG_INFO("No support requirements detected");
        return result;
    }

    // Step 2: Find optimal anchoring points
    update_progress(0.2);
    auto anchoring_points = find_optimal_anchoring_points(model, contact_points);

    // Step 3: Generate branches based on growth strategy
    update_progress(0.3);
    std::vector<SupportBranch> branches;

    switch (config_.growth_strategy) {
        case GrowthStrategy::ORGANIC:
            branches = generate_organic_supports(anchoring_points, contact_points);
            break;
        case GrowthStrategy::RADIAL:
            branches = generate_radial_supports(anchoring_points, contact_points);
            break;
        case GrowthStrategy::LAYER_BY_LAYER:
            branches = generate_layer_by_layer_supports(contact_points, sliced_layers);
            break;
        case GrowthStrategy::HYBRID:
            branches = generate_hybrid_supports(anchoring_points, contact_points, sliced_layers);
            break;
        default:
            branches = generate_organic_supports(anchoring_points, contact_points);
    }

    result.branches = branches;
    result.total_branches = branches.size();

    // Step 4: Optimize support structure
    update_progress(0.7);
    if (config_.enable_material_optimization) {
        result = optimize_support_structure(result, model);
    }

    // Step 5: Generate support layers
    update_progress(0.9);
    result.support_layers = generate_support_layers(branches, config_.layer_height);

    // Calculate final statistics
    update_progress(1.0);
    calculate_final_statistics(result);

    timer.stop();
    result.generation_time_ms = timer.elapsed_ms();

    LOG_INFO("Tree support generation completed in " + std::to_string(result.generation_time_ms) + " ms");
    LOG_INFO("Generated " + std::to_string(result.total_branches) + " branches for " +
             std::to_string(result.total_contact_points) + " contact points");

    return result;
}

std::vector<ContactPoint> TreeSupportGenerator::detect_support_requirements(
    const geometry::TriangleMesh& model,
    const geometry::Layers& sliced_layers) {

    PerformanceTimer timer;
    timer.start();

    std::vector<ContactPoint> contact_points;

    if (debug_mode_) {
        LOG_DEBUG("Detecting support requirements for " + std::to_string(model.triangle_count()) + " triangles");
    }

    // Analyze each triangle for overhang detection
    for (const auto& triangle : model.triangles) {
        auto overhang_contacts = detect_triangle_overhangs(triangle);
        contact_points.insert(contact_points.end(), overhang_contacts.begin(), overhang_contacts.end());
    }

    // Analyze layer intersections for additional support requirements
    for (const auto& layer : sliced_layers) {
        auto layer_contacts = detect_layer_overhangs(layer, model);
        contact_points.insert(contact_points.end(), layer_contacts.begin(), layer_contacts.end());
    }

    // Remove duplicate contact points
    remove_duplicate_contacts(contact_points);

    // Cluster nearby contact points for efficiency
    if (config_.enable_adaptive_branching) {
        contact_points = cluster_contact_points(contact_points, config_.contact_pattern_size);
    }

    timer.stop();
    stats_.contact_points_created = contact_points.size();

    if (debug_mode_) {
        LOG_DEBUG("Detected " + std::to_string(contact_points.size()) + " support contact points in " +
                  std::to_string(timer.elapsed_ms()) + " ms");
    }

    return contact_points;
}

std::vector<geometry::Point3D> TreeSupportGenerator::find_optimal_anchoring_points(
    const geometry::TriangleMesh& model,
    const std::vector<ContactPoint>& contact_points) {

    std::vector<geometry::Point3D> anchoring_points;

    // Find model bounding box
    auto bbox = calculate_model_bounding_box(model);

    // Calculate bed level (assume Z=0 is bed level)
    double bed_level = 0.0;

    // Generate anchoring points based on contact point distribution
    if (config_.growth_strategy == GrowthStrategy::ORGANIC ||
        config_.growth_strategy == GrowthStrategy::HYBRID) {

        // Find centroid of contact points for organic anchoring
        geometry::Point3D contact_centroid = calculate_contact_centroid(contact_points);
        anchoring_points.push_back(geometry::Point3D(contact_centroid.x, contact_centroid.y, bed_level));

    } else if (config_.growth_strategy == GrowthStrategy::RADIAL) {
        // Create multiple anchoring points around the model perimeter
        auto perimeter_points = find_model_perimeter_points(model, 8); // 8 points around perimeter
        for (const auto& point : perimeter_points) {
            anchoring_points.push_back(geometry::Point3D(point.x, point.y, bed_level));
        }
    }

    // Add additional anchoring points for large models
    if (contact_points.size() > 20) {
        auto additional_points = find_additional_anchoring_points(model, contact_points);
        anchoring_points.insert(anchoring_points.end(), additional_points.begin(), additional_points.end());
    }

    return anchoring_points;
}

SupportBranch TreeSupportGenerator::generate_organic_branch(
    const geometry::Point3D& start,
    const geometry::Point3D& target,
    const ContactPoint& contact,
    BranchType type) {

    SupportBranch branch;
    branch.type = type;

    // Create root node
    SupportNode root_node;
    root_node.position = start;
    root_node.direction = (target - start).normalized();
    root_node.radius = config_.base_radius;
    root_node.type = BranchType::TRUNK;
    root_node.load_requirement = calculate_load_requirement(contact, nullptr); // Model would be passed
    root_node.is_anchored = true;

    branch.nodes.push_back(root_node);

    // Grow branch towards target with organic curvature
    geometry::Point3D current_pos = start;
    geometry::Point3D current_dir = root_node.direction;
    double remaining_distance = start.distance_to(target);
    double segment_length = config_.layer_height * 2.0; // Grow 2 layers at a time

    while (remaining_distance > segment_length && branch.nodes.size() < 1000) {
        // Calculate growth direction with organic curvature
        geometry::Point3D ideal_direction = (target - current_pos).normalized();

        // Add random organic variation
        double random_angle = (distribution_(random_generator_) - 0.5) * 0.2; // ±0.1 radians
        geometry::Point3D organic_offset = generate_organic_offset(current_dir, random_angle);

        geometry::Point3D growth_direction = (ideal_direction + organic_offset).normalized();

        // Calculate segment end position
        geometry::Point3D segment_end = current_pos + growth_direction * segment_length;

        // Create new node
        SupportNode new_node;
        new_node.position = segment_end;
        new_node.direction = growth_direction;
        new_node.radius = calculate_tapered_radius(
            config_.base_radius,
            config_.tip_radius,
            start.distance_to(segment_end),
            start.distance_to(target)
        );
        new_node.type = type;
        new_node.parent_index = branch.nodes.size() - 1;
        new_node.load_requirement = contact.required_support_force *
                                  (1.0 - start.distance_to(segment_end) / start.distance_to(target));
        new_node.growth_rate = config_.growth_strategy == GrowthStrategy::ORGANIC ? 1.0 : 0.8;
        new_node.branching_angle = calculate_branching_angle(branch.nodes.back(), contact);
        new_node.curvature = config_.max_curvature * 0.5; // Moderate curvature

        branch.nodes.push_back(new_node);

        // Update for next iteration
        current_pos = segment_end;
        current_dir = growth_direction;
        remaining_distance = current_pos.distance_to(target);

        // Check for collision with model (simplified)
        if (would_collide_with_model(current_pos, nullptr)) { // Model would be passed
            break;
        }
    }

    // Calculate branch statistics
    calculate_branch_statistics(branch);

    return branch;
}

std::vector<SupportBranch> TreeSupportGenerator::generate_radial_branches(
    const geometry::Point3D& base,
    const std::vector<ContactPoint>& contacts) {

    std::vector<SupportBranch> branches;

    // Group contacts by angular position around base
    auto contact_groups = group_contacts_by_angle(base, contacts);

    for (const auto& group : contact_groups) {
        if (group.empty()) continue;

        // Create main trunk
        SupportBranch trunk;
        trunk.type = BranchType::TRUNK;

        // Generate trunk to average height of contact group
        double avg_height = calculate_average_height(group);
        geometry::Point3D trunk_target = geometry::Point3D(base.x, base.y, avg_height);

        trunk = generate_organic_branch(base, trunk_target, group[0], BranchType::TRUNK);
        branches.push_back(trunk);

        // Generate radial branches from trunk
        for (const auto& contact : group) {
            geometry::Point3D branch_start = find_branch_start_on_trunk(trunk, contact.position);

            SupportBranch branch = generate_organic_branch(
                branch_start,
                contact.position,
                contact,
                BranchType::PRIMARY
            );

            if (branch.nodes.size() > 1) {
                branches.push_back(branch);
            }
        }
    }

    return branches;
}

SupportBranch TreeSupportGenerator::generate_layer_by_layer_support(
    const ContactPoint& contact,
    double start_height,
    double bed_height) {

    SupportBranch branch;
    branch.type = BranchType::PRIMARY;

    geometry::Point3D current_pos(contact.position.x, contact.position.y, bed_height);
    geometry::Point3D target = contact.position;

    // Generate support layer by layer
    while (current_pos.z < target.z - config_.layer_height) {
        geometry::Point3D next_pos = current_pos;
        next_pos.z += config_.layer_height;

        SupportNode node;
        node.position = next_pos;
        node.direction = geometry::Point3D(0, 0, 1); // Straight up
        node.radius = calculate_tapered_radius(
            config_.base_radius,
            config_.tip_radius,
            next_pos.z - bed_height,
            target.z - bed_height
        );
        node.type = BranchType::PRIMARY;
        node.parent_index = branch.nodes.size() - 1;
        node.load_requirement = contact.required_support_force *
                              (1.0 - (next_pos.z - bed_height) / (target.z - bed_height));
        node.is_anchored = (branch.nodes.empty());

        branch.nodes.push_back(node);
        current_pos = next_pos;
    }

    // Final segment to contact point
    SupportNode final_node;
    final_node.position = target;
    final_node.direction = (target - current_pos).normalized();
    final_node.radius = config_.tip_radius;
    final_node.type = BranchType::CONTACT;
    final_node.parent_index = branch.nodes.size() - 1;
    final_node.load_requirement = contact.required_support_force;

    branch.nodes.push_back(final_node);

    calculate_branch_statistics(branch);
    return branch;
}

TreeSupportResult TreeSupportGenerator::optimize_support_structure(
    const TreeSupportResult& initial_result,
    const geometry::TriangleMesh& model) {

    PerformanceTimer timer;
    timer.start();

    TreeSupportResult optimized_result = initial_result;

    // Step 1: Prune unnecessary branches
    update_progress(0.75);
    if (config_.enable_material_optimization) {
        optimized_result.branches = prune_unnecessary_branches(initial_result.branches, model);
    }

    // Step 2: Optimize branch thickness
    update_progress(0.8);
    optimized_result.branches = optimize_branch_thickness(
        optimized_result.branches,
        config_.material_saving_factor
    );

    // Step 3: Optimize contact points
    update_progress(0.85);
    optimized_result.contact_points = optimize_contact_points(
        initial_result.contact_points,
        model
    );

    // Step 4: Generate final support layers
    update_progress(0.95);
    optimized_result.support_layers = generate_support_layers(
        optimized_result.branches,
        config_.layer_height
    );

    timer.stop();
    optimized_result.generation_time_ms = initial_result.generation_time_ms + timer.elapsed_ms();

    if (debug_mode_) {
        LOG_DEBUG("Support optimization completed in " + std::to_string(timer.elapsed_ms()) + " ms");
    }

    return optimized_result;
}

std::vector<SupportBranch> TreeSupportGenerator::prune_unnecessary_branches(
    const std::vector<SupportBranch>& branches,
    const geometry::TriangleMesh& model) {

    std::vector<SupportBranch> pruned_branches;

    for (const auto& branch : branches) {
        // Keep branch if it provides essential support
        if (is_branch_essential(branch, model)) {
            pruned_branches.push_back(branch);
        } else if (debug_mode_) {
            LOG_DEBUG("Pruned non-essential branch with " + std::to_string(branch.nodes.size()) + " nodes");
        }
    }

    if (debug_mode_) {
        LOG_DEBUG("Branch pruning: " + std::to_string(branches.size()) + " -> " +
                  std::to_string(pruned_branches.size()) + " branches");
    }

    return pruned_branches;
}

std::vector<SupportBranch> TreeSupportGenerator::optimize_branch_thickness(
    const std::vector<SupportBranch>& branches,
    double material_saving_factor) {

    std::vector<SupportBranch> optimized_branches = branches;

    for (auto& branch : optimized_branches) {
        for (auto& node : branch.nodes) {
            // Calculate optimal radius based on load and safety factor
            double load_factor = node.load_requirement / config_.structural_safety_factor;
            double optimal_radius = std::sqrt(load_factor / (3.14159 * 10.0)); // Simplified calculation

            // Apply material saving factor
            optimal_radius *= (1.0 - material_saving_factor * 0.3); // Reduce by up to 30%

            // Ensure minimum radius requirements
            node.radius = std::max(optimal_radius, config_.tip_radius);
            node.radius = std::min(node.radius, config_.base_radius);
        }

        // Recalculate branch statistics
        calculate_branch_statistics(branch);
    }

    return optimized_branches;
}

std::vector<ContactPoint> TreeSupportGenerator::optimize_contact_points(
    const std::vector<ContactPoint>& contact_points,
    const geometry::TriangleMesh& model) {

    std::vector<ContactPoint> optimized_contacts = contact_points;

    // Merge nearby contact points
    optimized_contacts = merge_nearby_contacts(optimized_contacts, config_.contact_pattern_size);

    // Optimize contact patterns for easy removal
    for (auto& contact : optimized_contacts) {
        if (config_.enable_breakaway_patterns) {
            contact.contact_area = optimize_contact_area_for_removal(contact);
        }
    }

    return optimized_contacts;
}

geometry::Layers TreeSupportGenerator::generate_support_layers(
    const std::vector<SupportBranch>& branches,
    double layer_height) {

    geometry::Layers support_layers;

    if (branches.empty()) {
        return support_layers;
    }

    // Find Z range
    double min_z = std::numeric_limits<double>::max();
    double max_z = std::numeric_limits<double>::lowest();

    for (const auto& branch : branches) {
        for (const auto& node : branch.nodes) {
            min_z = std::min(min_z, node.position.z);
            max_z = std::max(max_z, node.position.z);
        }
    }

    // Generate layers
    int num_layers = static_cast<int>((max_z - min_z) / layer_height) + 1;

    for (int i = 0; i < num_layers; ++i) {
        double z_height = min_z + (i * layer_height);
        geometry::Layer layer(z_height);

        // Generate support areas for this layer
        auto support_areas = generate_layer_support_areas(branches, z_height);
        layer.support_areas = support_areas;

        if (!support_areas.empty()) {
            support_layers.push_back(layer);
        }
    }

    return support_layers;
}

geometry::Polygons TreeSupportGenerator::generate_layer_support_areas(
    const std::vector<SupportBranch>& branches,
    double layer_height) {

    geometry::Polygons support_areas;

    for (const auto& branch : branches) {
        auto branch_cross_section = generate_branch_cross_section(branch, layer_height);

        if (!branch_cross_section.empty()) {
            support_areas.insert(support_areas.end(),
                               branch_cross_section.begin(),
                               branch_cross_section.end());
        }
    }

    // Merge overlapping support areas
    support_areas = merge_overlapping_polygons(support_areas);

    return support_areas;
}

// ============================================================================
// Private Helper Methods
// ============================================================================

std::vector<ContactPoint> TreeSupportGenerator::detect_triangle_overhangs(
    const geometry::Triangle& triangle) {

    std::vector<ContactPoint> contacts;

    // Calculate overhang angle
    double overhang_angle = calculate_overhang_angle(triangle);

    // Check if triangle needs support
    if (overhang_angle > config_.max_branching_angle * 0.5) { // Use half of max branching as threshold
        ContactPoint contact;
        contact.position = triangle.centroid();
        contact.normal = triangle.get_normal();
        contact.contact_area = triangle.area();
        contact.required_support_force = calculate_support_force(triangle);
        contact.max_overhang_angle = overhang_angle;
        contact.needs_dense_support = (overhang_angle > 60.0);

        contacts.push_back(contact);
    }

    return contacts;
}

std::vector<ContactPoint> TreeSupportGenerator::detect_layer_overhangs(
    const geometry::Layer& layer,
    const geometry::TriangleMesh& model) {

    std::vector<ContactPoint> contacts;

    // Simplified layer overhang detection
    // In a full implementation, this would check each layer against the layer below

    return contacts;
}

void TreeSupportGenerator::remove_duplicate_contacts(std::vector<ContactPoint>& contacts) {
    std::vector<ContactPoint> unique_contacts;

    for (const auto& contact : contacts) {
        bool is_duplicate = false;

        for (const auto& existing : unique_contacts) {
            if (contact.position.distance_to(existing.position) < config_.contact_pattern_size) {
                is_duplicate = true;
                break;
            }
        }

        if (!is_duplicate) {
            unique_contacts.push_back(contact);
        }
    }

    contacts = unique_contacts;
}

std::vector<ContactPoint> TreeSupportGenerator::cluster_contact_points(
    const std::vector<ContactPoint>& contacts,
    double clustering_distance) {

    std::vector<ContactPoint> clustered_contacts;
    std::vector<bool> processed(contacts.size(), false);

    for (size_t i = 0; i < contacts.size(); ++i) {
        if (processed[i]) continue;

        std::vector<ContactPoint> cluster;
        cluster.push_back(contacts[i]);
        processed[i] = true;

        // Find nearby contacts
        for (size_t j = i + 1; j < contacts.size(); ++j) {
            if (!processed[j] &&
                contacts[i].position.distance_to(contacts[j].position) < clustering_distance) {
                cluster.push_back(contacts[j]);
                processed[j] = true;
            }
        }

        // Create representative contact for cluster
        if (cluster.size() > 1) {
            ContactPoint representative = create_cluster_representative(cluster);
            clustered_contacts.push_back(representative);
        } else {
            clustered_contacts.push_back(cluster[0]);
        }
    }

    return clustered_contacts;
}

void TreeSupportGenerator::calculate_branch_statistics(SupportBranch& branch) {
    branch.total_length = 0.0;
    branch.material_volume = 0.0;
    branch.structural_strength = 0.0;
    branch.removal_ease = 0.0;

    if (branch.nodes.empty()) return;

    // Calculate total length
    for (size_t i = 1; i < branch.nodes.size(); ++i) {
        branch.total_length += branch.nodes[i-1].position.distance_to(branch.nodes[i].position);
    }

    // Calculate material volume (simplified as cylinders)
    for (size_t i = 1; i < branch.nodes.size(); ++i) {
        double length = branch.nodes[i-1].position.distance_to(branch.nodes[i].position);
        double avg_radius = (branch.nodes[i-1].radius + branch.nodes[i].radius) * 0.5;
        double volume = 3.14159 * avg_radius * avg_radius * length;
        branch.material_volume += volume;
    }

    // Calculate structural strength (simplified)
    double min_radius = config_.tip_radius;
    for (const auto& node : branch.nodes) {
        min_radius = std::min(min_radius, node.radius);
    }
    branch.structural_strength = min_radius * min_radius * 3.14159; // Cross-sectional area

    // Calculate removal ease (inverse of structural strength)
    branch.removal_ease = 1.0 / (1.0 + branch.structural_strength);
}

double TreeSupportGenerator::calculate_load_requirement(
    const ContactPoint& contact,
    const geometry::TriangleMesh& model) {

    // Simplified load calculation based on contact area and overhang angle
    double base_load = contact.contact_area * 0.1; // 0.1 N/mm² base load
    double angle_factor = contact.max_overhang_angle / 90.0; // Factor based on overhang severity
    double safety_factor = config_.structural_safety_factor;

    return base_load * angle_factor * safety_factor;
}

double TreeSupportGenerator::calculate_tapered_radius(
    double base_radius,
    double tip_radius,
    double current_distance,
    double total_distance) {

    if (total_distance <= 0.0) return base_radius;

    double taper_factor = 1.0 - (current_distance / total_distance);
    return tip_radius + (base_radius - tip_radius) * taper_factor;
}

bool TreeSupportGenerator::is_branch_essential(
    const SupportBranch& branch,
    const geometry::TriangleMesh& model) {

    // A branch is essential if:
    // 1. It supports high-load areas
    // 2. It provides critical structural support
    // 3. Removing it would compromise printability

    double avg_load = 0.0;
    for (const auto& node : branch.nodes) {
        avg_load += node.load_requirement;
    }
    avg_load /= branch.nodes.size();

    // Essential if average load exceeds threshold
    if (avg_load > 1.0) { // 1N threshold
        return true;
    }

    // Essential if it's a contact branch
    if (branch.type == BranchType::CONTACT) {
        return true;
    }

    // Essential if it's the main trunk
    if (branch.type == BranchType::TRUNK) {
        return true;
    }

    return false;
}

void TreeSupportGenerator::calculate_final_statistics(TreeSupportResult& result) {
    result.total_material_usage = 0.0;
    result.total_support_volume = 0.0;
    result.structural_efficiency = 0.0;
    result.removal_ease_score = 0.0;
    result.contact_coverage = 0.0;
    result.material_efficiency = 0.0;

    if (result.branches.empty()) return;

    // Calculate totals
    for (const auto& branch : result.branches) {
        result.total_material_usage += branch.material_volume;
        result.total_support_volume += branch.material_volume;
        result.structural_efficiency += branch.structural_strength;
        result.removal_ease_score += branch.removal_ease;
    }

    // Calculate averages
    result.structural_efficiency /= result.branches.size();
    result.removal_ease_score /= result.branches.size();

    // Calculate contact coverage
    if (result.total_contact_points > 0) {
        result.contact_coverage = result.branches.size() / static_cast<double>(result.total_contact_points);
    }

    // Calculate material efficiency (simplified)
    double ideal_material = result.total_contact_points * 5.0; // 5 units per contact
    result.material_efficiency = ideal_material / std::max(result.total_material_usage, 0.1);
}

void TreeSupportGenerator::update_progress(double progress) {
    if (progress_callback_) {
        progress_callback_(progress);
    }
}

void TreeSupportGenerator::initialize_acceleration_structures() {
    // Initialize spatial acceleration structures for collision detection
    // This would typically involve building a BVH or octree
    accelerator_initialized_ = true;
}

void TreeSupportGenerator::cleanup_acceleration_structures() {
    if (accelerator_initialized_) {
        // Clean up spatial acceleration structures
        accelerator_initialized_ = false;
    }
}

// ============================================================================
// Factory Functions
// ============================================================================

TreeSupportConfig create_minimal_support_config() {
    TreeSupportConfig config;
    config.growth_strategy = GrowthStrategy::MINIMAL;
    config.base_radius = 2.0;
    config.tip_radius = 0.4;
    config.material_saving_factor = 0.5;
    config.enable_material_optimization = true;
    config.enable_hollow_branches = true;
    config.optimize_for_removal = true;
    return config;
}

TreeSupportConfig create_balanced_support_config() {
    TreeSupportConfig config;
    config.growth_strategy = GrowthStrategy::ORGANIC;
    config.base_radius = 3.0;
    config.tip_radius = 0.4;
    config.material_saving_factor = 0.3;
    config.enable_material_optimization = true;
    config.enable_hollow_branches = true;
    config.optimize_for_removal = true;
    return config;
}

TreeSupportConfig create_maximal_support_config() {
    TreeSupportConfig config;
    config.growth_strategy = GrowthStrategy::MAXIMAL;
    config.base_radius = 4.0;
    config.tip_radius = 0.6;
    config.material_saving_factor = 0.1;
    config.enable_material_optimization = false;
    config.enable_hollow_branches = false;
    config.optimize_for_removal = false;
    config.structural_safety_factor = 3.0;
    return config;
}

TreeSupportConfig create_easy_removal_config() {
    TreeSupportConfig config;
    config.growth_strategy = GrowthStrategy::ORGANIC;
    config.base_radius = 2.5;
    config.tip_radius = 0.3;
    config.material_saving_factor = 0.4;
    config.enable_material_optimization = true;
    config.enable_hollow_branches = true;
    config.optimize_for_removal = true;
    config.enable_breakaway_patterns = true;
    config.max_removal_force = 3.0;
    return config;
}

TreeSupportConfig create_structural_support_config() {
    TreeSupportConfig config;
    config.growth_strategy = GrowthStrategy::RADIAL;
    config.base_radius = 5.0;
    config.tip_radius = 0.8;
    config.material_saving_factor = 0.1;
    config.enable_material_optimization = false;
    config.enable_hollow_branches = false;
    config.optimize_for_removal = false;
    config.structural_safety_factor = 4.0;
    return config;
}

// ============================================================================
// Utility Functions (Simplified Implementations)
// ============================================================================

double calculate_overhang_angle(const geometry::Triangle& triangle) {
    // Simplified overhang angle calculation
    geometry::Point3D normal = triangle.get_normal();
    double angle_from_vertical = std::acos(std::abs(normal.z)) * 180.0 / 3.14159;
    return angle_from_vertical;
}

double calculate_support_force(const geometry::Triangle& triangle) {
    // Simplified support force calculation
    return triangle.area() * 0.1; // Force proportional to area
}

geometry::Point3D calculate_contact_centroid(const std::vector<ContactPoint>& contacts) {
    geometry::Point3D centroid;
    if (contacts.empty()) return centroid;

    for (const auto& contact : contacts) {
        centroid.x += contact.position.x;
        centroid.y += contact.position.y;
        centroid.z += contact.position.z;
    }

    centroid.x /= contacts.size();
    centroid.y /= contacts.size();
    centroid.z /= contacts.size();

    return centroid;
}

std::vector<geometry::Point3D> find_model_perimeter_points(const geometry::TriangleMesh& model, int num_points) {
    std::vector<geometry::Point3D> perimeter_points;

    // Simplified perimeter point generation
    // In a full implementation, this would analyze the actual model perimeter

    for (int i = 0; i < num_points; ++i) {
        double angle = 2.0 * 3.14159 * i / num_points;
        double radius = 50.0; // Simplified radius
        perimeter_points.emplace_back(radius * std::cos(angle), radius * std::sin(angle), 0.0);
    }

    return perimeter_points;
}

std::vector<std::vector<ContactPoint>> group_contacts_by_angle(
    const geometry::Point3D& base,
    const std::vector<ContactPoint>& contacts) {

    std::vector<std::vector<ContactPoint>> groups(8); // 8 angular groups

    for (const auto& contact : contacts) {
        double angle = std::atan2(contact.position.y - base.y, contact.position.x - base.x);
        int group_index = static_cast<int>((angle + 3.14159) / (2.0 * 3.14159) * 8) % 8;
        groups[group_index].push_back(contact);
    }

    return groups;
}

double calculate_average_height(const std::vector<ContactPoint>& contacts) {
    if (contacts.empty()) return 0.0;

    double total_height = 0.0;
    for (const auto& contact : contacts) {
        total_height += contact.position.z;
    }

    return total_height / contacts.size();
}

geometry::Point3D find_branch_start_on_trunk(
    const SupportBranch& trunk,
    const geometry::Point3D& contact_position) {

    // Find the closest point on trunk to contact position
    geometry::Point3D closest_point;
    double min_distance = std::numeric_limits<double>::max();

    for (const auto& node : trunk.nodes) {
        double distance = node.position.distance_to(contact_position);
        if (distance < min_distance) {
            min_distance = distance;
            closest_point = node.position;
        }
    }

    return closest_point;
}

std::vector<SupportBranch> TreeSupportGenerator::generate_organic_supports(
    const std::vector<geometry::Point3D>& anchoring_points,
    const std::vector<ContactPoint>& contact_points) {

    std::vector<SupportBranch> branches;

    // Generate organic supports from each anchoring point
    for (const auto& anchor : anchoring_points) {
        auto tree_nodes = grow_organic_tree(anchor, contact_points);
        auto tree_branches = convert_nodes_to_branches(tree_nodes);
        branches.insert(branches.end(), tree_branches.begin(), tree_branches.end());
    }

    return branches;
}

std::vector<SupportBranch> TreeSupportGenerator::generate_radial_supports(
    const std::vector<geometry::Point3D>& anchoring_points,
    const std::vector<ContactPoint>& contact_points) {

    std::vector<SupportBranch> branches;

    for (const auto& anchor : anchoring_points) {
        auto radial_branches = generate_radial_branches(anchor, contact_points);
        branches.insert(branches.end(), radial_branches.begin(), radial_branches.end());
    }

    return branches;
}

std::vector<SupportBranch> TreeSupportGenerator::generate_layer_by_layer_supports(
    const std::vector<ContactPoint>& contact_points,
    const geometry::Layers& sliced_layers) {

    std::vector<SupportBranch> branches;
    double bed_height = 0.0; // Assume bed at Z=0

    for (const auto& contact : contact_points) {
        auto branch = generate_layer_by_layer_support(contact, contact.position.z, bed_height);
        if (branch.nodes.size() > 1) {
            branches.push_back(branch);
        }
    }

    return branches;
}

std::vector<SupportBranch> TreeSupportGenerator::generate_hybrid_supports(
    const std::vector<geometry::Point3D>& anchoring_points,
    const std::vector<ContactPoint>& contact_points,
    const geometry::Layers& sliced_layers) {

    // Combine multiple strategies for hybrid approach
    auto organic_branches = generate_organic_supports(anchoring_points, contact_points);
    auto layer_branches = generate_layer_by_layer_supports(contact_points, sliced_layers);

    // Merge and optimize
    std::vector<SupportBranch> hybrid_branches;
    hybrid_branches.insert(hybrid_branches.end(), organic_branches.begin(), organic_branches.end());
    hybrid_branches.insert(hybrid_branches.end(), layer_branches.begin(), layer_branches.end());

    return hybrid_branches;
}

std::vector<SupportNode> TreeSupportGenerator::grow_organic_tree(
    const geometry::Point3D& base,
    const std::vector<ContactPoint>& contacts) {

    std::vector<SupportNode> tree_nodes;

    // Create root node
    SupportNode root;
    root.position = base;
    root.direction = geometry::Point3D(0, 0, 1);
    root.radius = config_.base_radius;
    root.type = BranchType::TRUNK;
    root.is_anchored = true;
    root.growth_rate = 1.0;
    root.branching_angle = 0.0;
    root.curvature = 0.0;
    root.load_requirement = 0.0;
    tree_nodes.push_back(root);

    if (contacts.empty()) {
        return tree_nodes;
    }

    // Calculate total load requirement for all contacts
    double total_load = 0.0;
    for (const auto& contact : contacts) {
        total_load += contact.required_support_force;
    }
    root.load_requirement = total_load;

    // Sort contacts by height and distance from base for optimal growth
    std::vector<ContactPoint> sorted_contacts = contacts;
    std::sort(sorted_contacts.begin(), sorted_contacts.end(),
              [base](const ContactPoint& a, const ContactPoint& b) {
                  double dist_a = (a.position - base).length();
                  double dist_b = (b.position - base).length();
                  return dist_a < dist_b;
              });

    // Grow main trunk to average contact height
    double avg_height = 0.0;
    for (const auto& contact : sorted_contacts) {
        avg_height += contact.position.z;
    }
    avg_height /= sorted_contacts.size();

    // Grow trunk upward
    geometry::Point3D trunk_top = base;
    trunk_top.z = avg_height * 0.7; // Grow to 70% of average height

    // Generate trunk segments
    std::vector<SupportNode> trunk_nodes = grow_trunk_segments(root, trunk_top);
    tree_nodes.insert(tree_nodes.end(), trunk_nodes.begin(), trunk_nodes.end());

    // Find the highest trunk node for branching
    SupportNode* highest_node = &tree_nodes.back();
    double highest_z = highest_node->position.z;

    // Group contacts by angular sectors for balanced branching
    auto contact_groups = group_contacts_by_angle(base, sorted_contacts);

    // Generate primary branches from trunk
    for (const auto& group : contact_groups) {
        if (group.empty()) continue;

        // Find the best node on trunk to branch from
        SupportNode* branch_node = find_best_branching_node(tree_nodes, group);
        if (!branch_node) continue;

        // Create primary branch for this group
        for (const auto& contact : group) {
            if (contact.position.z > highest_z * 0.8) { // Only support higher contacts
                auto branch_nodes = grow_organic_branch_to_contact(*branch_node, contact, tree_nodes.size());
                tree_nodes.insert(tree_nodes.end(), branch_nodes.begin(), branch_nodes.end());
            }
        }
    }

    // Generate secondary branches for contacts not yet supported
    for (const auto& contact : sorted_contacts) {
        if (!is_contact_supported(contact, tree_nodes)) {
            // Find closest existing branch to extend
            SupportNode* closest_node = find_closest_support_node(contact.position, tree_nodes);
            if (closest_node) {
                auto branch_nodes = grow_organic_branch_to_contact(*closest_node, contact, tree_nodes.size());
                tree_nodes.insert(tree_nodes.end(), branch_nodes.begin(), branch_nodes.end());
            }
        }
    }

    // Optimize tree structure
    if (config_.enable_material_optimization) {
        tree_nodes = optimize_tree_structure(tree_nodes, contacts);
    }

    return tree_nodes;
}

std::vector<SupportNode> TreeSupportGenerator::grow_branch_to_contact(
    const SupportNode& root,
    const ContactPoint& contact) {

    std::vector<SupportNode> branch_nodes;

    geometry::Point3D current_pos = root.position;
    geometry::Point3D target = contact.position;
    double distance = current_pos.distance_to(target);
    int segments = static_cast<int>(distance / (config_.layer_height * 2.0));

    SupportNode current = root;

    for (int i = 0; i < segments && i < 100; ++i) {
        double t = (i + 1.0) / segments;
        geometry::Point3D next_pos = current_pos + (target - current_pos) * t;

        SupportNode next_node;
        next_node.position = next_pos;
        next_node.direction = (target - current_pos).normalized();
        next_node.radius = calculate_tapered_radius(config_.base_radius, config_.tip_radius, t, 1.0);
        next_node.type = (i == segments - 1) ? BranchType::CONTACT : BranchType::PRIMARY;
        next_node.parent_index = tree_nodes.size() + branch_nodes.size() - 1;
        next_node.load_requirement = contact.required_support_force * (1.0 - t);

        branch_nodes.push_back(next_node);
    }

    return branch_nodes;
}

std::vector<SupportBranch> TreeSupportGenerator::convert_nodes_to_branches(
    const std::vector<SupportNode>& nodes) {

    std::vector<SupportBranch> branches;
    // Simplified conversion - in reality would need proper tree traversal
    // to identify separate branches

    if (!nodes.empty()) {
        SupportBranch main_branch;
        main_branch.nodes = nodes;
        calculate_branch_statistics(main_branch);
        branches.push_back(main_branch);
    }

    return branches;
}

// Additional placeholder implementations for required methods
bool TreeSupportGenerator::would_collide_with_model(const geometry::Point3D& pos, const geometry::TriangleMesh* model) {
    // Simplified collision detection
    return false;
}

std::vector<geometry::Point3D> TreeSupportGenerator::find_additional_anchoring_points(
    const geometry::TriangleMesh& model,
    const std::vector<ContactPoint>& contact_points) {
    // Simplified additional anchoring point generation
    return std::vector<geometry::Point3D>();
}

geometry::Point3D TreeSupportGenerator::generate_organic_offset(
    const geometry::Point3D& direction,
    double angle) {
    // Generate random organic offset
    double offset_magnitude = 0.1;
    geometry::Point3D offset(
        offset_magnitude * std::cos(angle),
        offset_magnitude * std::sin(angle),
        0.0
    );
    return offset;
}

auto TreeSupportGenerator::calculate_model_bounding_box(const geometry::TriangleMesh& model) -> geometry::BoundingBox {
    geometry::BoundingBox bbox;
    // Simplified bounding box calculation
    return bbox;
}

std::vector<ContactPoint> TreeSupportGenerator::merge_nearby_contacts(
    const std::vector<ContactPoint>& contacts,
    double merge_distance) {
    // Simplified contact merging
    return contacts;
}

ContactPoint TreeSupportGenerator::create_cluster_representative(
    const std::vector<ContactPoint>& cluster) {
    // Create representative contact from cluster
    ContactPoint representative;
    if (!cluster.empty()) {
        representative = cluster[0];
        representative.contact_area = 0.0;
        representative.required_support_force = 0.0;
        for (const auto& contact : cluster) {
            representative.contact_area += contact.contact_area;
            representative.required_support_force += contact.required_support_force;
        }
        representative.contact_area /= cluster.size();
        representative.required_support_force /= cluster.size();
    }
    return representative;
}

geometry::Polygons TreeSupportGenerator::generate_branch_cross_section(
    const SupportBranch& branch,
    double layer_height) {
    // Generate cross-section of branch at given height
    geometry::Polygons cross_section;
    // Simplified implementation
    return cross_section;
}

geometry::Polygons TreeSupportGenerator::merge_overlapping_polygons(
    const geometry::Polygons& polygons) {
    // Merge overlapping polygons
    return polygons;
}

double TreeSupportGenerator::optimize_contact_area_for_removal(
    const ContactPoint& contact) {
    // Optimize contact area for easier removal
    return std::max(contact.contact_area * 0.8, config_.min_contact_area);
}

// Advanced organic tree growth helper methods
std::vector<SupportNode> TreeSupportGenerator::grow_trunk_segments(
    const SupportNode& root,
    const geometry::Point3D& target) {

    std::vector<SupportNode> trunk_nodes;

    double total_distance = root.position.distance_to(target);
    int num_segments = std::max(1, static_cast<int>(total_distance / (config_.layer_height * 2.0)));

    SupportNode current = root;

    for (int i = 1; i <= num_segments; ++i) {
        double t = static_cast<double>(i) / num_segments;
        geometry::Point3D next_pos = root.position + (target - root.position) * t;

        SupportNode segment;
        segment.position = next_pos;
        segment.direction = (target - root.position).normalized();
        segment.radius = calculate_tapered_radius(
            config_.base_radius,
            config_.base_radius * 0.8, // Trunk tapers slightly
            t, 1.0
        );
        segment.type = BranchType::TRUNK;
        segment.parent_index = (i == 1) ? 0 : trunk_nodes.size();
        segment.load_requirement = root.load_requirement * (1.0 - t * 0.5);
        segment.growth_rate = 1.0;
        segment.branching_angle = 0.0;
        segment.curvature = 0.0;
        segment.is_anchored = (i == 1);

        trunk_nodes.push_back(segment);
        current = segment;
    }

    return trunk_nodes;
}

std::vector<std::vector<ContactPoint>> TreeSupportGenerator::group_contacts_by_angle(
    const geometry::Point3D& base,
    const std::vector<ContactPoint>& contacts) {

    const int num_sectors = 8; // 8 angular sectors
    std::vector<std::vector<ContactPoint>> groups(num_sectors);

    for (const auto& contact : contacts) {
        // Calculate angle from base to contact
        double dx = contact.position.x - base.x;
        double dy = contact.position.y - base.y;
        double angle = std::atan2(dy, dx);

        // Normalize angle to 0-2π range
        if (angle < 0) angle += 2 * M_PI;

        // Determine sector
        int sector = static_cast<int>((angle / (2 * M_PI)) * num_sectors);
        sector = std::max(0, std::min(num_sectors - 1, sector));

        groups[sector].push_back(contact);
    }

    return groups;
}

SupportNode* TreeSupportGenerator::find_best_branching_node(
    std::vector<SupportNode>& tree_nodes,
    const std::vector<ContactPoint>& contacts) {

    if (tree_nodes.empty() || contacts.empty()) return nullptr;

    // Calculate centroid of contact group
    geometry::Point3D contact_centroid;
    for (const auto& contact : contacts) {
        contact_centroid = contact_centroid + contact.position;
    }
    contact_centroid = contact_centroid / static_cast<double>(contacts.size());

    // Find the best trunk node for branching
    SupportNode* best_node = nullptr;
    double best_score = -1.0;

    for (auto& node : tree_nodes) {
        if (node.type == BranchType::TRUNK) {
            double distance = node.position.distance_to(contact_centroid);
            double height_factor = node.position.z / 100.0; // Prefer higher nodes
            double score = 1.0 / (1.0 + distance * 0.1) + height_factor;

            if (score > best_score) {
                best_score = score;
                best_node = &node;
            }
        }
    }

    return best_node;
}

std::vector<SupportNode> TreeSupportGenerator::grow_organic_branch_to_contact(
    const SupportNode& parent,
    const ContactPoint& contact,
    int parent_index_offset) {

    std::vector<SupportNode> branch_nodes;

    geometry::Point3D start = parent.position;
    geometry::Point3D target = contact.position;
    double total_distance = start.distance_to(target);

    if (total_distance < config_.min_branch_length) {
        return branch_nodes;
    }

    // Calculate optimal growth path with organic curvature
    int num_segments = std::max(2, static_cast<int>(total_distance / config_.min_branch_length));
    num_segments = std::min(num_segments, 50); // Limit segments for performance

    SupportNode current = parent;
    current.parent_index = parent_index_offset;

    for (int i = 1; i <= num_segments; ++i) {
        double t = static_cast<double>(i) / num_segments;

        // Calculate organic growth direction with curvature
        geometry::Point3D ideal_direction = (target - start).normalized();

        // Add organic curvature based on branching angle
        double curvature_factor = std::sin(t * M_PI) * config_.max_curvature;
        double random_offset = (distribution_(random_generator_) - 0.5) * 0.1;

        geometry::Point3D growth_direction = ideal_direction;
        growth_direction.x += curvature_factor * std::cos(t * M_PI * 2) + random_offset;
        growth_direction.y += curvature_factor * std::sin(t * M_PI * 2) + random_offset;
        growth_direction = growth_direction.normalized();

        // Calculate segment position
        double segment_length = total_distance / num_segments;
        geometry::Point3D next_pos = current.position + growth_direction * segment_length;

        // Create branch segment
        SupportNode segment;
        segment.position = next_pos;
        segment.direction = growth_direction;
        segment.radius = calculate_tapered_radius(
            parent.radius * 0.8, // Start smaller than parent
            config_.tip_radius,
            t, 1.0
        );
        segment.type = (i == num_segments) ? BranchType::CONTACT : BranchType::PRIMARY;
        segment.parent_index = (i == 1) ? parent_index_offset :
                              (parent_index_offset + branch_nodes.size());
        segment.load_requirement = contact.required_support_force * (1.0 - t * 0.5);
        segment.growth_rate = config_.growth_strategy == GrowthStrategy::ORGANIC ? 1.0 : 0.8;
        segment.branching_angle = calculate_branching_angle(current, contact);
        segment.curvature = curvature_factor;
        segment.is_anchored = false;

        branch_nodes.push_back(segment);
        current = segment;
    }

    return branch_nodes;
}

bool TreeSupportGenerator::is_contact_supported(
    const ContactPoint& contact,
    const std::vector<SupportNode>& tree_nodes) {

    const double support_radius = config_.tip_radius * 2.0;

    for (const auto& node : tree_nodes) {
        if (node.type == BranchType::CONTACT) {
            double distance = node.position.distance_to(contact.position);
            if (distance < support_radius) {
                return true;
            }
        }
    }

    return false;
}

SupportNode* TreeSupportGenerator::find_closest_support_node(
    const geometry::Point3D& position,
    std::vector<SupportNode>& tree_nodes) {

    SupportNode* closest = nullptr;
    double min_distance = std::numeric_limits<double>::max();

    for (auto& node : tree_nodes) {
        if (node.type != BranchType::CONTACT) { // Don't extend from contact points
            double distance = node.position.distance_to(position);
            if (distance < min_distance) {
                min_distance = distance;
                closest = &node;
            }
        }
    }

    return (min_distance < 50.0) ? closest : nullptr; // Max extension distance
}

std::vector<SupportNode> TreeSupportGenerator::optimize_tree_structure(
    std::vector<SupportNode> tree_nodes,
    const std::vector<ContactPoint>& contacts) {

    // Remove redundant nodes while maintaining support coverage
    std::vector<SupportNode> optimized;
    optimized.reserve(tree_nodes.size());

    // Always keep the root and trunk nodes
    for (const auto& node : tree_nodes) {
        if (node.type == BranchType::TRUNK || node.is_anchored) {
            optimized.push_back(node);
        }
    }

    // Add contact points and essential intermediate nodes
    for (const auto& node : tree_nodes) {
        if (node.type == BranchType::CONTACT) {
            optimized.push_back(node);
        } else if (node.type == BranchType::PRIMARY) {
            // Keep primary nodes that are structurally important
            bool is_essential = is_node_structurally_essential(node, contacts);
            if (is_essential) {
                optimized.push_back(node);
            }
        }
    }

    // Update parent indices
    for (size_t i = 0; i < optimized.size(); ++i) {
        // Find new parent index
        for (size_t j = 0; j < i; ++j) {
            if (optimized[j].position.distance_to(optimized[i].position) < config_.min_branch_length) {
                optimized[i].parent_index = static_cast<int>(j);
                break;
            }
        }
    }

    return optimized;
}

bool TreeSupportGenerator::is_node_structurally_essential(
    const SupportNode& node,
    const std::vector<ContactPoint>& contacts) {

    // A node is essential if:
    // 1. It supports high-load contacts
    // 2. It's a critical branching point
    // 3. Removing it would compromise support coverage

    if (node.load_requirement > 2.0) { // High load threshold
        return true;
    }

    // Check if it's close to any contact point
    for (const auto& contact : contacts) {
        double distance = node.position.distance_to(contact.position);
        if (distance < config_.contact_pattern_size * 2.0) {
            return true;
        }
    }

    // Check branching factor
    int child_count = 0;
    for (const auto& contact : contacts) {
        if (node.position.distance_to(contact.position) < 20.0) {
            child_count++;
        }
    }

    return child_count > 2; // Critical branching point
}

double TreeSupportGenerator::calculate_branching_angle(
    const SupportNode& parent,
    const ContactPoint& target_contact) {

    // Calculate optimal branching angle based on parent direction and target
    geometry::Point3D to_target = (target_contact.position - parent.position).normalized();
    double angle = std::acos(parent.direction.dot(to_target));

    // Limit to maximum branching angle
    return std::min(angle * 180.0 / M_PI, config_.max_branching_angle);
}

std::vector<geometry::Point3D> TreeSupportGenerator::find_bed_anchoring_points(
    const geometry::TriangleMesh& model) {
    // Find optimal anchoring points on bed
    return std::vector<geometry::Point3D>();
}

} // namespace algorithms
} // namespace turbo_snail