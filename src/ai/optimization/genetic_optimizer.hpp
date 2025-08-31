#pragma once

#include "../../core/geometry/geometry_types.hpp"
#include <vector>
#include <random>
#include <functional>

namespace mako {
namespace ai {

// Individual in genetic algorithm population
struct Individual {
    // Orientation parameters (Euler angles in radians)
    double rotation_x = 0.0;
    double rotation_y = 0.0; 
    double rotation_z = 0.0;
    
    // Print parameters
    double layer_height = 0.2;
    double infill_density = 0.2;
    double print_speed = 50.0;
    
    // Fitness metrics
    double fitness_score = 0.0;
    double support_volume = 0.0;        // mm³ of support material
    double print_time = 0.0;            // estimated minutes
    double strength_score = 0.0;        // 0-100 structural strength
    double surface_quality = 0.0;       // 0-100 surface finish quality
    
    // Constraint violations
    bool is_feasible = true;
    double penalty_score = 0.0;
};

// Fitness function interface
using FitnessFunction = std::function<double(const Individual&, const geometry::Mesh&)>;

// Multi-objective genetic algorithm for 3D print optimization
class GeneticOptimizer {
public:
    // Optimization configuration
    struct OptimizationConfig {
        // Population parameters
        int population_size = 100;
        int max_generations = 50;
        double mutation_rate = 0.1;
        double crossover_rate = 0.8;
        double elite_ratio = 0.1;           // Top % to keep each generation
        
        // Multi-objective weights (must sum to 1.0)
        double speed_weight = 0.3;          // Minimize print time
        double quality_weight = 0.3;        // Maximize surface quality
        double strength_weight = 0.2;       // Maximize structural strength
        double material_weight = 0.2;       // Minimize support material
        
        // Search constraints
        double max_rotation_angle = 45.0;   // degrees
        double min_layer_height = 0.1;      // mm
        double max_layer_height = 0.4;      // mm
        double min_infill = 0.05;           // 5%
        double max_infill = 0.8;            // 80%
        
        // Convergence criteria
        double fitness_tolerance = 1e-6;
        int stagnation_generations = 10;
        
        // Printer-specific constraints
        geometry::Point3D bed_size = {200.0, 200.0, 200.0}; // mm
        bool is_bed_slinger = true;         // Y-axis limitations
        double nozzle_diameter = 0.4;       // mm
    };
    
    // Optimization result with Pareto front
    struct OptimizationResult {
        std::vector<Individual> pareto_front;  // Non-dominated solutions
        Individual best_speed;                 // Fastest print
        Individual best_quality;               // Best surface finish
        Individual best_strength;              // Strongest print
        Individual best_compromise;            // Best overall balance
        
        // Evolution statistics
        int generations_completed = 0;
        double convergence_time_ms = 0.0;
        bool converged = false;
        std::vector<double> fitness_history;
        
        // Performance improvements vs default orientation
        double speed_improvement = 0.0;       // % faster
        double quality_improvement = 0.0;     // % better surface
        double strength_improvement = 0.0;    // % stronger
        double material_savings = 0.0;        // % less support material
    };
    
    // Main optimization entry point
    static OptimizationResult optimize_print_parameters(
        const geometry::Mesh& mesh,
        const OptimizationConfig& config = OptimizationConfig{});
    
    // Specialized optimization modes
    static Individual optimize_for_speed(
        const geometry::Mesh& mesh,
        const OptimizationConfig& config);
    
    static Individual optimize_for_quality(
        const geometry::Mesh& mesh,
        const OptimizationConfig& config);
    
    static Individual optimize_for_strength(
        const geometry::Mesh& mesh,
        const OptimizationConfig& config);
    
    // Custom fitness function optimization
    static OptimizationResult optimize_with_custom_fitness(
        const geometry::Mesh& mesh,
        FitnessFunction fitness_fn,
        const OptimizationConfig& config);
    
    // Orientation-specific optimization (most common use case)
    static geometry::Matrix3x3 optimize_orientation(
        const geometry::Mesh& mesh,
        const OptimizationConfig& config = OptimizationConfig{});
    
    // Multi-mesh batch optimization
    static std::vector<OptimizationResult> optimize_batch(
        const std::vector<geometry::Mesh>& meshes,
        const OptimizationConfig& config);
    
    // Performance prediction without full optimization
    static double predict_fitness(
        const Individual& individual,
        const geometry::Mesh& mesh);
    
    static double estimate_support_volume(
        const geometry::Mesh& mesh,
        const geometry::Matrix3x3& orientation);
    
    static double estimate_print_time(
        const geometry::Mesh& mesh,
        const Individual& parameters);
    
private:
    // Genetic algorithm core operations
    static std::vector<Individual> initialize_population(
        const OptimizationConfig& config,
        std::mt19937& rng);
    
    static std::vector<Individual> selection(
        const std::vector<Individual>& population,
        const OptimizationConfig& config,
        std::mt19937& rng);
    
    static std::pair<Individual, Individual> crossover(
        const Individual& parent1,
        const Individual& parent2,
        std::mt19937& rng);
    
    static Individual mutate(
        const Individual& individual,
        const OptimizationConfig& config,
        std::mt19937& rng);
    
    // Fitness evaluation and ranking
    static void evaluate_population(
        std::vector<Individual>& population,
        const geometry::Mesh& mesh,
        const OptimizationConfig& config);
    
    static double calculate_multi_objective_fitness(
        const Individual& individual,
        const OptimizationConfig& config);
    
    static std::vector<Individual> find_pareto_front(
        const std::vector<Individual>& population);
    
    static bool dominates(const Individual& a, const Individual& b);
    
    // Constraint handling
    static void enforce_constraints(
        Individual& individual,
        const OptimizationConfig& config);
    
    static bool is_orientation_feasible(
        const geometry::Mesh& mesh,
        const Individual& individual,
        const OptimizationConfig& config);
    
    // Specialized fitness functions
    static double evaluate_print_speed(
        const Individual& individual,
        const geometry::Mesh& mesh);
    
    static double evaluate_surface_quality(
        const Individual& individual,
        const geometry::Mesh& mesh);
    
    static double evaluate_structural_strength(
        const Individual& individual,
        const geometry::Mesh& mesh);
    
    static double evaluate_material_usage(
        const Individual& individual,
        const geometry::Mesh& mesh);
    
    // Geometry analysis helpers
    static geometry::Mesh apply_orientation(
        const geometry::Mesh& mesh,
        const Individual& individual);
    
    static double calculate_overhang_area(
        const geometry::Mesh& oriented_mesh,
        double overhang_angle = 45.0);
    
    static geometry::Point3D calculate_bounding_box(
        const geometry::Mesh& mesh);
    
    static double calculate_volume_ratio(
        const geometry::Mesh& mesh,
        const geometry::Point3D& bed_size);
    
    // Convergence detection
    static bool has_converged(
        const std::vector<double>& fitness_history,
        const OptimizationConfig& config);
    
    static double calculate_population_diversity(
        const std::vector<Individual>& population);
    
    // Performance optimization
    static void parallel_evaluation(
        std::vector<Individual>& population,
        const geometry::Mesh& mesh,
        const OptimizationConfig& config);
};

// Utility functions for orientation representation
namespace orientation_utils {
    geometry::Matrix3x3 euler_to_rotation_matrix(double rx, double ry, double rz);
    std::tuple<double, double, double> rotation_matrix_to_euler(const geometry::Matrix3x3& matrix);
    geometry::Vector3D apply_rotation(const geometry::Vector3D& vector, const geometry::Matrix3x3& rotation);
    double angle_between_vectors(const geometry::Vector3D& a, const geometry::Vector3D& b);
}

} // namespace ai
} // namespace mako