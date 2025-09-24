# TurboSnail Multi-Material Test Suite

## Overview

This comprehensive test suite validates all multi-material functionality in TurboSnail, including AMS (Automatic Material System), MMU (Multi-Material Unit), G-code generation, tool change optimization, and purge tower generation.

## Test Categories

### Unit Tests
- **AMS System Tests**: Initialization, filament loading, health monitoring
- **MMU System Tests**: Initialization, tool change execution, bowden compensation
- **G-code Generator Tests**: Initialization, multi-material G-code generation
- **Tool Change Optimizer Tests**: Initialization, tool sequence optimization
- **Purge Tower Tests**: Enhanced purge tower generation and planning

### Integration Tests
- **AMS-MMU Integration**: Coordinated operation between AMS and MMU systems
- **Complete Workflow**: End-to-end multi-material slicing workflow
- **Protocol Integration**: Bambu printer protocol communication

### Performance Benchmarks
- **AMS Response Time**: Measures AMS system responsiveness
- **MMU Tool Change Speed**: Benchmarks tool change performance
- **G-code Generation Performance**: Tests G-code generation speed and efficiency

### Stress Tests
- **High Frequency Tool Changes**: Tests system under rapid tool change loads
- **Memory Usage with Large Models**: Validates memory management with complex models

## Test Structure

```
tests/
├── multi_material_tests.hpp          # Test declarations
├── multi_material_tests.cpp          # Test implementations
├── run_multi_material_tests.cpp      # Standalone test runner
└── MULTI_MATERIAL_TEST_README.md     # This documentation
```

## Key Components

### Test Data Generator
- `MultiMaterialTestDataGenerator`: Generates realistic test materials, AMS slots, and tool sequences
- Supports configurable material counts and model complexities
- Creates test data that mimics real-world printing scenarios

### Test Categories
- **Unit Tests**: Individual component validation
- **Integration Tests**: System interaction validation
- **Performance Tests**: Speed and efficiency measurement
- **Stress Tests**: System robustness under load
- **Memory Tests**: Memory usage and leak detection

### Test Configuration
- Configurable material counts, model sizes, and test parameters
- Timeout settings for preventing hanging tests
- Verbose output and report generation options

## Running the Tests

### Command Line Options

```bash
# Run all tests
./bin/turbo_snail_multi_material_test

# Run specific test categories
./bin/turbo_snail_multi_material_test --unit-only
./bin/turbo_snail_multi_material_test --integration-only
./bin/turbo_snail_multi_material_test --performance-only
./bin/turbo_snail_multi_material_test --stress-only
./bin/turbo_snail_multi_material_test --memory-only
./bin/turbo_snail_multi_material_test --e2e-only

# Skip specific test categories
./bin/turbo_snail_multi_material_test --no-performance
./bin/turbo_snail_multi_material_test --no-stress

# Configuration options
./bin/turbo_snail_multi_material_test --materials 8 --triangles 50000
./bin/turbo_snail_multi_material_test --timeout 60000
./bin/turbo_snail_multi_material_test --verbose

# Report generation
./bin/turbo_snail_multi_material_test --report custom_report.html
./bin/turbo_snail_multi_material_test --no-report

# Run specific test
./bin/turbo_snail_multi_material_test --test "MMU Tool Change"
```

### Windows Batch Script
```bash
# Use the convenient batch script
run_multi_material_tests.bat
run_multi_material_tests.bat --unit-only
run_multi_material_tests.bat --stress-only --verbose
```

### Available Command Line Options

| Option | Description |
|--------|-------------|
| `--help`, `-h` | Show help message |
| `--unit-only` | Run only unit tests |
| `--integration-only` | Run only integration tests |
| `--performance-only` | Run only performance tests |
| `--stress-only` | Run only stress tests |
| `--memory-only` | Run only memory tests |
| `--e2e-only` | Run only end-to-end tests |
| `--no-unit` | Skip unit tests |
| `--no-integration` | Skip integration tests |
| `--no-performance` | Skip performance tests |
| `--no-stress` | Skip stress tests |
| `--no-memory` | Skip memory tests |
| `--no-e2e` | Skip end-to-end tests |
| `--verbose`, `-v` | Verbose output |
| `--no-report` | Don't generate HTML report |
| `--report FILE` | Set report file name |
| `--test NAME` | Run specific test by name |
| `--materials N` | Set number of test materials |
| `--triangles N` | Set test model triangle count |
| `--timeout MS` | Set test timeout in milliseconds |

## Test Coverage

### AMS System Tests
- [x] AMS initialization and configuration
- [x] Filament loading and status management
- [x] Health monitoring and maintenance recommendations
- [x] Slot information retrieval

### MMU System Tests
- [x] MMU initialization and configuration
- [x] Tool change execution and status tracking
- [x] Bowden compensation calculations
- [x] System status monitoring

### G-code Generator Tests
- [x] Multi-material G-code generator initialization
- [x] Multi-material G-code generation with tool changes
- [x] G-code validation and syntax checking

### Tool Change Optimizer Tests
- [x] Tool change optimizer initialization
- [x] Tool sequence optimization algorithms
- [x] Waste reduction validation

### Purge Tower Tests
- [x] Enhanced purge tower generation
- [x] Purge planning and optimization
- [x] Volume calculations and validation

### Integration Tests
- [x] AMS-MMU system integration
- [x] Complete multi-material workflow
- [x] Bambu protocol integration

### Performance Benchmarks
- [x] AMS response time measurement
- [x] MMU tool change speed benchmarking
- [x] G-code generation performance analysis

### Stress Tests
- [x] High frequency tool change testing
- [x] Memory usage with large models
- [x] System stability under load

## Test Results

### Expected Output
The test suite produces:
- Console output with real-time test progress
- Color-coded test results (green for pass, red for fail)
- Performance metrics and benchmarks
- HTML report with detailed results
- Summary statistics (passed, failed, skipped, etc.)

### Success Criteria
- All unit tests pass
- Integration tests demonstrate system coordination
- Performance benchmarks meet requirements
- Stress tests show system stability
- Memory tests validate proper resource management

### Sample Output
```
===============================================================
TURBOSNAIL MULTI-MATERIAL TEST SUITE
===============================================================

Configuration:
  Materials: 4
  Triangles: 10000
  Timeout: 30000ms
  Report: multi_material_test_report.html

Running all tests...

[UNIT] AMS Initialization
------------------------------------------------------------
Status: PASSED
Time: 15ms
Message: AMS system initialization successful

[UNIT] MMU Tool Change
------------------------------------------------------------
Status: PASSED
Time: 23ms
Message: MMU tool change successful

[INTEGRATION] Complete Multi-material Workflow
------------------------------------------------------------
Status: PASSED
Time: 156ms
Message: Complete multi-material workflow successful (15 -> 12 tool changes, 450 mm³ waste)

===============================================================
TEST SUMMARY
===============================================================
Tests Run:    18
Passed:       18
Failed:       0
Skipped:      0
Timeouts:     0
Errors:       0
Benchmarks:   3
Total Time:   1245ms
===============================================================
ALL TESTS PASSED
===============================================================
```

## Build Requirements

The test suite requires:
- CMake 3.27+
- Visual Studio 2022 (Windows) or GCC/Clang (Linux/macOS)
- All TurboSnail dependencies (via vcpkg)
- Testing frameworks (gtest, benchmark)

### Building the Test Suite
```bash
# Configure build
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release

# Build the test suite
cmake --build build --config Release

# Run all tests
./build/bin/turbo_snail_multi_material_test
```

## Integration with CI/CD

The test suite is designed for integration with continuous integration systems:
- Supports command-line execution
- Generates machine-readable reports
- Provides exit codes for test status
- Configurable test selection and parameters

## Troubleshooting

### Common Issues

1. **Test executable not found**: Build the project first
2. **Missing dependencies**: Ensure all vcpkg packages are installed
3. **Timeout errors**: Increase timeout with `--timeout` option
4. **Memory issues**: Run memory-specific tests with `--memory-only`

### Debug Options
```bash
# Verbose output for debugging
./bin/turbo_snail_multi_material_test --verbose

# Run specific failing test
./bin/turbo_snail_multi_material_test --test "Test Name"

# Skip problematic test categories
./bin/turbo_snail_multi_material_test --no-stress --no-performance
```

## Contributing

When adding new tests:
1. Follow the existing test structure and naming conventions
2. Add test metadata (category, severity, description)
3. Include both success and failure scenarios
4. Add performance benchmarks where applicable
5. Update documentation

## License

This test suite is part of TurboSnail and follows the same license terms.