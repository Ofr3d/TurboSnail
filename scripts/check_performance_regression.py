#!/usr/bin/env python3
"""
TurboSnail Performance Regression Checker
Detects performance regressions by comparing against baseline or previous runs
"""

import json
import sys
import os
import argparse
from typing import Dict, List, Any, Optional
from datetime import datetime

class PerformanceRegressionChecker:
    """Checks for performance regressions in benchmark results"""

    def __init__(self, threshold: float = 0.05):
        self.threshold = threshold
        self.regressions = []
        self.improvements = []

    def load_benchmark_data(self, file_path: str) -> Dict[str, Any]:
        """Load benchmark data from JSON file"""
        try:
            with open(file_path, 'r') as f:
                return json.load(f)
        except (FileNotFoundError, json.JSONDecodeError) as e:
            print(f"Error loading benchmark data from {file_path}: {e}")
            return {}

    def compare_with_baseline(self, current_file: str, baseline_file: str) -> Dict[str, Any]:
        """Compare current benchmark results with baseline"""
        current_data = self.load_benchmark_data(current_file)
        baseline_data = self.load_benchmark_data(baseline_file)

        if not current_data or not baseline_data:
            return {"error": "Could not load benchmark data"}

        current_benchmarks = {b['name']: b for b in current_data.get('benchmarks', [])}
        baseline_benchmarks = {b['name']: b for b in baseline_data.get('benchmarks', [])}

        results = {
            "comparison_summary": {
                "total_tests": len(current_benchmarks),
                "regressions": 0,
                "improvements": 0,
                "unchanged": 0,
                "new_tests": 0,
                "removed_tests": 0
            },
            "regressions": [],
            "improvements": [],
            "unchanged": [],
            "new_tests": [],
            "removed_tests": []
        }

        for test_name, current_test in current_benchmarks.items():
            if test_name in baseline_benchmarks:
                baseline_test = baseline_benchmarks[test_name]
                comparison = self._compare_tests(current_test, baseline_test)

                if comparison['status'] == 'regression':
                    results['regressions'].append(comparison)
                elif comparison['status'] == 'improvement':
                    results['improvements'].append(comparison)
                else:
                    results['unchanged'].append(comparison)
            else:
                results['new_tests'].append({
                    'name': test_name,
                    'execution_time_ms': current_test.get('execution_time_ms', 0),
                    'memory_usage_mb': current_test.get('memory_usage_mb', 0)
                })

        # Check for removed tests
        for test_name in baseline_benchmarks:
            if test_name not in current_benchmarks:
                results['removed_tests'].append({
                    'name': test_name,
                    'execution_time_ms': baseline_benchmarks[test_name].get('execution_time_ms', 0),
                    'memory_usage_mb': baseline_benchmarks[test_name].get('memory_usage_mb', 0)
                })

        # Update summary
        results['comparison_summary']['regressions'] = len(results['regressions'])
        results['comparison_summary']['improvements'] = len(results['improvements'])
        results['comparison_summary']['unchanged'] = len(results['unchanged'])
        results['comparison_summary']['new_tests'] = len(results['new_tests'])
        results['comparison_summary']['removed_tests'] = len(results['removed_tests'])

        return results

    def _compare_tests(self, current_test: Dict[str, Any], baseline_test: Dict[str, Any]) -> Dict[str, Any]:
        """Compare individual test results"""
        current_time = current_test.get('execution_time_ms', 0)
        baseline_time = baseline_test.get('execution_time_ms', 0)
        current_memory = current_test.get('memory_usage_mb', 0)
        baseline_memory = baseline_test.get('memory_usage_mb', 0)

        time_change = 0
        memory_change = 0

        if baseline_time > 0:
            time_change = (current_time - baseline_time) / baseline_time

        if baseline_memory > 0:
            memory_change = (current_memory - baseline_memory) / baseline_memory

        status = 'unchanged'
        if time_change > self.threshold:
            status = 'regression'
        elif time_change < -self.threshold:
            status = 'improvement'

        comparison = {
            'name': current_test.get('name', 'Unknown'),
            'status': status,
            'current_time_ms': current_time,
            'baseline_time_ms': baseline_time,
            'time_change_percent': time_change * 100,
            'current_memory_mb': current_memory,
            'baseline_memory_mb': baseline_memory,
            'memory_change_percent': memory_change * 100,
            'threshold_percent': self.threshold * 100
        }

        return comparison

    def check_single_run(self, benchmark_file: str, baseline_times: Dict[str, float]) -> Dict[str, Any]:
        """Check for regressions in a single run against predefined baseline times"""
        data = self.load_benchmark_data(benchmark_file)
        if not data:
            return {"error": "Could not load benchmark data"}

        results = {
            "regressions": [],
            "improvements": [],
            "summary": {
                "total_tests": 0,
                "regressions": 0,
                "improvements": 0,
                "within_threshold": 0
            }
        }

        for benchmark in data.get('benchmarks', []):
            test_name = benchmark.get('name')
            current_time = benchmark.get('execution_time_ms', 0)

            if test_name in baseline_times:
                baseline_time = baseline_times[test_name]
                change = (current_time - baseline_time) / baseline_time

                result = {
                    'name': test_name,
                    'current_time_ms': current_time,
                    'baseline_time_ms': baseline_time,
                    'change_percent': change * 100,
                    'threshold_percent': self.threshold * 100
                }

                if change > self.threshold:
                    result['status'] = 'regression'
                    results['regressions'].append(result)
                elif change < -self.threshold:
                    result['status'] = 'improvement'
                    results['improvements'].append(result)
                else:
                    result['status'] = 'within_threshold'
                    results['summary']['within_threshold'] += 1

        results['summary']['total_tests'] = len(data.get('benchmarks', []))
        results['summary']['regressions'] = len(results['regressions'])
        results['summary']['improvements'] = len(results['improvements'])

        return results

    def generate_report(self, results: Dict[str, Any], output_format: str = 'text') -> str:
        """Generate regression report"""
        if 'error' in results:
            return f"Error: {results['error']}"

        if output_format == 'json':
            return json.dumps(results, indent=2)

        # Text format
        report = []
        report.append("=" * 60)
        report.append("TurboSnail Performance Regression Analysis")
        report.append("=" * 60)

        if 'comparison_summary' in results:
            summary = results['comparison_summary']
            report.append(f"\nComparison Summary:")
            report.append(f"  Total Tests: {summary['total_tests']}")
            report.append(f"  Regressions: {summary['regressions']}")
            report.append(f"  Improvements: {summary['improvements']}")
            report.append(f"  Unchanged: {summary['unchanged']}")
            report.append(f"  New Tests: {summary['new_tests']}")
            report.append(f"  Removed Tests: {summary['removed_tests']}")
        elif 'summary' in results:
            summary = results['summary']
            report.append(f"\nAnalysis Summary:")
            report.append(f"  Total Tests: {summary['total_tests']}")
            report.append(f"  Regressions: {summary['regressions']}")
            report.append(f"  Improvements: {summary['improvements']}")
            report.append(f"  Within Threshold: {summary['within_threshold']}")

        if results['regressions']:
            report.append(f"\n🚨 PERFORMANCE REGRESSIONS DETECTED:")
            report.append(f"Threshold: ±{self.threshold * 100:.1f}%")
            report.append("")
            for regression in results['regressions']:
                name = regression.get('name', 'Unknown')
                change = regression.get('time_change_percent', 0)
                current = regression.get('current_time_ms', 0)
                baseline = regression.get('baseline_time_ms', 0)
                report.append(f"  • {name}: {current:.2f}ms (was {baseline:.2f}ms, {change:+.1f}%)")

        if results['improvements']:
            report.append(f"\n✅ PERFORMANCE IMPROVEMENTS:")
            report.append("")
            for improvement in results['improvements']:
                name = improvement.get('name', 'Unknown')
                change = improvement.get('time_change_percent', 0)
                current = improvement.get('current_time_ms', 0)
                baseline = improvement.get('baseline_time_ms', 0)
                report.append(f"  • {name}: {current:.2f}ms (was {baseline:.2f}ms, {change:+.1f}%)")

        return "\n".join(report)

    def save_baseline(self, benchmark_file: str, baseline_file: str) -> None:
        """Save current results as baseline for future comparisons"""
        data = self.load_benchmark_data(benchmark_file)
        if data:
            with open(baseline_file, 'w') as f:
                json.dump(data, f, indent=2)
            print(f"Baseline saved to {baseline_file}")

def main():
    parser = argparse.ArgumentParser(description='Check for performance regressions in TurboSnail benchmarks')
    parser.add_argument('benchmark_file', help='Current benchmark results JSON file')
    parser.add_argument('--threshold', '-t', type=float, default=0.05,
                       help='Regression threshold (default: 0.05 = 5%)')
    parser.add_argument('--baseline', '-b', help='Baseline benchmark file for comparison')
    parser.add_argument('--output', '-o', help='Output file for results')
    parser.add_argument('--format', '-f', choices=['text', 'json'], default='text',
                       help='Output format (default: text)')
    parser.add_argument('--save-baseline', help='Save current results as baseline to this file')

    args = parser.parse_args()

    checker = PerformanceRegressionChecker(args.threshold)

    if args.save_baseline:
        checker.save_baseline(args.benchmark_file, args.save_baseline)
        return

    if args.baseline:
        results = checker.compare_with_baseline(args.benchmark_file, args.baseline)
    else:
        # Use predefined baseline times for common tests
        baseline_times = {
            'MeshProcessingCoreTest.GeometricUtilities_PointOperations': 0.5,
            'MeshProcessingCoreTest.GeometricUtilities_Transformations': 1.0,
            'SlicingPipelineCoreTest.CompletePipeline_QualityVariations': 50.0,
            'FileFormatIntegrationTest.LoadingPerformance_STL': 10.0,
            'FileFormatIntegrationTest.LoadingPerformance_OBJ': 15.0,
            'EndToEndPipelineTest.CompletePipeline_Performance': 2000.0,
        }
        results = checker.check_single_run(args.benchmark_file, baseline_times)

    report = checker.generate_report(results, args.format)

    if args.output:
        with open(args.output, 'w') as f:
            f.write(report)
        print(f"Regression analysis saved to {args.output}")
    else:
        print(report)

    # Exit with error code if regressions detected
    if results.get('regressions'):
        print(f"\n❌ {len(results['regressions'])} performance regression(s) detected!")
        sys.exit(1)
    else:
        print("\n✅ No performance regressions detected!")
        sys.exit(0)

if __name__ == "__main__":
    main()