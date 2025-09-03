#pragma once
#include <vector>
#include <complex>
#include <memory>
#include <future>
#include <string>
#include <unordered_map>

// Forward declarations for CUDA/OpenCL when available
#ifdef MAKO_ENABLE_CUDA
#include <cuda_runtime.h>
#include <cublas_v2.h>
#include <curand.h>
#endif

#ifdef MAKO_ENABLE_OPENCL  
#include <CL/opencl.hpp>
#endif

namespace mako::core::performance {

// GPU-accelerated quantum algorithm simulation for 3D printing optimization
class GPUQuantumAccelerator {
public:
    enum class Backend {
        AUTO_DETECT,
        CUDA,
        OPENCL,
        CPU_FALLBACK
    };
    
    enum class QuantumAlgorithm {
        QAOA,           // Quantum Approximate Optimization Algorithm
        VQE,            // Variational Quantum Eigensolver  
        QUANTUM_ANNEALING,
        GROVER_SEARCH,
        QUANTUM_WALK
    };
    
    struct QubitState {
        std::complex<float> amplitude_0;
        std::complex<float> amplitude_1;
        float entanglement_strength = 0.0f;
    };
    
    struct QuantumCircuit {
        int num_qubits;
        std::vector<std::vector<std::complex<float>>> gates;
        std::vector<int> measurement_qubits;
        int circuit_depth;
        double fidelity = 1.0;
    };
    
    struct TSPQuantumConfig {
        int num_cities;
        std::vector<std::vector<float>> distance_matrix;
        int qaoa_layers = 3;
        double mixer_parameter = 0.5;
        double cost_parameter = 0.3;
        int max_iterations = 1000;
        double convergence_threshold = 1e-6;
    };
    
    struct QuantumOptimizationResult {
        std::vector<int> optimal_path;
        double path_cost = 0.0;
        double success_probability = 0.0;
        int iterations_completed = 0;
        double execution_time_ms = 0.0;
        std::string algorithm_used;
        bool converged = false;
    };
    
    struct GPUCapabilities {
        Backend available_backend;
        std::string device_name;
        size_t global_memory_mb;
        int compute_units;
        int max_work_group_size;
        bool supports_double_precision;
        bool supports_complex_numbers;
        int cuda_compute_capability_major = 0;
        int cuda_compute_capability_minor = 0;
    };

public:
    explicit GPUQuantumAccelerator(Backend preferred_backend = Backend::AUTO_DETECT);
    ~GPUQuantumAccelerator();
    
    // Initialization and capability detection
    bool initialize();
    GPUCapabilities get_capabilities() const { return m_capabilities; }
    bool is_gpu_available() const { return m_gpu_available; }
    
    // Quantum algorithm implementations
    std::future<QuantumOptimizationResult> optimize_tsp_qaoa(
        const TSPQuantumConfig& config
    );
    
    std::future<QuantumOptimizationResult> optimize_tsp_vqe(
        const TSPQuantumConfig& config
    );
    
    std::future<QuantumOptimizationResult> simulate_quantum_annealing(
        const std::vector<std::vector<float>>& cost_matrix,
        double initial_temperature = 1000.0,
        double final_temperature = 0.1,
        int annealing_steps = 10000
    );
    
    // 3D printing specific quantum optimizations
    struct PrintPathOptimizationConfig {
        std::vector<std::array<float, 3>> print_points;  // 3D coordinates
        std::vector<float> extrusion_amounts;
        std::vector<float> speed_constraints;
        std::vector<bool> retraction_required;
        double quality_weight = 0.7;
        double speed_weight = 0.3;
        int optimization_depth = 5;
    };
    
    std::future<QuantumOptimizationResult> optimize_print_path(
        const PrintPathOptimizationConfig& config
    );
    
    std::future<QuantumOptimizationResult> optimize_support_placement(
        const std::vector<std::array<float, 3>>& overhang_points,
        const std::vector<float>& support_costs,
        double quality_threshold = 0.95
    );
    
    std::future<QuantumOptimizationResult> optimize_multi_material_transitions(
        const std::vector<int>& material_sequence,
        const std::vector<std::vector<float>>& transition_costs,
        const std::vector<float>& purge_volumes
    );
    
    // Real-time quantum-inspired heuristics (when full quantum not needed)
    struct QuantumInspiredResult {
        std::vector<int> solution;
        double cost = 0.0;
        double execution_time_ms = 0.0;
        std::string method_used;
    };
    
    QuantumInspiredResult quantum_inspired_tsp_solve(
        const std::vector<std::vector<float>>& distance_matrix,
        int max_time_ms = 100
    );
    
    QuantumInspiredResult quantum_inspired_path_optimization(
        const PrintPathOptimizationConfig& config,
        int max_time_ms = 50
    );
    
    // Performance monitoring and tuning
    struct PerformanceMetrics {
        uint64_t total_optimizations = 0;
        double average_execution_time_ms = 0.0;
        double gpu_utilization_percent = 0.0;
        uint64_t memory_used_mb = 0;
        double success_rate = 0.0;
        uint64_t cache_hits = 0;
        uint64_t cache_misses = 0;
    };
    
    PerformanceMetrics get_performance_metrics() const { return m_metrics; }
    void reset_metrics();
    
    // Memory and resource management
    void set_memory_limit(size_t max_memory_mb);
    void enable_result_caching(bool enable = true, size_t cache_size_mb = 256);
    void warm_up_gpu(int warm_up_iterations = 10);
    
    // Advanced quantum simulation features
    void enable_noise_simulation(bool enable = true, double noise_level = 0.01);
    void set_quantum_error_correction(bool enable = true);
    void enable_hardware_compilation_optimization(bool enable = true);
    
    // Debugging and visualization
    struct QuantumStateVisualization {
        std::vector<std::complex<float>> state_vector;
        std::vector<float> measurement_probabilities;
        std::vector<std::pair<int, float>> entangled_pairs;
    };
    
    QuantumStateVisualization visualize_quantum_state(const QuantumCircuit& circuit);
    std::string export_quantum_circuit_qasm(const QuantumCircuit& circuit);
    
private:
    // Backend-specific implementations
    class CUDAQuantumBackend;
    class OpenCLQuantumBackend;
    class CPUQuantumBackend;
    
    Backend m_backend;
    std::unique_ptr<void> m_backend_impl; // Type-erased backend
    GPUCapabilities m_capabilities;
    bool m_gpu_available = false;
    bool m_initialized = false;
    
    // Performance monitoring
    mutable PerformanceMetrics m_metrics;
    std::chrono::high_resolution_clock::time_point m_last_reset_time;
    
    // Memory management
    size_t m_memory_limit_mb = 0; // 0 = no limit
    std::atomic<size_t> m_current_memory_usage{0};
    
    // Result caching
    struct QuantumCacheEntry {
        std::vector<uint8_t> input_hash;
        QuantumOptimizationResult result;
        std::chrono::time_point<std::chrono::steady_clock> timestamp;
        size_t access_count = 0;
    };
    
    mutable std::unordered_map<uint64_t, QuantumCacheEntry> m_result_cache;
    mutable std::mutex m_cache_mutex;
    bool m_caching_enabled = false;
    size_t m_cache_size_mb = 256;
    
    // Quantum simulation parameters
    bool m_noise_simulation_enabled = false;
    double m_noise_level = 0.01;
    bool m_error_correction_enabled = false;
    bool m_hardware_optimization_enabled = true;
    
    // Private methods
    bool detect_and_initialize_backend();
    bool initialize_cuda_backend();
    bool initialize_opencl_backend();
    void initialize_cpu_fallback();
    
    uint64_t calculate_config_hash(const TSPQuantumConfig& config) const;
    uint64_t calculate_config_hash(const PrintPathOptimizationConfig& config) const;
    
    void update_performance_metrics(double execution_time_ms, bool success);
    
    // Core quantum algorithm implementations (backend-agnostic)
    QuantumCircuit build_qaoa_circuit(const TSPQuantumConfig& config);
    QuantumCircuit build_vqe_circuit(const TSPQuantumConfig& config);
    
    std::vector<std::complex<float>> simulate_circuit_evolution(
        const QuantumCircuit& circuit,
        const std::vector<QubitState>& initial_state
    );
    
    std::vector<int> extract_classical_solution(
        const std::vector<std::complex<float>>& quantum_state,
        int num_cities
    );
    
    double calculate_tsp_cost(
        const std::vector<int>& path,
        const std::vector<std::vector<float>>& distance_matrix
    );
    
    // Specialized 3D printing cost functions
    double calculate_print_path_cost(
        const std::vector<int>& path_order,
        const PrintPathOptimizationConfig& config
    );
    
    double calculate_support_placement_cost(
        const std::vector<bool>& support_placement,
        const std::vector<std::array<float, 3>>& overhang_points,
        const std::vector<float>& support_costs
    );
    
    // Quantum-inspired classical heuristics
    std::vector<int> quantum_inspired_genetic_algorithm(
        const std::vector<std::vector<float>>& cost_matrix,
        int population_size = 100,
        int generations = 1000
    );
    
    std::vector<int> quantum_walk_optimization(
        const std::vector<std::vector<float>>& cost_matrix,
        int walk_steps = 10000
    );
    
    // Memory pool for GPU operations
    class GPUMemoryPool {
    public:
        GPUMemoryPool(size_t initial_size_mb = 256);
        ~GPUMemoryPool();
        
        void* allocate_gpu(size_t size);
        void* allocate_host(size_t size);
        void deallocate_gpu(void* ptr);
        void deallocate_host(void* ptr);
        
        size_t get_allocated_gpu_mb() const;
        size_t get_allocated_host_mb() const;
        void cleanup();
        
    private:
        struct MemoryBlock {
            void* ptr;
            size_t size;
            bool is_free;
            bool is_gpu_memory;
        };
        
        std::vector<MemoryBlock> m_gpu_blocks;
        std::vector<MemoryBlock> m_host_blocks;
        std::mutex m_pool_mutex;
        size_t m_total_gpu_allocated = 0;
        size_t m_total_host_allocated = 0;
    };
    
    std::unique_ptr<GPUMemoryPool> m_memory_pool;
};

// Utility functions for quantum optimization
namespace quantum_utils {
    
    // Convert 3D printing problems to quantum optimization format
    std::vector<std::vector<float>> convert_print_path_to_distance_matrix(
        const std::vector<std::array<float, 3>>& points,
        const std::vector<bool>& retraction_required
    );
    
    std::vector<std::vector<float>> convert_support_problem_to_qubo(
        const std::vector<std::array<float, 3>>& overhang_points,
        const std::vector<float>& support_costs,
        double quality_weight = 0.7
    );
    
    // Quantum circuit optimization utilities
    void optimize_quantum_circuit_depth(GPUQuantumAccelerator::QuantumCircuit& circuit);
    void apply_quantum_circuit_compression(GPUQuantumAccelerator::QuantumCircuit& circuit);
    
    // Performance benchmarking
    struct BenchmarkResult {
        std::string problem_type;
        int problem_size;
        double classical_time_ms;
        double quantum_time_ms;
        double speedup_factor;
        double solution_quality_ratio;
    };
    
    BenchmarkResult benchmark_quantum_vs_classical(
        const std::vector<std::vector<float>>& problem_matrix,
        GPUQuantumAccelerator& accelerator
    );
    
    // Quantum advantage detection
    bool estimate_quantum_advantage(
        int problem_size,
        const GPUQuantumAccelerator::GPUCapabilities& capabilities
    );
    
    int calculate_minimum_problem_size_for_advantage(
        const GPUQuantumAccelerator::GPUCapabilities& capabilities
    );
}

} // namespace mako::core::performance