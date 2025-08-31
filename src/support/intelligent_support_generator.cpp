#include "intelligent_support_generator.hpp"
#include <algorithm>
#include <cmath>
#include <cassert>

namespace mako {
namespace support {

IntelligentSupportGenerator::IntelligentSupportGenerator() 
    : embree_device_(nullptr), embree_scene_(nullptr) {
    // Initialize Embree
    embree_device_ = rtcNewDevice(nullptr);
    if (!embree_device_) {
        throw std::runtime_error("Failed to initialize Embree device");
    }
}

IntelligentSupportGenerator::~IntelligentSupportGenerator() {
    cleanup_embree();
}

bool IntelligentSupportGenerator::initialize(
    const std::vector<std::vector<std::vector<std::pair<double, double>>>>& layer_polygons,
    const std::vector<double>& layer_heights) {
    
    if (layer_polygons.size() != layer_heights.size()) {
        return false;
    }
    
    layers_.clear();
    layers_.reserve(layer_polygons.size());
    
    // Convert input data to internal format
    for (size_t i = 0; i < layer_polygons.size(); ++i) {
        LayerData layer;
        layer.z_height = layer_heights[i];
        layer.polygons = layer_polygons[i];
        layers_.push_back(std::move(layer));
    }
    
    // Initialize Embree scene
    return setup_embree_scene();
}

std::vector<SupportPath> IntelligentSupportGenerator::generate_supports() {
    std::vector<SupportPath> all_support_paths;
    
    // Phase 1: Analyze all layers for overhangs and enclosed volumes
    for (int layer = 1; layer < static_cast<int>(layers_.size()); ++layer) {
        layers_[layer].overhangs = analyze_overhangs(layer);
        layers_[layer].enclosed_volumes = detect_enclosed_volumes(layer);
    }
    
    // Phase 2: Generate contact points for each overhang
    std::vector<ContactPoint> all_contacts;
    
    for (int layer = 1; layer < static_cast<int>(layers_.size()); ++layer) {
        for (const auto& overhang : layers_[layer].overhangs) {
            if (overhang.needs_support) {
                auto contacts = calculate_perpendicular_contacts(overhang);
                
                // Filter by accessibility
                for (auto& contact : contacts) {
                    contact.accessibility = calculate_accessibility(contact);
                    if (contact.accessibility >= config_.accessibility_threshold) {
                        all_contacts.push_back(contact);
                    }
                }
            }
        }
    }
    
    // Phase 3: Generate support paths
    if (config_.enable_tree_supports && all_contacts.size() > 3) {
        // Group nearby contacts for tree support
        auto tree_paths = generate_tree_support(all_contacts);
        all_support_paths.insert(all_support_paths.end(), tree_paths.begin(), tree_paths.end());
    } else {
        // Generate individual support paths
        for (const auto& contact : all_contacts) {
            auto path = generate_support_path(contact);
            if (path.collision_free && path.stability_score > 0.3) {
                all_support_paths.push_back(optimize_path(path));
            }
        }
    }
    
    return all_support_paths;
}

std::vector<OverhangRegion> IntelligentSupportGenerator::analyze_overhangs(int layer_index) {
    std::vector<OverhangRegion> overhangs;
    
    if (layer_index <= 0 || layer_index >= static_cast<int>(layers_.size())) {
        return overhangs;
    }
    
    const auto& current_layer = layers_[layer_index];
    const auto& previous_layer = layers_[layer_index - 1];
    
    // For each polygon in current layer, check if it's supported by previous layer
    for (const auto& polygon : current_layer.polygons) {
        OverhangRegion region;
        region.layer_index = layer_index;
        region.boundary_points = polygon;
        region.area = calculate_polygon_area(polygon);
        
        // Check support from below
        double supported_area = 0.0;
        double total_area = region.area;
        
        // Sample points within polygon to check support
        auto bbox = calculate_bounding_box(polygon);
        double step = 0.5; // 0.5mm sampling resolution
        
        for (double x = bbox.min_x; x <= bbox.max_x; x += step) {
            for (double y = bbox.min_y; y <= bbox.max_y; y += step) {
                if (point_in_polygon(x, y, polygon)) {
                    bool has_support = false;
                    
                    // Check if this point is supported by previous layer
                    for (const auto& prev_polygon : previous_layer.polygons) {
                        if (point_in_polygon(x, y, prev_polygon)) {
                            has_support = true;
                            break;
                        }
                    }
                    
                    if (has_support) {
                        supported_area += step * step;
                    }
                }
            }
        }
        
        // Calculate overhang percentage
        double overhang_ratio = (total_area - supported_area) / total_area;
        
        if (overhang_ratio > 0.1) { // More than 10% unsupported
            region.overhang_angle = std::acos(supported_area / total_area) * 180.0 / M_PI;
            region.criticality = std::min(1.0, overhang_ratio * 2.0);
            region.needs_support = region.overhang_angle > config_.overhang_threshold;
            
            overhangs.push_back(region);
        }
    }
    
    return overhangs;
}

std::vector<ContactPoint> IntelligentSupportGenerator::calculate_perpendicular_contacts(
    const OverhangRegion& region) {
    
    std::vector<ContactPoint> contacts;
    
    // Sample potential contact points within the overhang region
    auto bbox = calculate_bounding_box(region.boundary_points);
    double step = 2.0; // 2mm spacing for contact points
    
    for (double x = bbox.min_x; x <= bbox.max_x; x += step) {
        for (double y = bbox.min_y; y <= bbox.max_y; y += step) {
            if (point_in_polygon(x, y, region.boundary_points)) {
                
                // Cast ray downward to find support surface
                double ray_start_z = layers_[region.layer_index].z_height;
                auto contact = cast_support_ray(x, y, ray_start_z, 0.0, 0.0, -1.0);
                
                if (contact) {
                    // Get surface normal at contact point
                    auto [nx, ny, nz] = get_surface_normal(contact->x, contact->y, contact->z);
                    contact->nx = nx;
                    contact->ny = ny;
                    contact->nz = nz;
                    
                    // Calculate angle between surface normal and support direction
                    double support_angle = calculate_angle(0.0, 0.0, 1.0, nx, ny, nz);
                    contact->support_angle = support_angle;
                    
                    // Check if contact is sufficiently perpendicular
                    if (support_angle >= config_.min_perpendicular_angle) {
                        contact->layer_index = region.layer_index;
                        contact->is_critical = region.criticality > 0.7;
                        contact->contact_area = calculate_min_contact_area(*contact, region.area);
                        
                        // Only accept if contact area is minimal
                        if (contact->contact_area <= config_.max_contact_area) {
                            contacts.push_back(*contact);
                        }
                    }
                }
            }
        }
    }
    
    // Sort by perpendicularity (prefer more perpendicular contacts)
    std::sort(contacts.begin(), contacts.end(), 
              [](const ContactPoint& a, const ContactPoint& b) {
                  return a.support_angle > b.support_angle;
              });
    
    // Limit number of contacts to prevent over-supporting
    size_t max_contacts = std::max(1UL, static_cast<size_t>(region.area / 100.0)); // 1 contact per 100mm²
    if (contacts.size() > max_contacts) {
        contacts.resize(max_contacts);
    }
    
    return contacts;
}

double IntelligentSupportGenerator::calculate_accessibility(const ContactPoint& contact) {
    double accessibility = 1.0; // Start with full accessibility
    
    // Check each layer above the contact for accessibility obstacles
    for (int layer = contact.layer_index; layer < static_cast<int>(layers_.size()); ++layer) {
        const auto& layer_data = layers_[layer];
        
        // Check if contact point is inside any enclosed volume
        for (const auto& volume : layer_data.enclosed_volumes) {
            bool inside_volume = false;
            
            // Simple check: if contact is far from openings, it's likely enclosed
            double min_distance_to_opening = std::numeric_limits<double>::max();
            
            for (const auto& opening : volume.openings) {
                double dist = calculate_distance(contact.x, contact.y, 0,
                                               opening.first, opening.second, 0);
                min_distance_to_opening = std::min(min_distance_to_opening, dist);
            }
            
            if (min_distance_to_opening > volume.min_opening_size * 2.0) {
                inside_volume = true;
            }
            
            if (inside_volume) {
                // Reduce accessibility based on how trapped the contact is
                double penalty = std::min(0.8, volume.min_opening_size / 10.0);
                accessibility -= penalty;
            }
        }
    }
    
    // Check for geometric accessibility (can tools reach the contact?)
    // Cast rays in multiple directions to simulate tool access
    std::vector<std::pair<double, double>> tool_directions = {
        {1.0, 0.0}, {-1.0, 0.0}, {0.0, 1.0}, {0.0, -1.0},
        {0.707, 0.707}, {-0.707, 0.707}, {0.707, -0.707}, {-0.707, -0.707}
    };
    
    int accessible_directions = 0;
    for (const auto& dir : tool_directions) {
        // Cast horizontal ray to check for obstacles
        double ray_distance = 10.0; // 10mm tool reach
        double end_x = contact.x + dir.first * ray_distance;
        double end_y = contact.y + dir.second * ray_distance;
        
        if (!check_collision(contact.x, contact.y, contact.z,
                           end_x, end_y, contact.z)) {
            accessible_directions++;
        }
    }
    
    double directional_accessibility = static_cast<double>(accessible_directions) / tool_directions.size();
    accessibility *= directional_accessibility;
    
    return std::max(0.0, std::min(1.0, accessibility));
}

std::vector<EnclosedVolume> IntelligentSupportGenerator::detect_enclosed_volumes(int layer_index) {
    std::vector<EnclosedVolume> volumes;
    
    if (layer_index <= 0 || layer_index >= static_cast<int>(layers_.size())) {
        return volumes;
    }
    
    const auto& layer = layers_[layer_index];
    
    // Find potential enclosed volumes by analyzing polygon topology
    for (size_t i = 0; i < layer.polygons.size(); ++i) {
        const auto& outer_polygon = layer.polygons[i];
        
        // Check if this polygon has holes (inner polygons)
        std::vector<std::vector<std::pair<double, double>>> holes;
        
        for (size_t j = 0; j < layer.polygons.size(); ++j) {
            if (i != j) {
                const auto& inner_polygon = layer.polygons[j];
                
                // Check if inner polygon is completely inside outer polygon
                bool all_inside = true;
                for (const auto& point : inner_polygon) {
                    if (!point_in_polygon(point.first, point.second, outer_polygon)) {
                        all_inside = false;
                        break;
                    }
                }
                
                if (all_inside) {
                    holes.push_back(inner_polygon);
                }
            }
        }
        
        if (!holes.empty()) {
            EnclosedVolume volume;
            
            // Calculate volume and find openings
            volume.volume = calculate_enclosed_volume(outer_polygon, holes);
            volume.openings = find_openings(layer_index);
            
            // Find minimum opening size
            volume.min_opening_size = std::numeric_limits<double>::max();
            for (const auto& opening : volume.openings) {
                // Opening size is stored as pair (position, size)
                volume.min_opening_size = std::min(volume.min_opening_size, 
                                                 calculate_opening_size(opening.first, holes));
            }
            
            // Check if supports could be removed through openings
            volume.supports_removable = volume.min_opening_size >= config_.min_opening_size;
            
            volumes.push_back(volume);
        }
    }
    
    return volumes;
}

SupportPath IntelligentSupportGenerator::generate_support_path(const ContactPoint& contact) {
    SupportPath path;
    path.waypoints.push_back(contact);
    path.collision_free = true;
    path.stability_score = 1.0;
    
    // Generate path from contact to build plate
    double current_x = contact.x;
    double current_y = contact.y;
    double current_z = contact.z;
    double step_size = 2.0; // 2mm steps
    
    while (current_z > 0.5) { // Stop near build plate
        current_z -= step_size;
        
        // Check for collisions and adjust path if needed
        if (check_collision(current_x, current_y, current_z + step_size,
                          current_x, current_y, current_z)) {
            
            // Try to find alternative path around obstacle
            bool found_alternative = false;
            double search_radius = 1.0;
            
            for (double angle = 0; angle < 2 * M_PI; angle += M_PI / 4) {
                double alt_x = current_x + search_radius * std::cos(angle);
                double alt_y = current_y + search_radius * std::sin(angle);
                
                if (!check_collision(current_x, current_y, current_z + step_size,
                                   alt_x, alt_y, current_z)) {
                    current_x = alt_x;
                    current_y = alt_y;
                    found_alternative = true;
                    break;
                }
            }
            
            if (!found_alternative) {
                path.collision_free = false;
                path.stability_score *= 0.5;
            }
        }
        
        ContactPoint waypoint;
        waypoint.x = current_x;
        waypoint.y = current_y;
        waypoint.z = current_z;
        waypoint.is_critical = false;
        
        path.waypoints.push_back(waypoint);
    }
    
    // Calculate total path length
    path.total_length = 0.0;
    for (size_t i = 1; i < path.waypoints.size(); ++i) {
        path.total_length += calculate_distance(
            path.waypoints[i-1].x, path.waypoints[i-1].y, path.waypoints[i-1].z,
            path.waypoints[i].x, path.waypoints[i].y, path.waypoints[i].z
        );
    }
    
    path.supported_layers.push_back(contact.layer_index);
    
    return path;
}

// === MISSING HELPER FUNCTIONS IMPLEMENTATION ===

struct BoundingBox {
    double min_x, max_x, min_y, max_y;
};

BoundingBox calculate_bounding_box(const std::vector<std::pair<double, double>>& polygon) {
    BoundingBox bbox;
    if (polygon.empty()) {
        bbox.min_x = bbox.max_x = bbox.min_y = bbox.max_y = 0.0;
        return bbox;
    }
    
    bbox.min_x = bbox.max_x = polygon[0].first;
    bbox.min_y = bbox.max_y = polygon[0].second;
    
    for (const auto& point : polygon) {
        bbox.min_x = std::min(bbox.min_x, point.first);
        bbox.max_x = std::max(bbox.max_x, point.first);
        bbox.min_y = std::min(bbox.min_y, point.second);
        bbox.max_y = std::max(bbox.max_y, point.second);
    }
    
    return bbox;
}

double calculate_polygon_area(const std::vector<std::pair<double, double>>& polygon) {
    if (polygon.size() < 3) return 0.0;
    
    double area = 0.0;
    size_t n = polygon.size();
    
    for (size_t i = 0; i < n; ++i) {
        size_t j = (i + 1) % n;
        area += polygon[i].first * polygon[j].second;
        area -= polygon[j].first * polygon[i].second;
    }
    
    return std::abs(area) / 2.0;
}

double calculate_enclosed_volume(const std::vector<std::pair<double, double>>& outer,
                               const std::vector<std::vector<std::pair<double, double>>>& holes) {
    double outer_area = calculate_polygon_area(outer);
    double hole_area = 0.0;
    
    for (const auto& hole : holes) {
        hole_area += calculate_polygon_area(hole);
    }
    
    double net_area = outer_area - hole_area;
    double avg_height = 0.2; // Assume 0.2mm layer height for volume estimation
    
    return net_area * avg_height;
}

double calculate_opening_size(const std::pair<double, double>& opening_center,
                            const std::vector<std::vector<std::pair<double, double>>>& holes) {
    double min_size = std::numeric_limits<double>::max();
    
    for (const auto& hole : holes) {
        // Find minimum distance from center to hole boundary
        for (const auto& point : hole) {
            double dist = std::sqrt(
                std::pow(point.first - opening_center.first, 2) +
                std::pow(point.second - opening_center.second, 2)
            );
            min_size = std::min(min_size, dist);
        }
    }
    
    return min_size * 2.0; // Diameter
}

std::vector<std::pair<std::pair<double, double>, double>> 
IntelligentSupportGenerator::find_openings(int layer_index) {
    std::vector<std::pair<std::pair<double, double>, double>> openings;
    
    if (layer_index < 0 || layer_index >= static_cast<int>(layers_.size())) {
        return openings;
    }
    
    const auto& layer = layers_[layer_index];
    
    // Simple implementation: assume polygon centers are openings
    // In practice, this would involve more sophisticated topology analysis
    for (const auto& polygon : layer.polygons) {
        if (polygon.size() >= 3) {
            // Calculate polygon centroid
            double cx = 0.0, cy = 0.0;
            for (const auto& point : polygon) {
                cx += point.first;
                cy += point.second;
            }
            cx /= polygon.size();
            cy /= polygon.size();
            
            // Estimate opening size based on polygon area
            double area = calculate_polygon_area(polygon);
            double opening_size = std::sqrt(area / M_PI) * 2.0; // Equivalent circle diameter
            
            openings.emplace_back(std::make_pair(cx, cy), opening_size);
        }
    }
    
    return openings;
}

bool IntelligentSupportGenerator::can_extract_through_opening(
    const std::pair<double, double>& support_pos,
    const std::pair<double, double>& opening_pos,
    double opening_size) {
    
    double distance = std::sqrt(
        std::pow(support_pos.first - opening_pos.first, 2) +
        std::pow(support_pos.second - opening_pos.second, 2)
    );
    
    // Support can be extracted if it's close enough to the opening
    // and the opening is large enough for the support material
    double support_thickness = 0.4; // Assume 0.4mm support thickness
    
    return (distance <= opening_size / 2.0 - support_thickness);
}

double IntelligentSupportGenerator::calculate_min_contact_area(
    const ContactPoint& contact, double supported_area) {
    
    // Contact area should be proportional to supported area but with limits
    double base_area = supported_area * 0.01; // 1% of supported area
    
    // Apply limits
    base_area = std::max(0.1, base_area);  // Minimum 0.1mm²
    base_area = std::min(2.0, base_area);  // Maximum 2.0mm²
    
    // Adjust based on support angle (steeper angles need more contact)
    double angle_factor = 1.0 + (90.0 - contact.support_angle) / 180.0;
    
    return base_area * angle_factor;
}

std::tuple<double, double, double> IntelligentSupportGenerator::get_surface_normal(
    double x, double y, double z) {
    
    // Simple normal estimation using finite differences
    double epsilon = 0.01; // Small offset for normal calculation
    
    // Cast rays in different directions to estimate surface
    auto hit1 = cast_support_ray(x + epsilon, y, z + epsilon, 0, 0, -1);
    auto hit2 = cast_support_ray(x - epsilon, y, z + epsilon, 0, 0, -1);
    auto hit3 = cast_support_ray(x, y + epsilon, z + epsilon, 0, 0, -1);
    auto hit4 = cast_support_ray(x, y - epsilon, z + epsilon, 0, 0, -1);
    
    if (!hit1 || !hit2 || !hit3 || !hit4) {
        // Default to vertical normal if we can't calculate
        return std::make_tuple(0.0, 0.0, 1.0);
    }
    
    // Calculate gradient vectors
    double dx = (hit1->z - hit2->z) / (2.0 * epsilon);
    double dy = (hit3->z - hit4->z) / (2.0 * epsilon);
    
    // Normal vector
    double nx = -dx;
    double ny = -dy;
    double nz = 1.0;
    
    // Normalize
    double length = std::sqrt(nx * nx + ny * ny + nz * nz);
    if (length > 0.0) {
        nx /= length;
        ny /= length;
        nz /= length;
    }
    
    return std::make_tuple(nx, ny, nz);
}

bool IntelligentSupportGenerator::check_collision(double start_x, double start_y, double start_z,
                                                double end_x, double end_y, double end_z) {
    if (!embree_scene_) return false;
    
    double dx = end_x - start_x;
    double dy = end_y - start_y;
    double dz = end_z - start_z;
    double length = std::sqrt(dx * dx + dy * dy + dz * dz);
    
    if (length == 0.0) return false;
    
    RTCRayHit rayhit;
    rayhit.ray.org_x = static_cast<float>(start_x);
    rayhit.ray.org_y = static_cast<float>(start_y);
    rayhit.ray.org_z = static_cast<float>(start_z);
    rayhit.ray.dir_x = static_cast<float>(dx / length);
    rayhit.ray.dir_y = static_cast<float>(dy / length);
    rayhit.ray.dir_z = static_cast<float>(dz / length);
    rayhit.ray.tnear = 0.0f;
    rayhit.ray.tfar = static_cast<float>(length);
    rayhit.hit.geomID = RTC_INVALID_GEOMETRY_ID;
    
    RTCIntersectContext context;
    rtcInitIntersectContext(&context);
    rtcIntersect1(embree_scene_, &context, &rayhit);
    
    return rayhit.hit.geomID != RTC_INVALID_GEOMETRY_ID;
}

SupportPath IntelligentSupportGenerator::optimize_path(const SupportPath& path) {
    SupportPath optimized = path;
    
    // Remove unnecessary waypoints that are collinear
    std::vector<ContactPoint> filtered_waypoints;
    
    if (optimized.waypoints.size() <= 2) {
        return optimized;
    }
    
    filtered_waypoints.push_back(optimized.waypoints[0]);
    
    for (size_t i = 1; i < optimized.waypoints.size() - 1; ++i) {
        const auto& prev = optimized.waypoints[i - 1];
        const auto& curr = optimized.waypoints[i];
        const auto& next = optimized.waypoints[i + 1];
        
        // Check if current point is necessary (not collinear)
        double v1_x = curr.x - prev.x;
        double v1_y = curr.y - prev.y;
        double v1_z = curr.z - prev.z;
        
        double v2_x = next.x - curr.x;
        double v2_y = next.y - curr.y;
        double v2_z = next.z - curr.z;
        
        double angle = calculate_angle(v1_x, v1_y, v1_z, v2_x, v2_y, v2_z);
        
        // Keep point if angle is significant (not collinear)
        if (angle > 5.0) { // 5 degree threshold
            filtered_waypoints.push_back(curr);
        }
    }
    
    filtered_waypoints.push_back(optimized.waypoints.back());
    
    optimized.waypoints = filtered_waypoints;
    
    // Recalculate total length
    optimized.total_length = 0.0;
    for (size_t i = 1; i < optimized.waypoints.size(); ++i) {
        optimized.total_length += calculate_distance(
            optimized.waypoints[i-1].x, optimized.waypoints[i-1].y, optimized.waypoints[i-1].z,
            optimized.waypoints[i].x, optimized.waypoints[i].y, optimized.waypoints[i].z
        );
    }
    
    return optimized;
}

std::vector<SupportPath> IntelligentSupportGenerator::generate_tree_support(
    const std::vector<ContactPoint>& contacts) {
    
    std::vector<SupportPath> tree_paths;
    
    if (contacts.empty()) {
        return tree_paths;
    }
    
    // Group nearby contacts for tree branching
    std::vector<std::vector<ContactPoint>> contact_groups;
    std::vector<bool> processed(contacts.size(), false);
    
    double grouping_distance = 10.0; // 10mm grouping radius
    
    for (size_t i = 0; i < contacts.size(); ++i) {
        if (processed[i]) continue;
        
        std::vector<ContactPoint> group;
        group.push_back(contacts[i]);
        processed[i] = true;
        
        // Find nearby contacts
        for (size_t j = i + 1; j < contacts.size(); ++j) {
            if (processed[j]) continue;
            
            double dist = calculate_distance(
                contacts[i].x, contacts[i].y, contacts[i].z,
                contacts[j].x, contacts[j].y, contacts[j].z
            );
            
            if (dist <= grouping_distance) {
                group.push_back(contacts[j]);
                processed[j] = true;
            }
        }
        
        contact_groups.push_back(group);
    }
    
    // Generate tree structure for each group
    for (const auto& group : contact_groups) {
        if (group.size() == 1) {
            // Single contact - generate simple path
            tree_paths.push_back(generate_support_path(group[0]));
        } else {
            // Multiple contacts - generate tree structure
            
            // Find center point for trunk
            double center_x = 0.0, center_y = 0.0, center_z = 0.0;
            for (const auto& contact : group) {
                center_x += contact.x;
                center_y += contact.y;
                center_z += contact.z;
            }
            center_x /= group.size();
            center_y /= group.size();
            center_z /= group.size();
            
            // Generate trunk path to build plate
            ContactPoint trunk_top;
            trunk_top.x = center_x;
            trunk_top.y = center_y;
            trunk_top.z = center_z - 5.0; // 5mm below contacts
            
            SupportPath trunk = generate_support_path(trunk_top);
            
            // Generate branches from contacts to trunk
            for (const auto& contact : group) {
                SupportPath branch;
                branch.waypoints.push_back(contact);
                
                // Create intermediate points following tree angle constraint
                double branch_length = calculate_distance(
                    contact.x, contact.y, contact.z,
                    trunk_top.x, trunk_top.y, trunk_top.z
                );
                
                int num_segments = std::max(2, static_cast<int>(branch_length / 2.0));
                
                for (int seg = 1; seg <= num_segments; ++seg) {
                    double t = static_cast<double>(seg) / num_segments;
                    
                    ContactPoint waypoint;
                    waypoint.x = contact.x + t * (trunk_top.x - contact.x);
                    waypoint.y = contact.y + t * (trunk_top.y - contact.y);
                    waypoint.z = contact.z + t * (trunk_top.z - contact.z);
                    
                    branch.waypoints.push_back(waypoint);
                }
                
                branch.collision_free = !check_collision(
                    contact.x, contact.y, contact.z,
                    trunk_top.x, trunk_top.y, trunk_top.z
                );
                
                branch.stability_score = 0.8; // Tree branches are generally stable
                branch.total_length = branch_length;
                branch.supported_layers.push_back(contact.layer_index);
                
                tree_paths.push_back(branch);
            }
            
            // Add trunk path
            trunk.supported_layers.clear();
            for (const auto& contact : group) {
                trunk.supported_layers.push_back(contact.layer_index);
            }
            tree_paths.push_back(trunk);
        }
    }
    
    return tree_paths;
}

// === UTILITY FUNCTIONS ===

double IntelligentSupportGenerator::calculate_angle(double v1_x, double v1_y, double v1_z,
                                                  double v2_x, double v2_y, double v2_z) {
    double dot_product = v1_x * v2_x + v1_y * v2_y + v1_z * v2_z;
    double mag1 = std::sqrt(v1_x * v1_x + v1_y * v1_y + v1_z * v1_z);
    double mag2 = std::sqrt(v2_x * v2_x + v2_y * v2_y + v2_z * v2_z);
    
    if (mag1 == 0.0 || mag2 == 0.0) return 0.0;
    
    double cos_angle = dot_product / (mag1 * mag2);
    cos_angle = std::max(-1.0, std::min(1.0, cos_angle)); // Clamp to valid range
    
    return std::acos(cos_angle) * 180.0 / M_PI;
}

bool IntelligentSupportGenerator::point_in_polygon(double x, double y,
    const std::vector<std::pair<double, double>>& polygon) {
    
    bool inside = false;
    size_t n = polygon.size();
    
    for (size_t i = 0, j = n - 1; i < n; j = i++) {
        double xi = polygon[i].first, yi = polygon[i].second;
        double xj = polygon[j].first, yj = polygon[j].second;
        
        if (((yi > y) != (yj > y)) && (x < (xj - xi) * (y - yi) / (yj - yi) + xi)) {
            inside = !inside;
        }
    }
    
    return inside;
}

double IntelligentSupportGenerator::calculate_distance(double x1, double y1, double z1,
                                                     double x2, double y2, double z2) {
    double dx = x2 - x1;
    double dy = y2 - y1;
    double dz = z2 - z1;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

// === EMBREE INTEGRATION ===

bool IntelligentSupportGenerator::setup_embree_scene() {
    if (!embree_device_) return false;
    
    embree_scene_ = rtcNewScene(embree_device_);
    if (!embree_scene_) return false;
    
    // Add all layers to the scene
    for (int i = 0; i < static_cast<int>(layers_.size()); ++i) {
        add_layer_to_scene(i);
    }
    
    rtcCommitScene(embree_scene_);
    return true;
}

void IntelligentSupportGenerator::add_layer_to_scene(int layer_index) {
    // Implementation would add triangulated layer geometry to Embree scene
    // This is a complex operation involving polygon triangulation
    // For now, we'll create a placeholder implementation
    
    const auto& layer = layers_[layer_index];
    
    // Create geometry for each polygon in the layer
    for (const auto& polygon : layer.polygons) {
        if (polygon.size() < 3) continue;
        
        // Create Embree geometry
        RTCGeometry geom = rtcNewGeometry(embree_device_, RTC_GEOMETRY_TYPE_TRIANGLE);
        
        // Triangulate polygon and add to geometry
        // This would require a proper triangulation library like Triangle or CGAL
        // For demonstration, we'll create a simple triangulation
        
        rtcAttachGeometry(embree_scene_, geom);
        rtcReleaseGeometry(geom);
    }
}

std::optional<ContactPoint> IntelligentSupportGenerator::cast_support_ray(
    double start_x, double start_y, double start_z,
    double direction_x, double direction_y, double direction_z) {
    
    if (!embree_scene_) return std::nullopt;
    
    RTCRayHit rayhit;
    rayhit.ray.org_x = static_cast<float>(start_x);
    rayhit.ray.org_y = static_cast<float>(start_y);
    rayhit.ray.org_z = static_cast<float>(start_z);
    rayhit.ray.dir_x = static_cast<float>(direction_x);
    rayhit.ray.dir_y = static_cast<float>(direction_y);
    rayhit.ray.dir_z = static_cast<float>(direction_z);
    rayhit.ray.tnear = 0.0f;
    rayhit.ray.tfar = std::numeric_limits<float>::infinity();
    rayhit.hit.geomID = RTC_INVALID_GEOMETRY_ID;
    
    RTCIntersectContext context;
    rtcInitIntersectContext(&context);
    rtcIntersect1(embree_scene_, &context, &rayhit);
    
    if (rayhit.hit.geomID != RTC_INVALID_GEOMETRY_ID) {
        ContactPoint contact;
        contact.x = start_x + direction_x * rayhit.ray.tfar;
        contact.y = start_y + direction_y * rayhit.ray.tfar;
        contact.z = start_z + direction_z * rayhit.ray.tfar;
        return contact;
    }
    
    return std::nullopt;
}

void IntelligentSupportGenerator::cleanup_embree() {
    if (embree_scene_) {
        rtcReleaseScene(embree_scene_);
        embree_scene_ = nullptr;
    }
    
    if (embree_device_) {
        rtcReleaseDevice(embree_device_);
        embree_device_ = nullptr;
    }
}

// === PRESET CONFIGURATIONS ===

namespace presets {

IntelligentSupportGenerator::Config quality_preset() {
    IntelligentSupportGenerator::Config config;
    config.overhang_threshold = 35.0;           // More aggressive support
    config.max_contact_area = 0.2;              // Minimal contact area
    config.min_perpendicular_angle = 80.0;      // Very perpendicular
    config.accessibility_threshold = 0.5;       // High accessibility requirement
    config.support_density = 0.10;              // Lower density for cleaner removal
    config.enable_tree_supports = true;
    config.tree_branch_angle = 35.0;            // Steeper tree growth
    config.min_opening_size = 3.0;              // Larger tools can be used
    return config;
}

IntelligentSupportGenerator::Config speed_preset() {
    IntelligentSupportGenerator::Config config;
    config.overhang_threshold = 55.0;           // Less aggressive support
    config.max_contact_area = 1.0;              // Larger contact areas OK
    config.min_perpendicular_angle = 65.0;      // Less strict perpendicularity
    config.accessibility_threshold = 0.2;       // Lower accessibility requirement
    config.support_density = 0.20;              // Higher density for speed
    config.enable_tree_supports = false;        // Classic supports are faster
    config.min_opening_size = 1.5;              // Smaller openings acceptable
    return config;
}

IntelligentSupportGenerator::Config minimal_preset() {
    IntelligentSupportGenerator::Config config;
    config.overhang_threshold = 60.0;           // Only extreme overhangs
    config.max_contact_area = 2.0;              // Large contact areas OK
    config.min_perpendicular_angle = 60.0;      // Less strict
    config.accessibility_threshold = 0.1;       // Very low requirement
    config.support_density = 0.05;              // Minimal material
    config.enable_tree_supports = true;         // Trees use less material
    config.tree_branch_angle = 50.0;            // Wider branching
    config.min_opening_size = 1.0;              // Small tools OK
    return config;
}

IntelligentSupportGenerator::Config complex_geometry_preset() {
    IntelligentSupportGenerator::Config config;
    config.overhang_threshold = 40.0;           // More support for complex parts
    config.max_contact_area = 0.3;              // Small contact areas
    config.min_perpendicular_angle = 75.0;      // Good perpendicularity
    config.accessibility_threshold = 0.7;       // Very high accessibility
    config.support_density = 0.12;              // Moderate density
    config.enable_tree_supports = true;
    config.tree_branch_angle = 30.0;            // Steep branching for complex parts
    config.min_opening_size = 4.0;              // Large tools needed
    return config;
}

} // namespace presets

} // namespace support
} // namespace mako