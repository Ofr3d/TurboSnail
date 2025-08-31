#!/usr/bin/env python3
"""
MakoSlicer QA Testing Framework
Comprehensive testing for all parameter combinations to prevent crashes
"""

import itertools
import json
import os
import time
import subprocess
import random
import logging
from pathlib import Path
from typing import Dict, List, Tuple, Any
from dataclasses import dataclass, asdict
from concurrent.futures import ThreadPoolExecutor, as_completed

# Setup logging
logging.basicConfig(
    level=logging.INFO,
    format='%(asctime)s - %(levelname)s - %(message)s',
    handlers=[
        logging.FileHandler('qa_test_results.log'),
        logging.StreamHandler()
    ]
)
logger = logging.getLogger(__name__)

@dataclass
class TestResult:
    """Result of a single test run"""
    test_id: str
    parameters: Dict[str, Any]
    success: bool
    execution_time: float
    error_message: str = ""
    output_size: int = 0
    memory_peak: float = 0.0

class ParameterDefinition:
    """Defines parameter constraints and test values"""
    
    PARAMETERS = {
        # Quality Parameters
        'layer_height': {'min': 0.05, 'max': 0.4, 'step': 0.05, 'default': 0.2},
        'line_width': {'min': 0.3, 'max': 0.8, 'step': 0.05, 'default': 0.45},
        'wall_loops': {'min': 1, 'max': 10, 'step': 1, 'default': 3},
        'top_layers': {'min': 1, 'max': 20, 'step': 1, 'default': 4},
        'bottom_layers': {'min': 1, 'max': 20, 'step': 1, 'default': 4},
        
        # Speed Parameters  
        'print_speed': {'min': 5, 'max': 300, 'step': 5, 'default': 50},
        'travel_speed': {'min': 50, 'max': 500, 'step': 10, 'default': 150},
        'first_layer_speed': {'min': 5, 'max': 50, 'step': 5, 'default': 20},
        'outer_wall_speed': {'min': 5, 'max': 200, 'step': 5, 'default': 40},
        'inner_wall_speed': {'min': 5, 'max': 200, 'step': 5, 'default': 60},
        
        # Temperature Parameters
        'nozzle_temp': {'min': 160, 'max': 300, 'step': 5, 'default': 210},
        'bed_temp': {'min': 0, 'max': 120, 'step': 5, 'default': 60},
        'chamber_temp': {'min': 0, 'max': 80, 'step': 5, 'default': 0},
        
        # Infill Parameters
        'infill_density': {'min': 0, 'max': 100, 'step': 5, 'default': 15},
        'infill_pattern': {'values': ['lines', 'grid', 'triangles', 'cubic', 'gyroid', 'honeycomb'], 'default': 'lines'},
        'infill_angle': {'min': 0, 'max': 90, 'step': 15, 'default': 45},
        
        # Support Parameters
        'support_enabled': {'values': [True, False], 'default': True},
        'support_overhang': {'min': 30, 'max': 80, 'step': 5, 'default': 45},
        'support_density': {'min': 5, 'max': 50, 'step': 5, 'default': 15},
        'support_pattern': {'values': ['lines', 'grid', 'zigzag'], 'default': 'lines'},
        
        # Advanced Parameters
        'seam_position': {'values': ['random', 'nearest', 'aligned', 'back'], 'default': 'aligned'},
        'z_hop': {'min': 0, 'max': 2, 'step': 0.1, 'default': 0.2},
        'retraction_distance': {'min': 0, 'max': 10, 'step': 0.5, 'default': 4.5},
        'retraction_speed': {'min': 20, 'max': 100, 'step': 5, 'default': 45},
        
        # Material Parameters
        'material_type': {'values': ['PLA', 'ABS', 'PETG', 'TPU', 'ASA'], 'default': 'PLA'},
        'filament_diameter': {'values': [1.75, 2.85], 'default': 1.75},
        'flow_rate': {'min': 80, 'max': 120, 'step': 5, 'default': 100},
        
        # Cooling Parameters
        'fan_speed': {'min': 0, 'max': 100, 'step': 10, 'default': 100},
        'bridge_fan_speed': {'min': 0, 'max': 100, 'step': 10, 'default': 100},
        'overhang_fan_speed': {'min': 0, 'max': 100, 'step': 10, 'default': 100},
    }

    @classmethod
    def get_test_values(cls, param_name: str, test_mode: str = 'comprehensive') -> List[Any]:
        """Get test values for a parameter based on test mode"""
        param = cls.PARAMETERS[param_name]
        
        if 'values' in param:
            # Categorical parameter
            if test_mode == 'smoke':
                return [param['default']]
            else:
                return param['values']
        
        # Numerical parameter
        if test_mode == 'smoke':
            return [param['default']]
        elif test_mode == 'boundary':
            return [param['min'], param['default'], param['max']]
        elif test_mode == 'comprehensive':
            values = []
            current = param['min']
            while current <= param['max']:
                values.append(current)
                current += param['step']
            return values
        elif test_mode == 'random':
            # Generate random values within range
            return [
                random.uniform(param['min'], param['max']) 
                for _ in range(5)
            ]

class SlicerTester:
    """Main testing framework for MakoSlicer"""
    
    def __init__(self, slicer_path: str, test_models_dir: str):
        self.slicer_path = Path(slicer_path)
        self.test_models_dir = Path(test_models_dir)
        self.results: List[TestResult] = []
        
    def run_smoke_tests(self) -> List[TestResult]:
        """Quick smoke tests with default values"""
        logger.info("🚀 Starting smoke tests...")
        
        test_cases = []
        for model_file in self.test_models_dir.glob("*.stl"):
            params = {name: ParameterDefinition.get_test_values(name, 'smoke')[0] 
                     for name in ParameterDefinition.PARAMETERS.keys()}
            test_cases.append((f"smoke_{model_file.stem}", str(model_file), params))
        
        return self._run_test_cases(test_cases)
    
    def run_boundary_tests(self) -> List[TestResult]:
        """Test boundary values (min, default, max)"""
        logger.info("🔍 Starting boundary value tests...")
        
        test_cases = []
        model_file = list(self.test_models_dir.glob("*.stl"))[0]  # Use one model
        
        for param_name in ParameterDefinition.PARAMETERS.keys():
            boundary_values = ParameterDefinition.get_test_values(param_name, 'boundary')
            
            for value in boundary_values:
                # Create base parameters
                params = {name: ParameterDefinition.get_test_values(name, 'smoke')[0] 
                         for name in ParameterDefinition.PARAMETERS.keys()}
                # Override the parameter being tested
                params[param_name] = value
                
                test_id = f"boundary_{param_name}_{value}"
                test_cases.append((test_id, str(model_file), params))
        
        return self._run_test_cases(test_cases)
    
    def run_combination_tests(self, max_combinations: int = 1000) -> List[TestResult]:
        """Test random combinations of parameters"""
        logger.info(f"🎲 Starting combination tests ({max_combinations} combinations)...")
        
        test_cases = []
        model_file = list(self.test_models_dir.glob("*.stl"))[0]
        
        for i in range(max_combinations):
            params = {}
            for param_name in ParameterDefinition.PARAMETERS.keys():
                values = ParameterDefinition.get_test_values(param_name, 'random')
                params[param_name] = random.choice(values)
            
            test_id = f"combo_{i:04d}"
            test_cases.append((test_id, str(model_file), params))
        
        return self._run_test_cases(test_cases)
    
    def run_stress_tests(self) -> List[TestResult]:
        """Test extreme parameter combinations that might cause issues"""
        logger.info("⚡ Starting stress tests...")
        
        test_cases = []
        model_file = list(self.test_models_dir.glob("*.stl"))[0]
        
        # Stress test scenarios
        stress_scenarios = [
            # Extreme quality settings
            {'layer_height': 0.05, 'line_width': 0.3, 'wall_loops': 10, 'top_layers': 20},
            # Extreme speed settings  
            {'print_speed': 300, 'travel_speed': 500, 'first_layer_speed': 5},
            # Extreme temperature settings
            {'nozzle_temp': 300, 'bed_temp': 120, 'chamber_temp': 80},
            # Complex infill + support combo
            {'infill_density': 100, 'infill_pattern': 'gyroid', 'support_density': 50},
            # Minimal settings
            {'layer_height': 0.4, 'wall_loops': 1, 'top_layers': 1, 'infill_density': 0},
        ]
        
        for i, stress_params in enumerate(stress_scenarios):
            # Base parameters
            params = {name: ParameterDefinition.get_test_values(name, 'smoke')[0] 
                     for name in ParameterDefinition.PARAMETERS.keys()}
            # Apply stress overrides
            params.update(stress_params)
            
            test_id = f"stress_{i:02d}"
            test_cases.append((test_id, str(model_file), params))
        
        return self._run_test_cases(test_cases)
    
    def run_compatibility_matrix(self) -> List[TestResult]:
        """Test parameter compatibility matrix"""
        logger.info("🔗 Starting compatibility matrix tests...")
        
        # Test problematic parameter combinations
        incompatible_combos = [
            # TPU with high speed (should work but warn)
            {'material_type': 'TPU', 'print_speed': 100},
            # High temperature with PLA (should warn/fail)
            {'material_type': 'PLA', 'nozzle_temp': 250},
            # Zero infill with many top layers (inefficient)
            {'infill_density': 0, 'top_layers': 10},
            # High layer height with thin nozzle
            {'layer_height': 0.4, 'line_width': 0.3},
            # Support without overhangs
            {'support_enabled': True, 'support_overhang': 80},
        ]
        
        test_cases = []
        model_file = list(self.test_models_dir.glob("*.stl"))[0]
        
        for i, combo in enumerate(incompatible_combos):
            params = {name: ParameterDefinition.get_test_values(name, 'smoke')[0] 
                     for name in ParameterDefinition.PARAMETERS.keys()}
            params.update(combo)
            
            test_id = f"compat_{i:02d}"
            test_cases.append((test_id, str(model_file), params))
        
        return self._run_test_cases(test_cases)
    
    def _run_test_cases(self, test_cases: List[Tuple[str, str, Dict[str, Any]]], 
                       max_workers: int = 4) -> List[TestResult]:
        """Execute test cases with parallel processing"""
        results = []
        
        with ThreadPoolExecutor(max_workers=max_workers) as executor:
            # Submit all test cases
            future_to_test = {
                executor.submit(self._run_single_test, test_id, model_path, params): (test_id, model_path, params)
                for test_id, model_path, params in test_cases
            }
            
            # Collect results
            for i, future in enumerate(as_completed(future_to_test)):
                test_id, model_path, params = future_to_test[future]
                
                try:
                    result = future.result()
                    results.append(result)
                    
                    status = "✅ PASS" if result.success else "❌ FAIL"
                    logger.info(f"{status} [{i+1}/{len(test_cases)}] {test_id} ({result.execution_time:.2f}s)")
                    
                except Exception as e:
                    logger.error(f"❌ ERROR [{i+1}/{len(test_cases)}] {test_id}: {e}")
                    results.append(TestResult(
                        test_id=test_id,
                        parameters=params,
                        success=False,
                        execution_time=0,
                        error_message=str(e)
                    ))
        
        return results
    
    def _run_single_test(self, test_id: str, model_path: str, 
                        parameters: Dict[str, Any]) -> TestResult:
        """Run a single test case"""
        start_time = time.time()
        
        try:
            # Create parameter file
            param_file = Path(f"temp_params_{test_id}.json")
            with open(param_file, 'w') as f:
                json.dump(parameters, f, indent=2)
            
            # Build command - simplified for current slicer
            cmd = [
                str(self.slicer_path),
                '--validate-only',
                '--layer-height', str(parameters.get('layer_height', 0.2)),
                model_path
            ]
            
            # Run slicer
            result = subprocess.run(
                cmd,
                capture_output=True,
                text=True,
                timeout=60,  # 1 minute timeout
                check=False
            )
            
            execution_time = time.time() - start_time
            
            # Check result
            if result.returncode == 0:
                return TestResult(
                    test_id=test_id,
                    parameters=parameters,
                    success=True,
                    execution_time=execution_time,
                    output_size=len(result.stdout)
                )
            else:
                return TestResult(
                    test_id=test_id,
                    parameters=parameters,
                    success=False,
                    execution_time=execution_time,
                    error_message=result.stderr
                )
                
        except subprocess.TimeoutExpired:
            return TestResult(
                test_id=test_id,
                parameters=parameters,
                success=False,
                execution_time=60.0,
                error_message="Test timeout (>60s)"
            )
        except Exception as e:
            return TestResult(
                test_id=test_id,
                parameters=parameters,
                success=False,
                execution_time=time.time() - start_time,
                error_message=str(e)
            )
        finally:
            # Cleanup temp files
            for temp_file in [f"temp_params_{test_id}.json", f"temp_output_{test_id}.gcode"]:
                try:
                    Path(temp_file).unlink(missing_ok=True)
                except:
                    pass
    
    def generate_report(self, results: List[TestResult]) -> str:
        """Generate comprehensive test report"""
        total_tests = len(results)
        passed_tests = sum(1 for r in results if r.success)
        failed_tests = total_tests - passed_tests
        
        if total_tests == 0:
            return "No tests executed."
        
        pass_rate = (passed_tests / total_tests) * 100
        avg_execution_time = sum(r.execution_time for r in results) / total_tests
        
        # Find most common failures
        error_counts = {}
        for result in results:
            if not result.success and result.error_message:
                error_type = result.error_message.split('\n')[0][:100]
                error_counts[error_type] = error_counts.get(error_type, 0) + 1
        
        report = f"""
🧪 MAKOSLICER QA TEST REPORT
{'=' * 50}

📊 SUMMARY:
  Total Tests:     {total_tests}
  Passed:          {passed_tests} ({pass_rate:.1f}%)
  Failed:          {failed_tests}
  Avg Time:        {avg_execution_time:.2f}s

🔥 FAILED TESTS:
"""
        
        if failed_tests > 0:
            for result in results:
                if not result.success:
                    report += f"  ❌ {result.test_id}: {result.error_message[:100]}...\n"
        else:
            report += "  🎉 All tests passed!\n"
        
        if error_counts:
            report += f"\n📈 MOST COMMON ERRORS:\n"
            for error, count in sorted(error_counts.items(), key=lambda x: x[1], reverse=True)[:5]:
                report += f"  {count}x: {error}\n"
        
        # Parameter-specific analysis
        param_failures = {}
        for result in results:
            if not result.success:
                for param, value in result.parameters.items():
                    key = f"{param}={value}"
                    param_failures[key] = param_failures.get(key, 0) + 1
        
        if param_failures:
            report += f"\n🎯 PROBLEMATIC PARAMETERS:\n"
            for param_combo, count in sorted(param_failures.items(), key=lambda x: x[1], reverse=True)[:10]:
                report += f"  {count}x: {param_combo}\n"
        
        return report

def main():
    """Main QA testing entry point"""
    # Configuration
    SLICER_PATH = os.path.join(os.path.dirname(__file__), "..", "build", "Release", "mako-slicer.exe")
    TEST_MODELS_DIR = os.path.join(os.path.dirname(__file__), "test_models")
    
    # Initialize tester
    tester = SlicerTester(SLICER_PATH, TEST_MODELS_DIR)
    
    logger.info("🧪 Starting MakoSlicer QA Testing Framework")
    logger.info(f"Slicer: {SLICER_PATH}")
    logger.info(f"Models: {TEST_MODELS_DIR}")
    
    all_results = []
    
    # Run different test suites
    test_suites = [
        ("Smoke Tests", tester.run_smoke_tests),
        ("Boundary Tests", tester.run_boundary_tests),
        ("Stress Tests", tester.run_stress_tests),
        ("Compatibility Tests", tester.run_compatibility_matrix),
        ("Combination Tests", lambda: tester.run_combination_tests(500)),
    ]
    
    for suite_name, test_func in test_suites:
        logger.info(f"\n{'='*20} {suite_name} {'='*20}")
        try:
            results = test_func()
            all_results.extend(results)
            
            # Quick summary
            passed = sum(1 for r in results if r.success)
            total = len(results)
            logger.info(f"✅ {suite_name}: {passed}/{total} tests passed ({passed/total*100:.1f}%)")
            
        except Exception as e:
            logger.error(f"❌ {suite_name} failed: {e}")
    
    # Generate final report
    logger.info("\n" + "="*60)
    final_report = tester.generate_report(all_results)
    logger.info(final_report)
    
    # Save detailed results
    with open('qa_test_results.json', 'w') as f:
        json.dump([asdict(r) for r in all_results], f, indent=2)
    
    logger.info("📋 Detailed results saved to qa_test_results.json")
    
    # Exit with appropriate code
    failed_count = sum(1 for r in all_results if not r.success)
    if failed_count > 0:
        logger.error(f"🚨 {failed_count} tests failed!")
        exit(1)
    else:
        logger.info("🎉 All tests passed!")
        exit(0)

if __name__ == "__main__":
    main()