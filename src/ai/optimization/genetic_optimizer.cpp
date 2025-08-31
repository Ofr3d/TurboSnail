#include "genetic_optimizer.hpp"
#include "../../core/utils/performance_timer.hpp"
#include "../../core/utils/math_utils.hpp"
#include <algorithm>
#include <numeric>
#include <cmath>
#include <thread>
#include <future>

namespace mako {
namespace ai {

GeneticOptimizer::OptimizationResult GeneticOptimizer::optimize_print_parameters(
    const geometry::Mesh& mesh,
    const OptimizationConfig& config) {
    
    utils::PerformanceTimer timer;
    OptimizationResult result;
    
    // Initialize random number generator
    std::mt19937 rng(std::chrono::steady_clock::now().time_since_epoch().count());
    
    // Create initial population
    auto population = initialize_population(config, rng);
    
    // Evolution loop
    std::vector<double> fitness_history;
    int generation = 0;
    
    for (generation = 0; generation < config.max_generations; ++generation) {
        // Evaluate fitness for all individuals
        evaluate_population(population, mesh, config);
        
        // Track best fitness
        auto best_individual = *std::max_element(population.begin(), population.end(),
            [](const Individual& a, const Individual& b) {
                return a.fitness_score < b.fitness_score;
            });
        fitness_history.push_back(best_individual.fitness_score);
        
        // Check convergence
        if (has_converged(fitness_history, config)) {
            result.converged = true;
            break;
        }
        
        // Selection for next generation
        auto parents = selection(population, config, rng);
        
        // Create new population through crossover and mutation
        std::vector<Individual> new_population;
        
        // Keep elite individuals
        std::sort(population.begin(), population.end(),
            [](const Individual& a, const Individual& b) {
                return a.fitness_score > b.fitness_score;
            });
        
        int elite_count = static_cast<int>(config.population_size * config.elite_ratio);
        for (int i = 0; i < elite_count; ++i) {
            new_population.push_back(population[i]);
        }
        
        // Generate offspring
        while (new_population.size() < static_cast<size_t>(config.population_size)) {
            // Select parents
            int parent1_idx = rng() % parents.size();
            int parent2_idx = rng() % parents.size();
            
            if (static_cast<double>(rng()) / rng.max() < config.crossover_rate) {
                // Crossover
                auto [child1, child2] = crossover(parents[parent1_idx], parents[parent2_idx], rng);
                
                // Mutation
                if (static_cast<double>(rng()) / rng.max() < config.mutation_rate) {
                    child1 = mutate(child1, config, rng);
                }
                if (static_cast<double>(rng()) / rng.max() < config.mutation_rate) {
                    child2 = mutate(child2, config, rng);
                }
                
                new_population.push_back(child1);
                if (new_population.size() < static_cast<size_t>(config.population_size)) {
                    new_population.push_back(child2);
                }
            } else {
                // Direct copy with mutation
                Individual child = parents[parent1_idx];
                if (static_cast<double>(rng()) / rng.max() < config.mutation_rate) {
                    child = mutate(child, config, rng);
                }
                new_population.push_back(child);
            }
        }
        
        population = std::move(new_population);
    }
    
    // Final evaluation
    evaluate_population(population, mesh, config);
    
    // Extract results
    result.generations_completed = generation;
    result.convergence_time_ms = timer.elapsed_ms();
    result.fitness_history = std::move(fitness_history);
    result.pareto_front = find_pareto_front(population);
    
    // Find specialized best solutions
    result.best_speed = *std::min_element(population.begin(), population.end(),
        [](const Individual& a, const Individual& b) {
            return a.print_time < b.print_time;
        });
    
    result.best_quality = *std::max_element(population.begin(), population.end(),
        [](const Individual& a, const Individual& b) {
            return a.surface_quality < b.surface_quality;
        });
    
    result.best_strength = *std::max_element(population.begin(), population.end(),
        [](const Individual& a, const Individual& b) {
            return a.strength_score < b.strength_score;
        });
    
    result.best_compromise = *std::max_element(population.begin(), population.end(),
        [](const Individual& a, const Individual& b) {
            return a.fitness_score < b.fitness_score;
        });
    
    // Calculate improvements vs baseline
    Individual baseline;
    baseline.rotation_x = baseline.rotation_y = baseline.rotation_z = 0.0;
    baseline.layer_height = 0.2;
    baseline.infill_density = 0.2;
    baseline.print_speed = 50.0;
    evaluate_population({baseline}, mesh, config);
    
    result.speed_improvement = ((baseline.print_time - result.best_speed.print_time) / baseline.print_time) * 100.0;
    result.quality_improvement = ((result.best_quality.surface_quality - baseline.surface_quality) / baseline.surface_quality) * 100.0;
    result.strength_improvement = ((result.best_strength.strength_score - baseline.strength_score) / baseline.strength_score) * 100.0;
    result.material_savings = ((baseline.support_volume - result.best_compromise.support_volume) / baseline.support_volume) * 100.0;
    
    return result;
}

Individual GeneticOptimizer::optimize_for_speed(
    const geometry::Mesh& mesh,
    const OptimizationConfig& config) {
    
    auto speed_config = config;
    speed_config.speed_weight = 0.8;
    speed_config.quality_weight = 0.1;
    speed_config.strength_weight = 0.05;
    speed_config.material_weight = 0.05;
    
    auto result = optimize_print_parameters(mesh, speed_config);
    return result.best_speed;
}

Individual GeneticOptimizer::optimize_for_quality(
    const geometry::Mesh& mesh,
    const OptimizationConfig& config) {
    
    auto quality_config = config;
    quality_config.speed_weight = 0.1;
    quality_config.quality_weight = 0.7;
    quality_config.strength_weight = 0.15;
    quality_config.material_weight = 0.05;
    
    auto result = optimize_print_parameters(mesh, quality_config);
    return result.best_quality;
}

Individual GeneticOptimizer::optimize_for_strength(
    const geometry::Mesh& mesh,
    const OptimizationConfig& config) {
    
    auto strength_config = config;
    strength_config.speed_weight = 0.1;
    strength_config.quality_weight = 0.15;
    strength_config.strength_weight = 0.7;
    strength_config.material_weight = 0.05;
    
    auto result = optimize_print_parameters(mesh, strength_config);
    return result.best_strength;
}

geometry::Matrix3x3 GeneticOptimizer::optimize_orientation(
    const geometry::Mesh& mesh,
    const OptimizationConfig& config) {
    
    auto result = optimize_print_parameters(mesh, config);
    const auto& best = result.best_compromise;
    
    return orientation_utils::euler_to_rotation_matrix(
        best.rotation_x, best.rotation_y, best.rotation_z);
}

std::vector<GeneticOptimizer::OptimizationResult> GeneticOptimizer::optimize_batch(
    const std::vector<geometry::Mesh>& meshes,
    const OptimizationConfig& config) {
    
    std::vector<OptimizationResult> results;
    results.reserve(meshes.size());
    
    // Parallel batch processing
    std::vector<std::future<OptimizationResult>> futures;
    
    for (const auto& mesh : meshes) {
        futures.push_back(std::async(std::launch::async, [&mesh, &config]() {
            return optimize_print_parameters(mesh, config);
        }));
    }
    
    for (auto& future : futures) {
        results.push_back(future.get());
    }
    
    return results;
}

// Private implementation methods

std::vector<Individual> GeneticOptimizer::initialize_population(
    const OptimizationConfig& config,
    std::mt19937& rng) {
    
    std::vector<Individual> population;
    population.reserve(config.population_size);
    
    std::uniform_real_distribution<double> angle_dist(-config.max_rotation_angle * M_PI / 180.0,
                                                     config.max_rotation_angle * M_PI / 180.0);
    std::uniform_real_distribution<double> layer_dist(config.min_layer_height, config.max_layer_height);
    std::uniform_real_distribution<double> infill_dist(config.min_infill, config.max_infill);
    std::uniform_real_distribution<double> speed_dist(20.0, 100.0);
    
    for (int i = 0; i < config.population_size; ++i) {
        Individual individual;
        individual.rotation_x = angle_dist(rng);
        individual.rotation_y = angle_dist(rng);
        individual.rotation_z = angle_dist(rng);
        individual.layer_height = layer_dist(rng);
        individual.infill_density = infill_dist(rng);
        individual.print_speed = speed_dist(rng);
        
        enforce_constraints(individual, config);
        population.push_back(individual);
    }
    
    return population;
}

std::vector<Individual> GeneticOptimizer::selection(
    const std::vector<Individual>& population,
    const OptimizationConfig& config,
    std::mt19937& rng) {
    
    std::vector<Individual> selected;
    selected.reserve(population.size());
    
    // Tournament selection
    std::uniform_int_distribution<int> index_dist(0, population.size() - 1);
    
    for (size_t i = 0; i < population.size(); ++i) {
        // Tournament size = 3
        int best_idx = index_dist(rng);
        double best_fitness = population[best_idx].fitness_score;
        
        for (int j = 0; j < 2; ++j) {
            int candidate_idx = index_dist(rng);
            if (population[candidate_idx].fitness_score > best_fitness) {
                best_idx = candidate_idx;
                best_fitness = population[candidate_idx].fitness_score;
            }
        }
        
        selected.push_back(population[best_idx]);
    }
    
    return selected;
}

std::pair<Individual, Individual> GeneticOptimizer::crossover(
    const Individual& parent1,
    const Individual& parent2,
    std::mt19937& rng) {
    
    std::uniform_real_distribution<double> blend_dist(0.0, 1.0);
    
    Individual child1 = parent1;
    Individual child2 = parent2;
    
    // Blend crossover for continuous variables
    double alpha = blend_dist(rng);
    
    child1.rotation_x = alpha * parent1.rotation_x + (1.0 - alpha) * parent2.rotation_x;
    child1.rotation_y = alpha * parent1.rotation_y + (1.0 - alpha) * parent2.rotation_y;
    child1.rotation_z = alpha * parent1.rotation_z + (1.0 - alpha) * parent2.rotation_z;
    child1.layer_height = alpha * parent1.layer_height + (1.0 - alpha) * parent2.layer_height;
    child1.infill_density = alpha * parent1.infill_density + (1.0 - alpha) * parent2.infill_density;
    child1.print_speed = alpha * parent1.print_speed + (1.0 - alpha) * parent2.print_speed;
    
    child2.rotation_x = (1.0 - alpha) * parent1.rotation_x + alpha * parent2.rotation_x;
    child2.rotation_y = (1.0 - alpha) * parent1.rotation_y + alpha * parent2.rotation_y;
    child2.rotation_z = (1.0 - alpha) * parent1.rotation_z + alpha * parent2.rotation_z;
    child2.layer_height = (1.0 - alpha) * parent1.layer_height + alpha * parent2.layer_height;
    child2.infill_density = (1.0 - alpha) * parent1.infill_density + alpha * parent2.infill_density;
    child2.print_speed = (1.0 - alpha) * parent1.print_speed + alpha * parent2.print_speed;
    
    return {child1, child2};
}

Individual GeneticOptimizer::mutate(
    const Individual& individual,
    const OptimizationConfig& config,
    std::mt19937& rng) {
    
    Individual mutated = individual;
    
    std::normal_distribution<double> angle_mutation(0.0, 0.1);  // Small angle changes
    std::normal_distribution<double> param_mutation(0.0, 0.05); // 5% parameter changes
    
    mutated.rotation_x += angle_mutation(rng);
    mutated.rotation_y += angle_mutation(rng);
    mutated.rotation_z += angle_mutation(rng);
    mutated.layer_height += mutated.layer_height * param_mutation(rng);
    mutated.infill_density += mutated.infill_density * param_mutation(rng);
    mutated.print_speed += mutated.print_speed * param_mutation(rng);
    
    enforce_constraints(mutated, config);
    return mutated;
}

void GeneticOptimizer::evaluate_population(
    std::vector<Individual>& population,
    const geometry::Mesh& mesh,
    const OptimizationConfig& config) {
    
    // Parallel evaluation for performance
    const int num_threads = std::thread::hardware_concurrency();
    std::vector<std::future<void>> futures;
    
    size_t chunk_size = population.size() / num_threads;
    
    for (int t = 0; t < num_threads; ++t) {
        size_t start = t * chunk_size;
        size_t end = (t == num_threads - 1) ? population.size() : start + chunk_size;
        
        futures.push_back(std::async(std::launch::async, [&, start, end]() {
            for (size_t i = start; i < end; ++i) {
                auto& individual = population[i];
                
                // Evaluate individual fitness components
                individual.print_time = evaluate_print_speed(individual, mesh);
                individual.surface_quality = evaluate_surface_quality(individual, mesh);
                individual.strength_score = evaluate_structural_strength(individual, mesh);
                individual.support_volume = evaluate_material_usage(individual, mesh);
                
                // Calculate multi-objective fitness
                individual.fitness_score = calculate_multi_objective_fitness(individual, config);
            }
        }));
    }
    
    // Wait for all threads to complete
    for (auto& future : futures) {
        future.wait();
    }
}

double GeneticOptimizer::calculate_multi_objective_fitness(
    const Individual& individual,
    const OptimizationConfig& config) {
    
    // Normalize each objective to 0-100 range
    double speed_score = std::max(0.0, 100.0 - individual.print_time / 2.0); // Assume max 200 min
    double quality_score = individual.surface_quality;
    double strength_score = individual.strength_score;
    double material_score = std::max(0.0, 100.0 - individual.support_volume); // Less support = better
    
    // Apply penalties for constraint violations
    double penalty = individual.penalty_score;
    
    double weighted_fitness = 
        config.speed_weight * speed_score +
        config.quality_weight * quality_score +
        config.strength_weight * strength_score +
        config.material_weight * material_score - penalty;
    
    return std::max(0.0, weighted_fitness);
}

std::vector<Individual> GeneticOptimizer::find_pareto_front(
    const std::vector<Individual>& population) {
    
    std::vector<Individual> pareto_front;
    
    for (const auto& candidate : population) {
        bool is_dominated = false;
        
        for (const auto& other : population) {
            if (dominates(other, candidate)) {
                is_dominated = true;
                break;
            }
        }
        
        if (!is_dominated) {
            pareto_front.push_back(candidate);
        }
    }
    
    return pareto_front;
}

bool GeneticOptimizer::dominates(const Individual& a, const Individual& b) {
    // A dominates B if A is better or equal in all objectives and strictly better in at least one
    bool better_or_equal_in_all = 
        (a.print_time <= b.print_time) &&           // Less print time is better
        (a.surface_quality >= b.surface_quality) && // Higher quality is better
        (a.strength_score >= b.strength_score) &&   // Higher strength is better
        (a.support_volume <= b.support_volume);     // Less support is better
    
    bool strictly_better_in_one =
        (a.print_time < b.print_time) ||
        (a.surface_quality > b.surface_quality) ||
        (a.strength_score > b.strength_score) ||
        (a.support_volume < b.support_volume);
    
    return better_or_equal_in_all && strictly_better_in_one;
}

void GeneticOptimizer::enforce_constraints(
    Individual& individual,
    const OptimizationConfig& config) {
    
    double max_angle = config.max_rotation_angle * M_PI / 180.0;
    
    // Clamp rotation angles
    individual.rotation_x = std::clamp(individual.rotation_x, -max_angle, max_angle);
    individual.rotation_y = std::clamp(individual.rotation_y, -max_angle, max_angle);
    individual.rotation_z = std::clamp(individual.rotation_z, -max_angle, max_angle);
    
    // Clamp print parameters
    individual.layer_height = std::clamp(individual.layer_height, config.min_layer_height, config.max_layer_height);
    individual.infill_density = std::clamp(individual.infill_density, config.min_infill, config.max_infill);
    individual.print_speed = std::clamp(individual.print_speed, 10.0, 200.0);
    
    // Reset fitness and penalties
    individual.fitness_score = 0.0;
    individual.penalty_score = 0.0;
    individual.is_feasible = true;
}

double GeneticOptimizer::evaluate_print_speed(
    const Individual& individual,
    const geometry::Mesh& mesh) {
    
    // Simplified print time estimation
    auto bbox = calculate_bounding_box(mesh);
    double volume = bbox.x * bbox.y * bbox.z * individual.infill_density;
    
    // Estimate based on layer height, speed, and volume
    double layers = bbox.z / individual.layer_height;
    double perimeter_length = 2.0 * (bbox.x + bbox.y) * layers;
    double infill_length = volume * 10.0; // Rough estimate
    
    double total_extrusion_time = (perimeter_length + infill_length) / individual.print_speed;
    double travel_time = layers * 2.0; // Travel between layers
    
    return total_extrusion_time + travel_time; // Minutes
}

double GeneticOptimizer::evaluate_surface_quality(
    const Individual& individual,
    const geometry::Mesh& mesh) {
    
    // Apply orientation and analyze surface angles
    auto oriented_mesh = apply_orientation(mesh, individual);
    double overhang_area = calculate_overhang_area(oriented_mesh);
    
    // Better surface quality = less overhangs + finer layer height
    double layer_quality = 100.0 * (0.4 - individual.layer_height) / 0.3; // Finer layers = better
    double overhang_penalty = overhang_area * 10.0; // Penalty for overhangs
    
    return std::max(0.0, layer_quality - overhang_penalty);
}

double GeneticOptimizer::evaluate_structural_strength(
    const Individual& individual,
    const geometry::Mesh& mesh) {
    
    auto oriented_mesh = apply_orientation(mesh, individual);
    
    // Strength factors: infill density, layer adhesion orientation, support effectiveness
    double infill_strength = individual.infill_density * 60.0; // Max 48 points from infill
    double layer_adhesion = 40.0; // Base layer adhesion strength
    
    // Penalize orientations that create weak layer interfaces
    // This would require more sophisticated stress analysis in a real implementation
    auto bbox = calculate_bounding_box(oriented_mesh);
    double aspect_ratio = std::max(bbox.x, bbox.y) / bbox.z;
    if (aspect_ratio > 3.0) {
        layer_adhesion *= 0.8; // Penalty for tall thin prints
    }
    
    return std::min(100.0, infill_strength + layer_adhesion);
}

double GeneticOptimizer::evaluate_material_usage(
    const Individual& individual,
    const geometry::Mesh& mesh) {
    
    auto oriented_mesh = apply_orientation(mesh, individual);
    return calculate_overhang_area(oriented_mesh) * 0.5; // Rough support volume estimate
}

geometry::Mesh GeneticOptimizer::apply_orientation(
    const geometry::Mesh& mesh,
    const Individual& individual) {
    
    // Create rotation matrix
    auto rotation_matrix = orientation_utils::euler_to_rotation_matrix(
        individual.rotation_x, individual.rotation_y, individual.rotation_z);
    
    // Apply rotation to all vertices
    geometry::Mesh oriented_mesh = mesh;
    for (auto& triangle : oriented_mesh.triangles) {
        triangle.v1 = orientation_utils::apply_rotation({triangle.v1.x, triangle.v1.y, triangle.v1.z}, rotation_matrix);
        triangle.v2 = orientation_utils::apply_rotation({triangle.v2.x, triangle.v2.y, triangle.v2.z}, rotation_matrix);
        triangle.v3 = orientation_utils::apply_rotation({triangle.v3.x, triangle.v3.y, triangle.v3.z}, rotation_matrix);
    }
    
    return oriented_mesh;
}

double GeneticOptimizer::calculate_overhang_area(
    const geometry::Mesh& oriented_mesh,
    double overhang_angle) {
    
    double total_overhang_area = 0.0;
    double cos_threshold = std::cos(overhang_angle * M_PI / 180.0);
    
    for (const auto& triangle : oriented_mesh.triangles) {
        // Calculate triangle normal (simplified)
        geometry::Vector3D v1 = {triangle.v2.x - triangle.v1.x, triangle.v2.y - triangle.v1.y, triangle.v2.z - triangle.v1.z};
        geometry::Vector3D v2 = {triangle.v3.x - triangle.v1.x, triangle.v3.y - triangle.v1.y, triangle.v3.z - triangle.v1.z};
        
        // Cross product for normal
        geometry::Vector3D normal = {
            v1.y * v2.z - v1.z * v2.y,
            v1.z * v2.x - v1.x * v2.z,
            v1.x * v2.y - v1.y * v2.x
        };
        
        // Normalize
        double length = std::sqrt(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
        if (length > 0) {
            normal.x /= length;
            normal.y /= length;
            normal.z /= length;
        }
        
        // Check if triangle faces downward (overhang)
        if (normal.z < cos_threshold) {
            // Calculate triangle area
            double area = 0.5 * length;
            total_overhang_area += area;
        }
    }
    
    return total_overhang_area;
}

geometry::Point3D GeneticOptimizer::calculate_bounding_box(const geometry::Mesh& mesh) {
    if (mesh.triangles.empty()) return {0, 0, 0};
    
    double min_x = mesh.triangles[0].v1.x, max_x = mesh.triangles[0].v1.x;
    double min_y = mesh.triangles[0].v1.y, max_y = mesh.triangles[0].v1.y;
    double min_z = mesh.triangles[0].v1.z, max_z = mesh.triangles[0].v1.z;
    
    for (const auto& triangle : mesh.triangles) {
        for (const auto& vertex : {triangle.v1, triangle.v2, triangle.v3}) {
            min_x = std::min(min_x, vertex.x); max_x = std::max(max_x, vertex.x);
            min_y = std::min(min_y, vertex.y); max_y = std::max(max_y, vertex.y);
            min_z = std::min(min_z, vertex.z); max_z = std::max(max_z, vertex.z);
        }
    }
    
    return {max_x - min_x, max_y - min_y, max_z - min_z};
}

bool GeneticOptimizer::has_converged(
    const std::vector<double>& fitness_history,
    const OptimizationConfig& config) {
    
    if (fitness_history.size() < static_cast<size_t>(config.stagnation_generations)) {
        return false;
    }
    
    // Check if fitness hasn't improved significantly in recent generations
    double recent_best = *std::max_element(
        fitness_history.end() - config.stagnation_generations, fitness_history.end());
    double old_best = fitness_history[fitness_history.size() - config.stagnation_generations - 1];
    
    return std::abs(recent_best - old_best) < config.fitness_tolerance;
}

// Orientation utility functions
namespace orientation_utils {
    geometry::Matrix3x3 euler_to_rotation_matrix(double rx, double ry, double rz) {
        double cx = std::cos(rx), sx = std::sin(rx);
        double cy = std::cos(ry), sy = std::sin(ry);
        double cz = std::cos(rz), sz = std::sin(rz);
        
        geometry::Matrix3x3 matrix;
        matrix.m[0][0] = cy * cz;
        matrix.m[0][1] = -cy * sz;
        matrix.m[0][2] = sy;
        matrix.m[1][0] = sx * sy * cz + cx * sz;
        matrix.m[1][1] = -sx * sy * sz + cx * cz;
        matrix.m[1][2] = -sx * cy;
        matrix.m[2][0] = -cx * sy * cz + sx * sz;
        matrix.m[2][1] = cx * sy * sz + sx * cz;
        matrix.m[2][2] = cx * cy;
        
        return matrix;
    }
    
    geometry::Vector3D apply_rotation(const geometry::Vector3D& vector, const geometry::Matrix3x3& rotation) {
        return {
            rotation.m[0][0] * vector.x + rotation.m[0][1] * vector.y + rotation.m[0][2] * vector.z,
            rotation.m[1][0] * vector.x + rotation.m[1][1] * vector.y + rotation.m[1][2] * vector.z,
            rotation.m[2][0] * vector.x + rotation.m[2][1] * vector.y + rotation.m[2][2] * vector.z
        };
    }
}

} // namespace ai
} // namespace mako