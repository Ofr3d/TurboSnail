/**
 * @file tsinghua_pathfinding.cpp
 * @brief Implementation of Tsinghua University Advanced Pathfinding Algorithm
 */

#include "tsinghua_pathfinding.hpp"
#include <algorithm>
#include <limits>
#include <queue>
#include <unordered_set>
#include <chrono>

namespace turbo_snail {
namespace pathfinding {

TsinghuaPathfinder::TsinghuaPathfinder() {
    // Initialize with default state
    grid_width_ = 0;
    grid_height_ = 0;
    grid_cell_size_ = 1.0;
    last_optimization_time_ = 0.0;
    segments_processed_ = 0;
    complexity_achieved_ = 0.0;
}

TsinghuaPathfinder::~TsinghuaPathfinder() {
    // Cleanup handled by smart pointers and containers
}

OptimizedPath TsinghuaPathfinder::optimize_path(const std::vector<geometry::LineSegment2D>& segments,
                                               const PathfindingParameters& params) {
    auto start_time = std::chrono::high_resolution_clock::now();
    
    // Clear previous state
    nodes_.clear();
    edges_.clear();
    adjacency_list_.clear();
    spatial_grid_.clear();
    
    segments_processed_ = static_cast<int>(segments.size());
    
    if (progress_callback_) {
        progress_callback_(0.0);
    }
    
    // Phase 1: Build pathfinding graph
    build_pathfinding_graph(segments);
    
    if (progress_callback_) {
        progress_callback_(0.2);
    }
    
    // Phase 2: Build spatial partitioning
    build_spatial_grid(params);
    
    if (progress_callback_) {
        progress_callback_(0.4);
    }
    
    // Phase 3: Find optimal path
    OptimizedPath result = find_optimal_path(params);
    
    if (progress_callback_) {
        progress_callback_(0.8);
    }
    
    // Calculate performance metrics
    auto end_time = std::chrono::high_resolution_clock::now();
    last_optimization_time_ = std::chrono::duration<double>(end_time - start_time).count();
    
    result.optimization_improvement = calculate_improvement(result, segments);
    
    if (progress_callback_) {
        progress_callback_(1.0);
    }
    
    return result;
}

slicing::SliceLayer TsinghuaPathfinder::optimize_layer(const slicing::SliceLayer& layer,
                                                      const PathfindingParameters& params) {
    slicing::SliceLayer optimized_layer = layer;
    
    // Extract line segments from layer
    std::vector<geometry::LineSegment2D> all_segments;
    
    // Add perimeter segments
    for (const auto& perimeter : layer.perimeters) {
        for (size_t i = 0; i < perimeter.size(); ++i) {
            size_t next = (i + 1) % perimeter.size();
            all_segments.emplace_back(perimeter[i], perimeter[next]);
        }
    }
    
    // Add infill segments
    all_segments.insert(all_segments.end(), layer.infill.begin(), layer.infill.end());
    
    // Optimize path
    OptimizedPath optimized = optimize_path(all_segments, params);
    
    // Rebuild layer with optimized ordering
    optimized_layer.infill.clear();
    for (int seg_id : optimized.segment_order) {
        if (seg_id < static_cast<int>(all_segments.size())) {
            optimized_layer.infill.push_back(all_segments[seg_id]);
        }
    }
    
    return optimized_layer;
}

void TsinghuaPathfinder::set_progress_callback(std::function<void(double)> callback) {
    progress_callback_ = callback;
}

void TsinghuaPathfinder::build_pathfinding_graph(const std::vector<geometry::LineSegment2D>& segments) {
    // Create nodes for each segment (start and end points)
    for (size_t i = 0; i < segments.size(); ++i) {
        add_segment_nodes(segments[i], static_cast<int>(i));
    }
    
    // Connect nearby nodes with edges
    PathfindingParameters default_params;
    connect_nearby_nodes(default_params);
}

void TsinghuaPathfinder::add_segment_nodes(const geometry::LineSegment2D& segment, int segment_id) {
    // Add start node
    nodes_.emplace_back(segment.start, segment_id, true);
    
    // Add end node  
    nodes_.emplace_back(segment.end, segment_id, false);
    
    // Initialize adjacency list entries
    int start_node_id = static_cast<int>(nodes_.size()) - 2;
    int end_node_id = static_cast<int>(nodes_.size()) - 1;
    
    adjacency_list_[start_node_id] = std::vector<int>();
    adjacency_list_[end_node_id] = std::vector<int>();
}

void TsinghuaPathfinder::connect_nearby_nodes(const PathfindingParameters& params) {
    const double connection_threshold = 2.0; // mm
    
    // Connect nodes that are close to each other
    for (size_t i = 0; i < nodes_.size(); ++i) {
        for (size_t j = i + 1; j < nodes_.size(); ++j) {
            // Don't connect nodes from the same segment
            if (nodes_[i].segment_id == nodes_[j].segment_id) {
                continue;
            }
            
            double distance = nodes_[i].position.distance_to(nodes_[j].position);
            
            if (distance <= connection_threshold) {
                // Create edge between nodes
                PathEdge edge;
                edge.from_node = static_cast<int>(i);
                edge.to_node = static_cast<int>(j);
                edge.travel_cost = calculate_travel_cost(nodes_[i].position, nodes_[j].position, params);
                edge.is_continuous = (distance < 0.1); // Very close = continuous
                
                if (!edge.is_continuous) {
                    edge.retraction_cost = params.retraction_time;
                }
                
                edges_.push_back(edge);
                
                // Add to adjacency list
                adjacency_list_[i].push_back(static_cast<int>(j));
                adjacency_list_[j].push_back(static_cast<int>(i));
            }
        }
    }
}

void TsinghuaPathfinder::build_spatial_grid(const PathfindingParameters& params) {
    if (nodes_.empty()) {
        return;
    }
    
    // Calculate bounding box of all nodes
    geometry::Point2D min_point = nodes_[0].position;
    geometry::Point2D max_point = nodes_[0].position;
    
    for (const auto& node : nodes_) {
        min_point.x = std::min(min_point.x, node.position.x);
        min_point.y = std::min(min_point.y, node.position.y);
        max_point.x = std::max(max_point.x, node.position.x);
        max_point.y = std::max(max_point.y, node.position.y);
    }
    
    // Setup grid parameters
    grid_origin_ = min_point;
    grid_cell_size_ = (max_point.x - min_point.x) / params.grid_resolution;
    grid_width_ = params.grid_resolution;
    grid_height_ = static_cast<int>((max_point.y - min_point.y) / grid_cell_size_) + 1;
    
    // Initialize grid
    spatial_grid_.clear();
    spatial_grid_.resize(grid_width_);
    for (auto& column : spatial_grid_) {
        column.resize(grid_height_);
    }
    
    // Place nodes in grid cells
    for (size_t i = 0; i < nodes_.size(); ++i) {
        update_spatial_index(static_cast<int>(i), nodes_[i].position);
    }
}

std::vector<int> TsinghuaPathfinder::get_nodes_in_region(const geometry::Point2D& center, double radius) {
    std::vector<int> result;
    
    // Calculate grid cell range
    int min_x = std::max(0, static_cast<int>((center.x - radius - grid_origin_.x) / grid_cell_size_));
    int max_x = std::min(grid_width_ - 1, static_cast<int>((center.x + radius - grid_origin_.x) / grid_cell_size_));
    int min_y = std::max(0, static_cast<int>((center.y - radius - grid_origin_.y) / grid_cell_size_));
    int max_y = std::min(grid_height_ - 1, static_cast<int>((center.y + radius - grid_origin_.y) / grid_cell_size_));
    
    // Collect nodes from grid cells
    for (int x = min_x; x <= max_x; ++x) {
        for (int y = min_y; y <= max_y; ++y) {
            for (int node_id : spatial_grid_[x][y]) {
                if (nodes_[node_id].position.distance_to(center) <= radius) {
                    result.push_back(node_id);
                }
            }
        }
    }
    
    return result;
}

void TsinghuaPathfinder::update_spatial_index(int node_id, const geometry::Point2D& position) {
    int grid_x = static_cast<int>((position.x - grid_origin_.x) / grid_cell_size_);
    int grid_y = static_cast<int>((position.y - grid_origin_.y) / grid_cell_size_);
    
    // Clamp to grid bounds
    grid_x = std::max(0, std::min(grid_width_ - 1, grid_x));
    grid_y = std::max(0, std::min(grid_height_ - 1, grid_y));
    
    spatial_grid_[grid_x][grid_y].push_back(node_id);
}

OptimizedPath TsinghuaPathfinder::find_optimal_path(const PathfindingParameters& params) {
    OptimizedPath result;
    
    if (nodes_.empty()) {
        return result;
    }
    
    // Start with beam search for initial path
    std::vector<int> initial_path = apply_beam_search(params);
    
    // Apply local optimizations
    apply_local_optimizations(initial_path, params);
    
    // Convert node path to segment path
    std::unordered_set<int> processed_segments;
    
    for (int node_id : initial_path) {
        if (node_id >= 0 && node_id < static_cast<int>(nodes_.size())) {
            int seg_id = nodes_[node_id].segment_id;
            
            if (processed_segments.find(seg_id) == processed_segments.end()) {
                result.segment_order.push_back(seg_id);
                result.segment_directions.push_back(nodes_[node_id].is_start);
                processed_segments.insert(seg_id);
            }
        }
    }
    
    // Calculate statistics
    double total_distance = 0.0;
    int retractions = 0;
    
    for (size_t i = 1; i < result.segment_order.size(); ++i) {
        // Calculate travel move distance (simplified)
        total_distance += 1.0; // Placeholder calculation
        
        // Count retractions (when segments are not continuous)
        retractions++;
    }
    
    result.total_travel_distance = total_distance;
    result.total_travel_time = total_distance / params.travel_speed;
    result.retraction_count = retractions;
    result.continuous_segments = static_cast<int>(result.segment_order.size()) - retractions;
    
    return result;
}

std::vector<int> TsinghuaPathfinder::apply_beam_search(const PathfindingParameters& params) {
    std::vector<int> path;
    
    if (nodes_.empty()) {
        return path;
    }
    
    // Simple greedy approach as beam search placeholder
    std::unordered_set<int> visited;
    int current_node = 0;
    path.push_back(current_node);
    visited.insert(current_node);
    
    while (visited.size() < nodes_.size()) {
        int best_next = -1;
        double best_cost = std::numeric_limits<double>::max();
        
        // Find nearest unvisited node
        for (int neighbor : adjacency_list_[current_node]) {
            if (visited.find(neighbor) == visited.end()) {
                double cost = calculate_travel_cost(nodes_[current_node].position, 
                                                   nodes_[neighbor].position, params);
                if (cost < best_cost) {
                    best_cost = cost;
                    best_next = neighbor;
                }
            }
        }
        
        // If no connected neighbor found, find nearest unvisited node globally
        if (best_next == -1) {
            for (size_t i = 0; i < nodes_.size(); ++i) {
                if (visited.find(static_cast<int>(i)) == visited.end()) {
                    double cost = calculate_travel_cost(nodes_[current_node].position, 
                                                       nodes_[i].position, params);
                    if (cost < best_cost) {
                        best_cost = cost;
                        best_next = static_cast<int>(i);
                    }
                }
            }
        }
        
        if (best_next != -1) {
            path.push_back(best_next);
            visited.insert(best_next);
            current_node = best_next;
        } else {
            break; // No more nodes to visit
        }
    }
    
    return path;
}

void TsinghuaPathfinder::apply_local_optimizations(std::vector<int>& path, 
                                                   const PathfindingParameters& params) {
    // 2-opt local optimization
    bool improved = true;
    
    while (improved) {
        improved = false;
        
        for (size_t i = 1; i < path.size() - 2; ++i) {
            for (size_t j = i + 1; j < path.size() - 1; ++j) {
                // Calculate current cost
                double current_cost = 
                    calculate_travel_cost(nodes_[path[i-1]].position, nodes_[path[i]].position, params) +
                    calculate_travel_cost(nodes_[path[j]].position, nodes_[path[j+1]].position, params);
                
                // Calculate cost after swap
                double new_cost = 
                    calculate_travel_cost(nodes_[path[i-1]].position, nodes_[path[j]].position, params) +
                    calculate_travel_cost(nodes_[path[i]].position, nodes_[path[j+1]].position, params);
                
                if (new_cost < current_cost) {
                    // Reverse the segment between i and j
                    std::reverse(path.begin() + i, path.begin() + j + 1);
                    improved = true;
                }
            }
        }
    }
}

double TsinghuaPathfinder::calculate_travel_cost(const geometry::Point2D& from, 
                                                const geometry::Point2D& to,
                                                const PathfindingParameters& params) {
    double distance = from.distance_to(to);
    double travel_time = distance / params.travel_speed;
    
    // Add locality weight for nearby movements
    double locality_bonus = 1.0 / (1.0 + distance * params.locality_weight);
    
    return travel_time * (2.0 - locality_bonus);
}

bool TsinghuaPathfinder::segments_are_continuous(const geometry::LineSegment2D& seg1, 
                                                const geometry::LineSegment2D& seg2, 
                                                double tolerance) {
    // Check if end of seg1 is close to start of seg2
    return seg1.end.distance_to(seg2.start) <= tolerance ||
           seg1.end.distance_to(seg2.end) <= tolerance ||
           seg1.start.distance_to(seg2.start) <= tolerance ||
           seg1.start.distance_to(seg2.end) <= tolerance;
}

double TsinghuaPathfinder::calculate_improvement(const OptimizedPath& optimized_path,
                                               const std::vector<geometry::LineSegment2D>& original_segments) {
    if (original_segments.empty()) {
        return 0.0;
    }
    
    // Calculate naive path cost (sequential order)
    double naive_cost = 0.0;
    PathfindingParameters default_params;
    
    for (size_t i = 1; i < original_segments.size(); ++i) {
        naive_cost += calculate_travel_cost(original_segments[i-1].end, 
                                           original_segments[i].start, 
                                           default_params);
    }
    
    // Improvement percentage
    if (naive_cost > 0.0 && optimized_path.total_travel_time < naive_cost) {
        return ((naive_cost - optimized_path.total_travel_time) / naive_cost) * 100.0;
    }
    
    return 0.0;
}

// Helper function implementation
slicing::SliceLayer apply_tsinghua_optimization(const slicing::SliceLayer& layer,
                                              const PathfindingParameters& params) {
    TsinghuaPathfinder pathfinder;
    return pathfinder.optimize_layer(layer, params);
}

} // namespace pathfinding
} // namespace turbo_snail