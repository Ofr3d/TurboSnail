/**
 * @file spatial_acceleration_benchmarks.cpp
 * @brief Implementation of spatial acceleration benchmarks
 */

#include "spatial_acceleration_benchmarks.hpp"
#include "../../engine/performance/acceleration_integration.hpp"
#include "../../utils/logging.hpp"
#include <algorithm>
#include <random>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace turbo_snail {
namespace benchmarks {

// SpatialAccelerationBenchmarkSuite Implementation
SpatialAccelerationBenchmarkSuite::SpatialAccelerationBenchmarkSuite(const BenchmarkConfig& config)
    : config_(config) {

    log_info("🏁 SpatialAccelerationBenchmarkSuite initialized");
    test_meshes_ = generate_test_meshes();
}

void SpatialAccelerationBenchmarkSuite::run_all_benchmarks() {
    log_info("🚀 Running all spatial acceleration benchmarks");

    auto start_time = std::chrono::high_resolution_clock::now();

    if (config_.enable_construction_benchmarks) {
        run_construction_benchmarks();
    }

    if (config_.enable_query_benchmarks) {
        run_ray_casting_benchmarks();
        run_nearest_neighbor_benchmarks();
        run_mesh_plane_intersection_benchmarks();
        run_collision_detection_benchmarks();
    }

    if (config_.enable_memory_benchmarks) {
        run_memory_usage_benchmarks();
    }

    if (config_.enable_comparison_benchmarks) {
        run_comparison_benchmarks();
    }

    if (config_.enable_scalability_benchmarks) {
        run_scalability_benchmarks();
    }

    if (config_.enable_real_workload_simulation) {
        run_real_workload_benchmarks();
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    double total_time = std::chrono::duration<double>(end_time - start_time).count();

    log_info("✅ All benchmarks completed in " + std::to_string(total_time) + " seconds");

    // Generate and export results
    if (config_.export_json || config_.export_csv) {
        export_results(config_.output_file);
    }

    analyze_performance_characteristics();
    generate_performance_recommendations();
}

void SpatialAccelerationBenchmarkSuite::run_benchmark_category(BenchmarkCategory category) {
    log_info("🎯 Running benchmark category: " + std::to_string(static_cast<int>(category)));

    switch (category) {
        case BenchmarkCategory::CONSTRUCTION:
            run_construction_benchmarks();
            break;
        case BenchmarkCategory::RAY_CASTING:
            run_ray_casting_benchmarks();
            break;
        case BenchmarkCategory::NEAREST_NEIGHBOR:
            run_nearest_neighbor_benchmarks();
            break;
        case BenchmarkCategory::MESH_PLANE_INTERSECTION:
            run_mesh_plane_intersection_benchmarks();
            break;
        case BenchmarkCategory::COLLISION_DETECTION:
            run_collision_detection_benchmarks();
            break;
        case BenchmarkCategory::MEMORY_USAGE:
            run_memory_usage_benchmarks();
            break;
        case BenchmarkCategory::SCALABILITY:
            run_scalability_benchmarks();
            break;
        case BenchmarkCategory::REAL_WORKLOAD:
            run_real_workload_benchmarks();
            break;
    }
}

void SpatialAccelerationBenchmarkSuite::run_construction_benchmarks() {
    log_info("🏗️ Running construction benchmarks");

    std::vector<performance::AccelerationStrategy> strategies = {
        performance::AccelerationStrategy::NONE,
        performance::AccelerationStrategy::BVH,
        performance::AccelerationStrategy::OCTREE,
        performance::AccelerationStrategy::SPATIAL_HASH,
        performance::AccelerationStrategy::KDTREE,
        performance::AccelerationStrategy::HYBRID
    };

    for (const auto& mesh : test_meshes_) {
        for (auto strategy : strategies) {
            auto result = measure_performance(
                "construction", strategy_to_string(strategy), mesh,
                [this, strategy, &mesh]() {
                    performance::IntegrationConfig config;
                    config.strategy = strategy;
                    auto integration = std::make_unique<performance::AccelerationIntegration>(config);
                    integration->initialize_for_mesh(mesh);
                    return integration;
                }, 1);

            results_.push_back(result);
        }
    }
}

void SpatialAccelerationBenchmarkSuite::run_ray_casting_benchmarks() {
    log_info("🔦 Running ray casting benchmarks");

    std::vector<performance::AccelerationStrategy> strategies = {
        performance::AccelerationStrategy::NONE,
        performance::AccelerationStrategy::BVH,
        performance::AccelerationStrategy::HYBRID
    };

    for (const auto& mesh : test_meshes_) {
        // Generate ray queries
        size_t num_queries = std::max(size_t(1000), mesh.triangles.size() / 10);
        auto rays = generate_ray_queries(mesh, num_queries);

        for (auto strategy : strategies) {
            auto result = measure_performance(
                "ray_casting", strategy_to_string(strategy), mesh,
                [this, &mesh, &rays, strategy]() {
                    performance::IntegrationConfig config;
                    config.strategy = strategy;
                    auto integration = std::make_unique<performance::AccelerationIntegration>(config);
                    integration->initialize_for_mesh(mesh);

                    auto ray_caster = performance::create_optimized_ray_caster(*integration);
                    return ray_caster->cast_rays(rays);
                }, rays.size());

            results_.push_back(result);
        }
    }
}

void SpatialAccelerationBenchmarkSuite::run_nearest_neighbor_benchmarks() {
    log_info("🎯 Running nearest neighbor benchmarks");

    std::vector<performance::AccelerationStrategy> strategies = {
        performance::AccelerationStrategy::NONE,
        performance::AccelerationStrategy::KDTREE,
        performance::AccelerationStrategy::HYBRID
    };

    for (const auto& mesh : test_meshes_) {
        size_t num_queries = std::max(size_t(1000), mesh.triangles.size() / 10);
        auto queries = generate_nearest_neighbor_queries(mesh, num_queries);

        for (auto strategy : strategies) {
            auto result = measure_performance(
                "nearest_neighbor", strategy_to_string(strategy), mesh,
                [this, &mesh, &queries, strategy]() {
                    performance::IntegrationConfig config;
                    config.strategy = strategy;
                    auto integration = std::make_unique<performance::AccelerationIntegration>(config);
                    integration->initialize_for_mesh(mesh);

                    auto neighbor_searcher = performance::create_optimized_nearest_neighbor(*integration);
                    std::vector<std::pair<double, size_t>> results;
                    for (const auto& query : queries) {
                        results.push_back(neighbor_searcher->find_nearest(query));
                    }
                    return results;
                }, queries.size());

            results_.push_back(result);
        }
    }
}

void SpatialAccelerationBenchmarkSuite::run_mesh_plane_intersection_benchmarks() {
    log_info("✂️ Running mesh-plane intersection benchmarks");

    std::vector<performance::AccelerationStrategy> strategies = {
        performance::AccelerationStrategy::NONE,
        performance::AccelerationStrategy::SPATIAL_HASH,
        performance::AccelerationStrategy::HYBRID
    };

    for (const auto& mesh : test_meshes_) {
        size_t num_planes = std::max(size_t(100), mesh.triangles.size() / 100);
        auto heights = generate_plane_heights(mesh, num_planes);

        for (auto strategy : strategies) {
            auto result = measure_performance(
                "mesh_plane_intersection", strategy_to_string(strategy), mesh,
                [this, &mesh, &heights, strategy]() {
                    performance::IntegrationConfig config;
                    config.strategy = strategy;
                    auto integration = std::make_unique<performance::AccelerationIntegration>(config);
                    integration->initialize_for_mesh(mesh);

                    auto intersector = performance::create_optimized_intersector(*integration);
                    std::vector<std::vector<geometry::Point2D>> all_results;
                    for (double height : heights) {
                        auto intersections = intersector->intersect_plane(mesh, height, 1e-6);
                        all_results.push_back(intersections);
                    }
                    return all_results;
                }, heights.size());

            results_.push_back(result);
        }
    }
}

void SpatialAccelerationBenchmarkSuite::run_collision_detection_benchmarks() {
    log_info("💥 Running collision detection benchmarks");

    std::vector<performance::AccelerationStrategy> strategies = {
        performance::AccelerationStrategy::NONE,
        performance::AccelerationStrategy::BVH,
        performance::AccelerationStrategy::HYBRID
    };

    for (const auto& mesh : test_meshes_) {
        for (auto strategy : strategies) {
            auto result = measure_performance(
                "collision_detection", strategy_to_string(strategy), mesh,
                [this, &mesh, strategy]() {
                    performance::IntegrationConfig config;
                    config.strategy = strategy;
                    config.enable_collision_detection = true;
                    auto integration = std::make_unique<performance::AccelerationIntegration>(config);
                    integration->initialize_for_mesh(mesh);

                    auto detector = performance::create_optimized_collision_detector(*integration);
                    detector->add_mesh(mesh, 0);

                    // Update collision detection
                    detector->find_collisions(0);
                    return detector->get_all_collision_pairs();
                }, 1);

            results_.push_back(result);
        }
    }
}

void SpatialAccelerationBenchmarkSuite::run_memory_usage_benchmarks() {
    log_info("💾 Running memory usage benchmarks");

    std::vector<performance::AccelerationStrategy> strategies = {
        performance::AccelerationStrategy::BVH,
        performance::AccelerationStrategy::OCTREE,
        performance::AccelerationStrategy::SPATIAL_HASH,
        performance::AccelerationStrategy::KDTREE,
        performance::AccelerationStrategy::HYBRID
    };

    for (const auto& mesh : test_meshes_) {
        for (auto strategy : strategies) {
            try {
                performance::IntegrationConfig config;
                config.strategy = strategy;
                auto integration = std::make_unique<performance::AccelerationIntegration>(config);
                integration->initialize_for_mesh(mesh);

                auto memory_usage = integration->get_memory_usage();
                size_t total_memory = 0;
                for (const auto& [component, size] : memory_usage) {
                    total_memory += size;
                }

                BenchmarkResult result;
                result.test_name = "memory_usage";
                result.acceleration_strategy = strategy_to_string(strategy);
                result.mesh_size = mesh.triangles.size();
                result.num_queries = 1;
                result.construction_time_ms = integration->get_metrics().construction_time_ms;
                result.query_time_ms = 0;
                result.total_time_ms = result.construction_time_ms;
                result.memory_usage_mb = total_memory / (1024 * 1024);
                result.speedup_factor = 1.0;
                result.hit_rate = 1.0;
                result.cache_hit_rate = 0.0;
                result.threads_used = 1;
                result.parallel_efficiency = 1.0;
                result.timestamp = std::chrono::high_resolution_clock::now();

                results_.push_back(result);

            } catch (const std::exception& e) {
                log_error("❌ Memory benchmark failed for strategy " +
                         strategy_to_string(strategy) + ": " + e.what());
            }
        }
    }
}

void SpatialAccelerationBenchmarkSuite::run_scalability_benchmarks() {
    log_info("📈 Running scalability benchmarks");

    // Test with different thread counts
    std::vector<size_t> thread_counts = {1, 2, 4, 8, 16};

    for (const auto& mesh : test_meshes_) {
        if (mesh.triangles.size() < 10000) continue;  // Only test larger meshes

        for (size_t num_threads : thread_counts) {
            auto result = measure_performance(
                "thread_scaling", "hybrid_" + std::to_string(num_threads) + "_threads", mesh,
                [this, &mesh, num_threads]() {
                    performance::IntegrationConfig config;
                    config.strategy = performance::AccelerationStrategy::HYBRID;
                    config.enable_parallel_processing = true;
                    config.num_threads = num_threads;
                    auto integration = std::make_unique<performance::AccelerationIntegration>(config);
                    integration->initialize_for_mesh(mesh);

                    // Run some parallel queries
                    auto rays = generate_ray_queries(mesh, 1000);
                    auto ray_caster = performance::create_optimized_ray_caster(*integration);
                    return ray_caster->cast_rays(rays);
                }, 1000);

            result.threads_used = num_threads;
            results_.push_back(result);
        }
    }
}

void SpatialAccelerationBenchmarkSuite::run_real_workload_benchmarks() {
    log_info("🏭 Running real workload simulation benchmarks");

    PrintingWorkloadSimulator simulator;

    for (const auto& mesh : test_meshes_) {
        if (mesh.triangles.size() < 5000) continue;  // Only test meaningful mesh sizes

        std::vector<performance::AccelerationStrategy> strategies = {
            performance::AccelerationStrategy::NONE,
            performance::AccelerationStrategy::BVH,
            performance::AccelerationStrategy::HYBRID
        };

        for (auto strategy : strategies) {
            // Layer generation workload
            auto layer_workload = simulator.simulate_layer_generation(mesh, strategy);

            BenchmarkResult layer_result;
            layer_result.test_name = "layer_generation";
            layer_result.acceleration_strategy = strategy_to_string(strategy);
            layer_result.mesh_size = mesh.triangles.size();
            layer_result.num_queries = layer_workload.num_layers;
            layer_result.construction_time_ms = 0;  // Included in total
            layer_result.query_time_ms = layer_workload.total_time_ms;
            layer_result.total_time_ms = layer_workload.total_time_ms;
            layer_result.memory_usage_mb = layer_workload.memory_usage_mb;
            layer_result.speedup_factor = 1.0;
            layer_result.hit_rate = 1.0;
            layer_result.cache_hit_rate = 0.0;
            layer_result.threads_used = 1;
            layer_result.parallel_efficiency = 1.0;
            layer_result.timestamp = std::chrono::high_resolution_clock::now();

            results_.push_back(layer_result);

            // Support generation workload
            auto support_workload = simulator.simulate_support_generation(mesh, strategy);

            BenchmarkResult support_result;
            support_result.test_name = "support_generation";
            support_result.acceleration_strategy = strategy_to_string(strategy);
            support_result.mesh_size = mesh.triangles.size();
            support_result.num_queries = support_workload.num_support_points;
            support_result.construction_time_ms = 0;  // Included in total
            support_result.query_time_ms = support_workload.total_time_ms;
            support_result.total_time_ms = support_workload.total_time_ms;
            support_result.memory_usage_mb = 0;  // Not tracked
            support_result.speedup_factor = 1.0;
            support_result.hit_rate = 1.0;
            support_result.cache_hit_rate = 0.0;
            support_result.threads_used = 1;
            support_result.parallel_efficiency = 1.0;
            support_result.timestamp = std::chrono::high_resolution_clock::now();

            results_.push_back(support_result);
        }
    }
}

std::vector<geometry::Mesh> SpatialAccelerationBenchmarkSuite::generate_test_meshes() const {
    std::vector<geometry::Mesh> meshes;

    log_info("🎲 Generating test meshes");

    for (size_t size = config_.min_mesh_size; size <= config_.max_mesh_size; size *= 10) {
        try {
            auto cube_mesh = generate_cube_mesh(static_cast<size_t>(std::cbrt(size / 6)));
            if (!cube_mesh.triangles.empty()) {
                meshes.push_back(cube_mesh);
                log_debug("Generated cube mesh with " + std::to_string(cube_mesh.triangles.size()) + " triangles");
            }

            auto sphere_mesh = generate_sphere_mesh(static_cast<size_t>(std::cbrt(size / 8)));
            if (!sphere_mesh.triangles.empty()) {
                meshes.push_back(sphere_mesh);
                log_debug("Generated sphere mesh with " + std::to_string(sphere_mesh.triangles.size()) + " triangles");
            }

            auto complex_mesh = generate_complex_mesh(size);
            if (!complex_mesh.triangles.empty()) {
                meshes.push_back(complex_mesh);
                log_debug("Generated complex mesh with " + std::to_string(complex_mesh.triangles.size()) + " triangles");
            }

            auto realistic_mesh = generate_realistic_mesh(size);
            if (!realistic_mesh.triangles.empty()) {
                meshes.push_back(realistic_mesh);
                log_debug("Generated realistic mesh with " + std::to_string(realistic_mesh.triangles.size()) + " triangles");
            }

        } catch (const std::exception& e) {
            log_error("❌ Failed to generate test mesh of size " + std::to_string(size) + ": " + e.what());
        }
    }

    log_info("✅ Generated " + std::to_string(meshes.size()) + " test meshes");
    return meshes;
}

std::vector<std::pair<geometry::Point3D, geometry::Point3D>> SpatialAccelerationBenchmarkSuite::generate_ray_queries(
    const geometry::Mesh& mesh, size_t num_queries) const {

    std::vector<std::pair<geometry::Point3D, geometry::Point3D>> rays;
    rays.reserve(num_queries);

    std::random_device rd;
    std::mt19937 gen(rd());

    if (!mesh.get_bounding_box().is_valid) {
        const_cast<geometry::Mesh&>(mesh).calculate_bounding_box();
    }

    auto bbox = mesh.get_bounding_box();
    auto bbox_size = bbox.size();

    // Generate rays from random positions within the bounding box
    std::uniform_real_distribution<double> x_dist(bbox.min_point.x, bbox.max_point.x);
    std::uniform_real_distribution<double> y_dist(bbox.min_point.y, bbox.max_point.y);
    std::uniform_real_distribution<double> z_dist(bbox.min_point.z, bbox.max_point.z);
    std::uniform_real_distribution<double> dir_dist(-1.0, 1.0);

    for (size_t i = 0; i < num_queries; ++i) {
        geometry::Point3D origin(x_dist(gen), y_dist(gen), z_dist(gen));
        geometry::Point3D direction(dir_dist(gen), dir_dist(gen), dir_dist(gen));
        direction = direction.normalized();

        rays.emplace_back(origin, direction);
    }

    return rays;
}

std::vector<geometry::Point3D> SpatialAccelerationBenchmarkSuite::generate_nearest_neighbor_queries(
    const geometry::Mesh& mesh, size_t num_queries) const {

    std::vector<geometry::Point3D> queries;
    queries.reserve(num_queries);

    std::random_device rd;
    std::mt19937 gen(rd());

    if (!mesh.get_bounding_box().is_valid) {
        const_cast<geometry::Mesh&>(mesh).calculate_bounding_box();
    }

    auto bbox = mesh.get_bounding_box();
    auto bbox_size = bbox.size();

    std::uniform_real_distribution<double> x_dist(bbox.min_point.x, bbox.max_point.x);
    std::uniform_real_distribution<double> y_dist(bbox.min_point.y, bbox.max_point.y);
    std::uniform_real_distribution<double> z_dist(bbox.min_point.z, bbox.max_point.z);

    for (size_t i = 0; i < num_queries; ++i) {
        queries.emplace_back(x_dist(gen), y_dist(gen), z_dist(gen));
    }

    return queries;
}

std::vector<double> SpatialAccelerationBenchmarkSuite::generate_plane_heights(
    const geometry::Mesh& mesh, size_t num_planes) const {

    std::vector<double> heights;
    heights.reserve(num_planes);

    if (!mesh.get_bounding_box().is_valid) {
        const_cast<geometry::Mesh&>(mesh).calculate_bounding_box();
    }

    auto bbox = mesh.get_bounding_box();
    double z_range = bbox.max_point.z - bbox.min_point.z;

    for (size_t i = 0; i < num_planes; ++i) {
        double height = bbox.min_point.z + (z_range * i / (num_planes - 1));
        heights.push_back(height);
    }

    return heights;
}

geometry::Mesh SpatialAccelerationBenchmarkSuite::generate_cube_mesh(size_t subdivision_level) const {
    geometry::Mesh mesh;

    if (subdivision_level == 0) return mesh;

    // Generate a subdivided cube
    double size = 10.0;
    double step = size / subdivision_level;

    for (size_t i = 0; i < subdivision_level; ++i) {
        for (size_t j = 0; j < subdivision_level; ++j) {
            for (size_t k = 0; k < subdivision_level; ++k) {
                double x0 = -size/2 + i * step;
                double y0 = -size/2 + j * step;
                double z0 = -size/2 + k * step;
                double x1 = x0 + step;
                double y1 = y0 + step;
                double z1 = z0 + step;

                // Generate 12 triangles for each cube face
                // Front face
                mesh.triangles.push_back(geometry::Triangle(
                    geometry::Point3D(x0, y0, z1),
                    geometry::Point3D(x1, y0, z1),
                    geometry::Point3D(x0, y1, z1)
                ));
                mesh.triangles.push_back(geometry::Triangle(
                    geometry::Point3D(x1, y0, z1),
                    geometry::Point3D(x1, y1, z1),
                    geometry::Point3D(x0, y1, z1)
                ));

                // Back face
                mesh.triangles.push_back(geometry::Triangle(
                    geometry::Point3D(x0, y0, z0),
                    geometry::Point3D(x0, y1, z0),
                    geometry::Point3D(x1, y0, z0)
                ));
                mesh.triangles.push_back(geometry::Triangle(
                    geometry::Point3D(x1, y0, z0),
                    geometry::Point3D(x0, y1, z0),
                    geometry::Point3D(x1, y1, z0)
                ));

                // Top face
                mesh.triangles.push_back(geometry::Triangle(
                    geometry::Point3D(x0, y1, z0),
                    geometry::Point3D(x0, y1, z1),
                    geometry::Point3D(x1, y1, z0)
                ));
                mesh.triangles.push_back(geometry::Triangle(
                    geometry::Point3D(x1, y1, z0),
                    geometry::Point3D(x0, y1, z1),
                    geometry::Point3D(x1, y1, z1)
                ));

                // Bottom face
                mesh.triangles.push_back(geometry::Triangle(
                    geometry::Point3D(x0, y0, z0),
                    geometry::Point3D(x1, y0, z0),
                    geometry::Point3D(x0, y0, z1)
                ));
                mesh.triangles.push_back(geometry::Triangle(
                    geometry::Point3D(x1, y0, z0),
                    geometry::Point3D(x1, y0, z1),
                    geometry::Point3D(x0, y0, z1)
                ));

                // Right face
                mesh.triangles.push_back(geometry::Triangle(
                    geometry::Point3D(x1, y0, z0),
                    geometry::Point3D(x1, y0, z1),
                    geometry::Point3D(x1, y1, z0)
                ));
                mesh.triangles.push_back(geometry::Triangle(
                    geometry::Point3D(x1, y1, z0),
                    geometry::Point3D(x1, y0, z1),
                    geometry::Point3D(x1, y1, z1)
                ));

                // Left face
                mesh.triangles.push_back(geometry::Triangle(
                    geometry::Point3D(x0, y0, z0),
                    geometry::Point3D(x0, y1, z0),
                    geometry::Point3D(x0, y0, z1)
                ));
                mesh.triangles.push_back(geometry::Triangle(
                    geometry::Point3D(x0, y1, z0),
                    geometry::Point3D(x0, y1, z1),
                    geometry::Point3D(x0, y0, z1)
                ));
            }
        }
    }

    mesh.calculate_bounding_box();
    return mesh;
}

geometry::Mesh SpatialAccelerationBenchmarkSuite::generate_sphere_mesh(size_t subdivision_level) const {
    geometry::Mesh mesh;

    if (subdivision_level == 0) return mesh;

    // Generate a sphere using spherical coordinates
    double radius = 5.0;
    size_t sectors = subdivision_level;
    size_t stacks = subdivision_level;

    for (size_t i = 0; i < stacks; ++i) {
        double lat0 = M_PI * (-0.5 + static_cast<double>(i) / stacks);
        double z0 = radius * std::sin(lat0);
        double zr0 = radius * std::cos(lat0);

        double lat1 = M_PI * (-0.5 + static_cast<double>(i + 1) / stacks);
        double z1 = radius * std::sin(lat1);
        double zr1 = radius * std::cos(lat1);

        for (size_t j = 0; j < sectors; ++j) {
            double lng0 = 2 * M_PI * static_cast<double>(j) / sectors;
            double x0 = zr0 * std::cos(lng0);
            double y0 = zr0 * std::sin(lng0);

            double lng1 = 2 * M_PI * static_cast<double>(j + 1) / sectors;
            double x1 = zr0 * std::cos(lng1);
            double y1 = zr0 * std::sin(lng1);

            double x2 = zr1 * std::cos(lng0);
            double y2 = zr1 * std::sin(lng0);

            double x3 = zr1 * std::cos(lng1);
            double y3 = zr1 * std::sin(lng1);

            // Create two triangles for each quad
            mesh.triangles.push_back(geometry::Triangle(
                geometry::Point3D(x0, y0, z0),
                geometry::Point3D(x1, y1, z0),
                geometry::Point3D(x2, y2, z1)
            ));

            mesh.triangles.push_back(geometry::Triangle(
                geometry::Point3D(x1, y1, z0),
                geometry::Point3D(x3, y3, z1),
                geometry::Point3D(x2, y2, z1)
            ));
        }
    }

    mesh.calculate_bounding_box();
    return mesh;
}

geometry::Mesh SpatialAccelerationBenchmarkSuite::generate_complex_mesh(size_t num_triangles) const {
    geometry::Mesh mesh;

    if (num_triangles == 0) return mesh;

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<double> coord_dist(-10.0, 10.0);

    // Generate random triangles
    for (size_t i = 0; i < num_triangles; ++i) {
        geometry::Point3D v0(coord_dist(gen), coord_dist(gen), coord_dist(gen));
        geometry::Point3D v1(coord_dist(gen), coord_dist(gen), coord_dist(gen));
        geometry::Point3D v2(coord_dist(gen), coord_dist(gen), coord_dist(gen));

        mesh.triangles.push_back(geometry::Triangle(v0, v1, v2));
    }

    mesh.calculate_bounding_box();
    return mesh;
}

geometry::Mesh SpatialAccelerationBenchmarkSuite::generate_realistic_mesh(size_t num_triangles) const {
    geometry::Mesh mesh;

    if (num_triangles == 0) return mesh;

    // Generate a more realistic mesh with structure
    // This could be approximating a 3D printed object
    double base_size = 10.0;
    double height = 15.0;

    // Create a layered structure
    size_t layers = 20;
    size_t triangles_per_layer = num_triangles / layers;

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<double> angle_dist(0.0, 2 * M_PI);
    std::uniform_real_distribution<double> radius_dist(0.0, base_size / 2);

    for (size_t layer = 0; layer < layers; ++layer) {
        double z = height * layer / (layers - 1);

        for (size_t i = 0; i < triangles_per_layer; ++i) {
            double angle1 = angle_dist(gen);
            double r1 = radius_dist(gen);
            double angle2 = angle_dist(gen);
            double r2 = radius_dist(gen);
            double angle3 = angle_dist(gen);
            double r3 = radius_dist(gen);

            geometry::Point3D v0(r1 * std::cos(angle1), r1 * std::sin(angle1), z);
            geometry::Point3D v1(r2 * std::cos(angle2), r2 * std::sin(angle2), z);
            geometry::Point3D v2(r3 * std::cos(angle3), r3 * std::sin(angle3), z);

            mesh.triangles.push_back(geometry::Triangle(v0, v1, v2));
        }
    }

    mesh.calculate_bounding_box();
    return mesh;
}

template<typename Func>
BenchmarkResult SpatialAccelerationBenchmarkSuite::measure_performance(
    const std::string& test_name,
    const std::string& strategy,
    const geometry::Mesh& mesh,
    Func benchmark_function,
    size_t num_queries) {

    BenchmarkResult result;
    result.test_name = test_name;
    result.acceleration_strategy = strategy;
    result.mesh_size = mesh.triangles.size();
    result.num_queries = num_queries;
    result.timestamp = std::chrono::high_resolution_clock::now();

    // Warmup runs
    for (size_t i = 0; i < config_.warmup_runs; ++i) {
        try {
            benchmark_function();
        } catch (...) {
            // Ignore warmup errors
        }
    }

    // Performance measurement
    std::vector<double> construction_times;
    std::vector<double> query_times;

    for (size_t i = 0; i < config_.num_repetitions; ++i) {
        try {
            auto start_time = std::chrono::high_resolution_clock::now();

            auto result_obj = benchmark_function();

            auto mid_time = std::chrono::high_resolution_clock::now();

            // Force any lazy operations
            // (void)result_obj;  // Use result to prevent optimization

            auto end_time = std::chrono::high_resolution_clock::now();

            double construction_time = std::chrono::duration<double, std::milli>(mid_time - start_time).count();
            double query_time = std::chrono::duration<double, std::milli>(end_time - mid_time).count();

            construction_times.push_back(construction_time);
            query_times.push_back(query_time);

        } catch (const std::exception& e) {
            log_error("❌ Benchmark failed for " + test_name + " with " + strategy + ": " + e.what());
            break;
        }
    }

    // Calculate statistics
    if (!construction_times.empty()) {
        result.construction_time_ms = std::accumulate(construction_times.begin(), construction_times.end(), 0.0) / construction_times.size();
        result.query_time_ms = std::accumulate(query_times.begin(), query_times.end(), 0.0) / query_times.size();
        result.total_time_ms = result.construction_time_ms + result.query_time_ms;
    }

    // Estimate memory usage
    result.memory_usage_mb = (mesh.triangles.size() * sizeof(geometry::Triangle)) / (1024.0 * 1024.0);
    result.hit_rate = 1.0;  // Default
    result.cache_hit_rate = 0.0;  // Default
    result.threads_used = 1;  // Default
    result.parallel_efficiency = 1.0;  // Default

    return result;
}

std::string SpatialAccelerationBenchmarkSuite::generate_report() const {
    std::ostringstream report;

    report << "=== Spatial Acceleration Benchmark Report ===\n";
    report << "Total benchmarks run: " << results_.size() << "\n\n";

    // Group by test type
    std::unordered_map<std::string, std::vector<BenchmarkResult>> grouped_results;
    for (const auto& result : results_) {
        grouped_results[result.test_name].push_back(result);
    }

    for (const auto& [test_name, test_results] : grouped_results) {
        report << "## " << test_name << "\n";

        // Group by strategy
        std::unordered_map<std::string, std::vector<BenchmarkResult>> strategy_results;
        for (const auto& result : test_results) {
            strategy_results[result.acceleration_strategy].push_back(result);
        }

        for (const auto& [strategy, strategy_test_results] : strategy_results) {
            report << "### Strategy: " << strategy << "\n";

            for (const auto& result : strategy_test_results) {
                report << "- Mesh size: " << result.mesh_size << " triangles\n";
                report << "  Construction: " << format_time_duration(result.construction_time_ms) << "\n";
                report << "  Query: " << format_time_duration(result.query_time_ms) << "\n";
                report << "  Total: " << format_time_duration(result.total_time_ms) << "\n";
                report << "  Memory: " << format_memory_size(result.memory_usage_mb * 1024 * 1024) << "\n";
                report << "  Speedup: " << std::fixed << std::setprecision(2) << result.speedup_factor << "x\n";
            }
            report << "\n";
        }
    }

    return report.str();
}

void SpatialAccelerationBenchmarkSuite::export_results(const std::string& filename) const {
    if (config_.export_json) {
        export_json_results(filename);
    }

    if (config_.export_csv) {
        std::string csv_filename = filename;
        if (csv_filename.size() > 5 && csv_filename.substr(csv_filename.size() - 5) == ".json") {
            csv_filename = csv_filename.substr(0, csv_filename.size() - 5) + ".csv";
        }
        export_csv_results(csv_filename);
    }
}

void SpatialAccelerationBenchmarkSuite::export_json_results(const std::string& filename) const {
    json j_results = json::array();

    for (const auto& result : results_) {
        json j_result;
        j_result["test_name"] = result.test_name;
        j_result["acceleration_strategy"] = result.acceleration_strategy;
        j_result["mesh_size"] = result.mesh_size;
        j_result["num_queries"] = result.num_queries;
        j_result["construction_time_ms"] = result.construction_time_ms;
        j_result["query_time_ms"] = result.query_time_ms;
        j_result["total_time_ms"] = result.total_time_ms;
        j_result["memory_usage_mb"] = result.memory_usage_mb;
        j_result["speedup_factor"] = result.speedup_factor;
        j_result["hit_rate"] = result.hit_rate;
        j_result["cache_hit_rate"] = result.cache_hit_rate;
        j_result["threads_used"] = result.threads_used;
        j_result["parallel_efficiency"] = result.parallel_efficiency;

        j_results.push_back(j_result);
    }

    std::ofstream file(filename);
    if (file.is_open()) {
        file << j_results.dump(2);
        file.close();
        log_info("📄 Results exported to " + filename);
    } else {
        log_error("❌ Failed to export results to " + filename);
    }
}

void SpatialAccelerationBenchmarkSuite::export_csv_results(const std::string& filename) const {
    std::ofstream file(filename);
    if (!file.is_open()) {
        log_error("❌ Failed to export CSV results to " + filename);
        return;
    }

    // CSV header
    file << "Test Name,Strategy,Mesh Size,Queries,Construction (ms),Query (ms),Total (ms),Memory (MB),Speedup,Hit Rate,Cache Hit Rate,Threads,Parallel Efficiency\n";

    // Data rows
    for (const auto& result : results_) {
        file << result.test_name << ","
             << result.acceleration_strategy << ","
             << result.mesh_size << ","
             << result.num_queries << ","
             << result.construction_time_ms << ","
             << result.query_time_ms << ","
             << result.total_time_ms << ","
             << result.memory_usage_mb << ","
             << result.speedup_factor << ","
             << result.hit_rate << ","
             << result.cache_hit_rate << ","
             << result.threads_used << ","
             << result.parallel_efficiency << "\n";
    }

    file.close();
    log_info("📄 CSV results exported to " + filename);
}

const std::vector<BenchmarkResult>& SpatialAccelerationBenchmarkSuite::get_results() const {
    return results_;
}

void SpatialAccelerationBenchmarkSuite::analyze_performance_characteristics() {
    log_info("📊 Analyzing performance characteristics");

    // Group results by mesh size and strategy
    std::map<std::pair<size_t, std::string>, std::vector<BenchmarkResult>> size_strategy_map;
    for (const auto& result : results_) {
        size_strategy_map[{result.mesh_size, result.acceleration_strategy}].push_back(result);
    }

    // Analyze scaling behavior
    for (const auto& [key, results] : size_strategy_map) {
        auto [mesh_size, strategy] = key;

        // Calculate average query time per triangle
        double avg_query_time_per_triangle = 0.0;
        for (const auto& result : results) {
            if (result.mesh_size > 0 && result.num_queries > 0) {
                avg_query_time_per_triangle += result.query_time_ms / (result.mesh_size * result.num_queries);
            }
        }
        avg_query_time_per_triangle /= results.size();

        log_debug("Strategy " + strategy + " on mesh size " + std::to_string(mesh_size) +
                  ": " + std::to_string(avg_query_time_per_triangle * 1000000) + " μs per triangle-query");
    }
}

void SpatialAccelerationBenchmarkSuite::generate_performance_recommendations() {
    log_info("💡 Generating performance recommendations");

    // Analyze results to provide recommendations
    std::unordered_map<std::string, double> strategy_performance;
    std::unordered_map<std::string, size_t> strategy_usage;

    for (const auto& result : results_) {
        if (result.test_name == "ray_casting" || result.test_name == "mesh_plane_intersection") {
            strategy_performance[result.acceleration_strategy] += result.speedup_factor;
            strategy_usage[result.acceleration_strategy]++;
        }
    }

    // Calculate average speedup for each strategy
    std::string best_strategy;
    double best_speedup = 0.0;

    for (const auto& [strategy, total_speedup] : strategy_performance) {
        double avg_speedup = total_speedup / strategy_usage[strategy];
        if (avg_speedup > best_speedup) {
            best_speedup = avg_speedup;
            best_strategy = strategy;
        }
    }

    if (!best_strategy.empty()) {
        log_info("🏆 Recommended strategy: " + best_strategy + " (average speedup: " +
                 std::to_string(best_speedup) + "x)");
    }
}

std::string SpatialAccelerationBenchmarkSuite::format_memory_size(size_t bytes) const {
    const char* units[] = {"B", "KB", "MB", "GB"};
    size_t unit_index = 0;
    double size = static_cast<double>(bytes);

    while (size >= 1024.0 && unit_index < 3) {
        size /= 1024.0;
        unit_index++;
    }

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << size << " " << units[unit_index];
    return oss.str();
}

std::string SpatialAccelerationBenchmarkSuite::format_time_duration(double ms) const {
    if (ms < 1.0) {
        return std::to_string(static_cast<int>(ms * 1000)) + " μs";
    } else if (ms < 1000.0) {
        return std::to_string(std::round(ms * 100) / 100) + " ms";
    } else {
        return std::to_string(std::round(ms / 10) / 100) + " s";
    }
}

std::string strategy_to_string(performance::AccelerationStrategy strategy) {
    switch (strategy) {
        case performance::AccelerationStrategy::NONE:
            return "none";
        case performance::AccelerationStrategy::BVH:
            return "bvh";
        case performance::AccelerationStrategy::OCTREE:
            return "octree";
        case performance::AccelerationStrategy::SPATIAL_HASH:
            return "spatial_hash";
        case performance::AccelerationStrategy::KDTREE:
            return "kdtree";
        case performance::AccelerationStrategy::HYBRID:
            return "hybrid";
        case performance::AccelerationStrategy::AUTO:
            return "auto";
        default:
            return "unknown";
    }
}

// PrintingWorkloadSimulator Implementation
PrintingWorkloadSimulator::LayerGenerationWorkload PrintingWorkloadSimulator::simulate_layer_generation(
    const geometry::Mesh& mesh, performance::AccelerationStrategy strategy) {

    LayerGenerationWorkload workload;

    auto start_time = std::chrono::high_resolution_clock::now();

    // Simulate layer generation
    performance::IntegrationConfig config;
    config.strategy = strategy;
    auto integration = std::make_unique<performance::AccelerationIntegration>(config);
    integration->initialize_for_mesh(mesh);

    auto intersector = performance::create_optimized_intersector(*integration);

    // Generate typical layer heights for 3D printing
    if (!mesh.get_bounding_box().is_valid) {
        const_cast<geometry::Mesh&>(mesh).calculate_bounding_box();
    }

    auto bbox = mesh.get_bounding_box();
    double height_range = bbox.max_point.z - bbox.min_point.z;
    double layer_height = 0.2;  // Typical layer height

    workload.num_layers = static_cast<size_t>(height_range / layer_height);
    workload.layer_height = layer_height;
    workload.layer_heights.reserve(workload.num_layers);

    for (size_t i = 0; i < workload.num_layers; ++i) {
        double z = bbox.min_point.z + i * layer_height;
        workload.layer_heights.push_back(z);

        // Simulate intersection
        try {
            auto intersections = intersector->intersect_plane(mesh, z, 1e-6);
            // Process intersections (in real implementation)
        } catch (...) {
            // Continue processing
        }
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    workload.total_time_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();

    // Estimate memory usage
    auto memory_usage = integration->get_memory_usage();
    size_t total_memory = 0;
    for (const auto& [component, size] : memory_usage) {
        total_memory += size;
    }
    workload.memory_usage_mb = total_memory / (1024 * 1024);

    return workload;
}

PrintingWorkloadSimulator::SupportGenerationWorkload PrintingWorkloadSimulator::simulate_support_generation(
    const geometry::Mesh& mesh, performance::AccelerationStrategy strategy) {

    SupportGenerationWorkload workload;

    auto start_time = std::chrono::high_resolution_clock::now();

    // Simulate support detection phase
    performance::IntegrationConfig config;
    config.strategy = strategy;
    auto integration = std::make_unique<performance::AccelerationIntegration>(config);
    integration->initialize_for_mesh(mesh);

    auto detector = std::make_unique<geometry::AcceleratedMeshIntersector>();
    detector->initialize(mesh, strategy);

    auto detection_end = std::chrono::high_resolution_clock::now();
    workload.detection_time_ms = std::chrono::duration<double, std::milli>(detection_end - start_time).count();

    // Simulate support point generation
    workload.num_support_points = std::max(size_t(10), mesh.triangles.size() / 1000);

    // Simulate support generation using nearest neighbor queries
    auto neighbor_searcher = performance::create_optimized_nearest_neighbor(*integration);

    for (size_t i = 0; i < workload.num_support_points; ++i) {
        // Generate support points and validate them
        // This is simplified - real support generation is more complex
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    workload.generation_time_ms = std::chrono::duration<double, std::milli>(end_time - detection_end).count();
    workload.total_time_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();

    return workload;
}

std::string PrintingWorkloadSimulator::compare_workload_performance(
    const geometry::Mesh& mesh, const std::vector<performance::AccelerationStrategy>& strategies) {

    std::ostringstream comparison;

    comparison << "=== Printing Workload Performance Comparison ===\n\n";

    // Layer generation comparison
    comparison << "## Layer Generation Performance\n";
    for (auto strategy : strategies) {
        try {
            auto workload = simulate_layer_generation(mesh, strategy);
            comparison << "Strategy " << strategy_to_string(strategy) << ":\n";
            comparison << "  Layers: " << workload.num_layers << "\n";
            comparison << "  Time: " << workload.total_time_ms << " ms\n";
            comparison << "  Memory: " << workload.memory_usage_mb << " MB\n";
            comparison << "  Time per layer: " << (workload.total_time_ms / workload.num_layers) << " ms\n\n";
        } catch (...) {
            comparison << "Strategy " << strategy_to_string(strategy) << ": FAILED\n\n";
        }
    }

    // Support generation comparison
    comparison << "## Support Generation Performance\n";
    for (auto strategy : strategies) {
        try {
            auto workload = simulate_support_generation(mesh, strategy);
            comparison << "Strategy " << strategy_to_string(strategy) << ":\n";
            comparison << "  Support points: " << workload.num_support_points << "\n";
            comparison << "  Detection time: " << workload.detection_time_ms << " ms\n";
            comparison << "  Generation time: " << workload.generation_time_ms << " ms\n";
            comparison << "  Total time: " << workload.total_time_ms << " ms\n";
            comparison << "  Time per point: " << (workload.total_time_ms / workload.num_support_points) << " ms\n\n";
        } catch (...) {
            comparison << "Strategy " << strategy_to_string(strategy) << ": FAILED\n\n";
        }
    }

    return comparison.str();
}

// Factory functions
std::unique_ptr<SpatialAccelerationBenchmarkSuite> create_benchmark_suite(
    const BenchmarkConfig& config) {
    return std::make_unique<SpatialAccelerationBenchmarkSuite>(config);
}

QuickTestResult run_quick_performance_tests() {
    QuickTestResult result;
    result.all_tests_passed = true;
    result.total_time_ms = 0.0;

    auto start_time = std::chrono::high_resolution_clock::now();

    try {
        // Test basic functionality
        BenchmarkConfig quick_config;
        quick_config.min_mesh_size = 1000;
        quick_config.max_mesh_size = 10000;
        quick_config.num_repetitions = 2;
        quick_config.warmup_runs = 1;

        auto benchmark_suite = create_benchmark_suite(quick_config);
        benchmark_suite->run_benchmark_category(BenchmarkCategory::CONSTRUCTION);

        // Check if any results were generated
        const auto& results = benchmark_suite->get_results();
        if (results.empty()) {
            result.all_tests_passed = false;
            result.failed_tests.push_back("No benchmark results generated");
        }

        // Validate basic metrics
        for (const auto& benchmark_result : results) {
            if (benchmark_result.construction_time_ms < 0) {
                result.all_tests_passed = false;
                result.failed_tests.push_back("Negative construction time detected");
            }

            if (benchmark_result.memory_usage_mb <= 0) {
                result.performance_warnings.push_back("Zero memory usage detected");
            }
        }

    } catch (const std::exception& e) {
        result.all_tests_passed = false;
        result.failed_tests.push_back("Quick test exception: " + std::string(e.what()));
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    result.total_time_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();

    return result;
}

void run_spatial_acceleration_benchmarks(const BenchmarkConfig& config, const std::string& output_file) {
    auto benchmark_suite = create_benchmark_suite(config);
    benchmark_suite->run_all_benchmarks();

    auto report = benchmark_suite->generate_report();
    log_info(report);

    benchmark_suite->export_results(output_file);
}

} // namespace benchmarks
} // namespace turbo_snail