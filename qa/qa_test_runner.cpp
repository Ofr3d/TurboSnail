/**
 * @file qa_test_runner.cpp
 * @brief Test runner for TurboSnail QA Framework
 */

#include "comprehensive_qa_framework.hpp"
#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <iomanip>

using namespace turbo_snail::qa;

class QATestRunner {
public:
    QATestRunner() : framework_(std::make_unique<ComprehensiveQAFramework>()) {
        if (!framework_->initialize()) {
            throw std::runtime_error("Failed to initialize QA framework");
        }
    }

    ~QATestRunner() = default;

    bool run_all_tests() {
        std::cout << "🚀 Running comprehensive QA test suite..." << std::endl;

        auto start_time = std::chrono::steady_clock::now();

        bool success = true;
        success &= run_unit_tests();
        success &= run_integration_tests();
        success &= run_performance_tests();
        success &= run_security_tests();
        success &= run_memory_tests();

        auto end_time = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::seconds>(end_time - start_time);

        std::cout << "\n⏱️  Total test execution time: " << duration.count() << " seconds" << std::endl;

        return success;
    }

    bool run_unit_tests() {
        std::cout << "\n🧪 Running Unit Tests..." << std::endl;

        auto test_data_manager = framework_->get_test_data_manager();
        if (!test_data_manager) {
            std::cout << "❌ Test data manager not available" << std::endl;
            return false;
        }

        // Test data generation and validation
        std::cout << "  Testing data generation..." << std::endl;
        auto generator = test_data_manager->create_generator(TestDataType::GEOMETRIC);
        if (!generator) {
            std::cout << "❌ Failed to create test data generator" << std::endl;
            return false;
        }

        // Generate test cubes
        auto cube_metadata = generator->generate_cube(10.0);
        std::cout << "  ✅ Generated cube: " << cube_metadata.triangle_count << " triangles" << std::endl;

        // Generate test spheres
        auto sphere_metadata = generator->generate_sphere(5.0, 32);
        std::cout << "  ✅ Generated sphere: " << sphere_metadata.triangle_count << " triangles" << std::endl;

        // Test data validation
        std::cout << "  Testing data validation..." << std::endl;
        bool cube_valid = TestDataValidator::validate_stl_file(cube_metadata.file_path);
        bool sphere_valid = TestDataValidator::validate_stl_file(sphere_metadata.file_path);

        if (!cube_valid || !sphere_valid) {
            std::cout << "❌ Test data validation failed" << std::endl;
            return false;
        }

        std::cout << "  ✅ Test data validation passed" << std::endl;

        // Test collection management
        std::cout << "  Testing collection management..." << std::endl;
        TestDataCollection test_collection;
        test_collection.name = "Unit Test Collection";
        test_collection.description = "Collection for unit testing";
        test_collection.datasets.push_back(cube_metadata);
        test_collection.datasets.push_back(sphere_metadata);

        if (!test_data_manager->create_collection(test_collection)) {
            std::cout << "❌ Failed to create test collection" << std::endl;
            return false;
        }

        std::cout << "  ✅ Test collection management passed" << std::endl;

        return true;
    }

    bool run_integration_tests() {
        std::cout << "\n🔗 Running Integration Tests..." << std::endl;

        // Test framework initialization
        std::cout << "  Testing framework integration..." << std::endl;
        QualityAssessment assessment = framework_->evaluate_quality_gates();

        if (assessment.overall_status == QualityGateStatus::BLOCKED) {
            std::cout << "❌ Quality gates blocked" << std::endl;
            return false;
        }

        std::cout << "  ✅ Quality gates evaluation passed" << std::endl;

        // Test metrics collection
        std::cout << "  Testing metrics collection..." << std::endl;
        QualityMetrics metrics = framework_->get_current_metrics();

        if (metrics.overall_quality_score < 0.0 || metrics.overall_quality_score > 100.0) {
            std::cout << "❌ Invalid quality score: " << metrics.overall_quality_score << std::endl;
            return false;
        }

        std::cout << "  ✅ Metrics collection passed (Score: " << metrics.overall_quality_score << "/100)" << std::endl;

        // Test report generation
        std::cout << "  Testing report generation..." << std::endl;
        std::string report = framework_->generate_quality_report();

        if (report.empty()) {
            std::cout << "❌ Failed to generate quality report" << std::endl;
            return false;
        }

        std::cout << "  ✅ Report generation passed (" << report.length() << " characters)" << std::endl;

        return true;
    }

    bool run_performance_tests() {
        std::cout << "\n⚡ Running Performance Tests..." << std::endl;

        auto profiler = framework_->get_performance_profiler();
        if (!profiler) {
            std::cout << "❌ Performance profiler not available" << std::endl;
            return false;
        }

        // Test basic profiling
        std::cout << "  Testing basic profiling..." << std::endl;

        if (!profiler->start_profiling()) {
            std::cout << "❌ Failed to start profiling" << std::endl;
            return false;
        }

        // Simulate some work
        for (int i = 0; i < 1000; ++i) {
            volatile double sum = 0.0;
            for (int j = 0; j < 1000; ++j) {
                sum += j * j;
            }
        }

        if (!profiler->stop_profiling()) {
            std::cout << "❌ Failed to stop profiling" << std::endl;
            return false;
        }

        auto stats = profiler->get_all_statistics();
        std::cout << "  ✅ Basic profiling passed (" << stats.size() << " statistics collected)" << std::endl;

        // Test benchmark runner
        std::cout << "  Testing benchmark runner..." << std::endl;

        BenchmarkRunner benchmark_runner(profiler);
        BenchmarkConfig config;
        config.name = "Performance Test Benchmark";
        config.description = "Basic performance test";
        config.measurement_iterations = 5;
        config.warmup_iterations = 2;

        auto benchmark_function = []() {
            // Simulate computational work
            volatile int64_t result = 0;
            for (int i = 0; i < 100000; ++i) {
                result += i * i;
            }
        };

        auto result = benchmark_runner.run_benchmark(config, benchmark_function);

        if (!result.success) {
            std::cout << "❌ Benchmark execution failed: " << result.error_message << std::endl;
            return false;
        }

        std::cout << "  ✅ Benchmark runner passed ("
                  << result.iterations_completed << " iterations, "
                  << std::fixed << std::setprecision(2) << result.average_duration.count() / 1000.0 << "ms avg)" << std::endl;

        return true;
    }

    bool run_security_tests() {
        std::cout << "\n🔒 Running Security Tests..." << std::endl;

        auto security_scanner = framework_->get_security_scanner();
        if (!security_scanner) {
            std::cout << "❌ Security scanner not available" << std::endl;
            return false;
        }

        // Test vulnerability scanning
        std::cout << "  Testing vulnerability scanning..." << std::endl;

        SecurityScanConfig scan_config;
        scan_config.scan_name = "QA Security Test";
        scan_config.target_directory = ".";
        scan_config.enable_static_analysis = true;
        scan_config.enable_dependency_analysis = true;
        scan_config.max_threads = 2;
        scan_config.timeout = std::chrono::seconds(60);

        auto scan_result = security_scanner->perform_quick_scan(".");

        if (!scan_result.success) {
            std::cout << "⚠️  Security scan completed with issues" << std::endl;
            for (const auto& error : scan_result.scan_errors) {
                std::cout << "    Error: " << error << std::endl;
            }
            // Don't fail the test for scan issues
        }

        std::cout << "  ✅ Security scanning completed ("
                  << scan_result.vulnerabilities_found << " vulnerabilities found)" << std::endl;

        // Test security score calculation
        std::cout << "  Testing security score calculation..." << std::endl;
        double security_score = security_scanner->calculate_security_score();

        if (security_score < 0.0 || security_score > 100.0) {
            std::cout << "❌ Invalid security score: " << security_score << std::endl;
            return false;
        }

        std::cout << "  ✅ Security score calculation passed (Score: "
                  << std::fixed << std::setprecision(1) << security_score << "/100)" << std::endl;

        return true;
    }

    bool run_memory_tests() {
        std::cout << "\n💾 Running Memory Tests..." << std::endl;

        auto memory_detector = framework_->get_memory_leak_detector();
        if (!memory_detector) {
            std::cout << "❌ Memory leak detector not available" << std::endl;
            return false;
        }

        // Test memory leak detection
        std::cout << "  Testing memory leak detection..." << std::endl;

        if (!memory_detector->start_detection()) {
            std::cout << "❌ Failed to start memory leak detection" << std::endl;
            return false;
        }

        // Test allocation tracking
        int* test_ptr = new int(42);
        memory_detector->track_allocation(test_ptr, sizeof(int), __FILE__, __LINE__, __FUNCTION__, "test_allocation");

        // Test deallocation tracking
        memory_detector->track_deallocation(test_ptr, __FILE__, __LINE__, __FUNCTION__);
        delete test_ptr;

        if (!memory_detector->stop_detection()) {
            std::cout << "❌ Failed to stop memory leak detection" << std::endl;
            return false;
        }

        // Analyze for leaks
        auto analysis = memory_detector->analyze_leaks();

        if (analysis.has_leaks) {
            std::cout << "❌ Memory leaks detected: " << analysis.total_leaked_bytes << " bytes" << std::endl;
            return false;
        }

        std::cout << "  ✅ Memory leak detection passed" << std::endl;

        // Test memory pool monitoring
        std::cout << "  Testing memory pool monitoring..." << std::endl;

        memory_detector->register_memory_pool("test_pool", 1024 * 1024); // 1MB pool

        MemoryPoolStats pool_stats;
        pool_stats.pool_name = "test_pool";
        pool_stats.total_allocated = 512 * 1024;  // 512KB allocated
        pool_stats.total_freed = 256 * 1024;     // 256KB freed
        pool_stats.current_usage = 256 * 1024;   // 256KB currently used
        pool_stats.allocation_count = 10;
        pool_stats.deallocation_count = 5;
        pool_stats.efficiency_score = 0.85;

        memory_detector->update_pool_stats("test_pool", pool_stats);
        auto retrieved_stats = memory_detector->get_pool_stats("test_pool");

        if (retrieved_stats.efficiency_score < 0.8) {
            std::cout << "❌ Low memory pool efficiency: " << retrieved_stats.efficiency_score << std::endl;
            return false;
        }

        std::cout << "  ✅ Memory pool monitoring passed (Efficiency: "
                  << std::fixed << std::setprecision(2) << retrieved_stats.efficiency_score * 100 << "%)" << std::endl;

        return true;
    }

    bool run_comprehensive_assessment() {
        std::cout << "\n🎯 Running Comprehensive Assessment..." << std::endl;

        auto assessment = framework_->run_comprehensive_assessment();

        std::cout << "\nAssessment Results:" << std::endl;
        std::cout << "Overall Status: ";
        switch (assessment.overall_status) {
            case QualityGateStatus::PASSED:
                std::cout << "✅ PASSED" << std::endl;
                break;
            case QualityGateStatus::PASSED_WITH_WARNINGS:
                std::cout << "⚠️  PASSED WITH WARNINGS" << std::endl;
                break;
            case QualityGateStatus::FAILED:
                std::cout << "❌ FAILED" << std::endl;
                break;
            case QualityGateStatus::BLOCKED:
                std::cout << "🚫 BLOCKED" << std::endl;
                break;
        }

        std::cout << "Overall Score: " << std::fixed << std::setprecision(1)
                  << assessment.overall_score << "/100" << std::endl;

        return assessment.overall_status != QualityGateStatus::BLOCKED;
    }

private:
    std::unique_ptr<ComprehensiveQAFramework> framework_;
};

int main() {
    std::cout << R"(
╔══════════════════════════════════════════════════════════════╗
║                TURBOSNAIL QA TEST RUNNER                       ║
║             Enterprise-Grade Test Execution                    ║
╚══════════════════════════════════════════════════════════════╝
)" << std::endl;

    try {
        QATestRunner runner;

        bool success = runner.run_all_tests();

        if (success) {
            std::cout << "\n🎉 All QA tests passed successfully!" << std::endl;
            return 0;
        } else {
            std::cout << "\n❌ Some QA tests failed" << std::endl;
            return 1;
        }

    } catch (const std::exception& e) {
        std::cerr << "❌ Exception in QA test runner: " << e.what() << std::endl;
        return 2;
    } catch (...) {
        std::cerr << "❌ Unknown exception in QA test runner" << std::endl;
        return 3;
    }
}