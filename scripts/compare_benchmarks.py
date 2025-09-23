#!/usr/bin/env python3
"""
Performance Benchmark Comparison Script

This script compares current benchmark results against baselines to detect
performance regressions in TurboSnail.
"""

import json
import argparse
import sys
import os
from datetime import datetime
from typing import Dict, List, Tuple, Any
import dataclasses

@dataclasses.dataclass
class BenchmarkResult:
    """Represents a single benchmark result"""
    name: str
    real_time: float  # in nanoseconds
    cpu_time: float   # in nanoseconds
    iterations: int
    items_per_second: float

@dataclasses.dataclass
class BenchmarkComparison:
    """Represents comparison between current and baseline results"""
    name: str
    current_time: float
    baseline_time: float
    change_percent: float
    is_regression: bool
    is_improvement: bool
    threshold_percent: float

class PerformanceAnalyzer:
    """Analyzes performance benchmarks and detects regressions"""

    def __init__(self, regression_threshold: float = 10.0):
        self.regression_threshold = regression_threshold
        self.baseline_file = "baseline_performance.json"
        self.current_results = []
        self.baseline_results = []

    def load_benchmark_results(self, file_path: str) -> List[BenchmarkResult]:
        """Load benchmark results from JSON file"""
        try:
            with open(file_path, 'r') as f:
                data = json.load(f)

            results = []
            for benchmark in data['benchmarks']:
                result = BenchmarkResult(
                    name=benchmark['name'],
                    real_time=benchmark.get('real_time', 0),
                    cpu_time=benchmark.get('cpu_time', 0),
                    iterations=benchmark.get('iterations', 0),
                    items_per_second=benchmark.get('items_per_second', 0)
                )
                results.append(result)

            return results
        except FileNotFoundError:
            print(f"Warning: Benchmark file {file_path} not found")
            return []
        except (json.JSONDecodeError, KeyError) as e:
            print(f"Error parsing benchmark file {file_path}: {e}")
            return []

    def save_baseline(self, results: List[BenchmarkResult], baseline_file: str = None):
        """Save results as new baseline"""
        if baseline_file is None:
            baseline_file = self.baseline_file

        baseline_data = {
            'timestamp': datetime.now().isoformat(),
            'version': os.getenv('GITHUB_SHA', 'unknown'),
            'benchmarks': []
        }

        for result in results:
            baseline_data['benchmarks'].append({
                'name': result.name,
                'real_time': result.real_time,
                'cpu_time': result.cpu_time,
                'iterations': result.iterations,
                'items_per_second': result.items_per_second
            })

        with open(baseline_file, 'w') as f:
            json.dump(baseline_data, f, indent=2)

        print(f"Baseline saved to {baseline_file}")

    def compare_results(self, current: List[BenchmarkResult],
                       baseline: List[BenchmarkResult]) -> List[BenchmarkComparison]:
        """Compare current results against baseline"""
        comparisons = []

        # Create lookup for baseline results
        baseline_lookup = {b.name: b for b in baseline}

        for current_result in current:
            if current_result.name in baseline_lookup:
                baseline_result = baseline_lookup[current_result.name]

                # Calculate performance change
                if baseline_result.real_time > 0:
                    change_percent = ((current_result.real_time - baseline_result.real_time) /
                                    baseline_result.real_time) * 100
                else:
                    change_percent = 0.0

                comparison = BenchmarkComparison(
                    name=current_result.name,
                    current_time=current_result.real_time,
                    baseline_time=baseline_result.real_time,
                    change_percent=change_percent,
                    is_regression=change_percent > self.regression_threshold,
                    is_improvement=change_percent < -self.regression_threshold,
                    threshold_percent=self.regression_threshold
                )
                comparisons.append(comparison)
            else:
                # New benchmark, no baseline to compare against
                comparison = BenchmarkComparison(
                    name=current_result.name,
                    current_time=current_result.real_time,
                    baseline_time=0.0,
                    change_percent=0.0,
                    is_regression=False,
                    is_improvement=False,
                    threshold_percent=self.regression_threshold
                )
                comparisons.append(comparison)

        return comparisons

    def generate_report(self, comparisons: List[BenchmarkComparison]) -> str:
        """Generate a detailed performance report"""
        report_lines = []
        report_lines.append("# TurboSnail Performance Analysis Report")
        report_lines.append(f"Generated: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}")
        report_lines.append(f"Regression Threshold: {self.regression_threshold}%")
        report_lines.append("")

        # Summary statistics
        total_comparisons = len(comparisons)
        regressions = sum(1 for c in comparisons if c.is_regression)
        improvements = sum(1 for c in comparisons if c.is_improvement)
        unchanged = total_comparisons - regressions - improvements

        report_lines.append("## Summary")
        report_lines.append(f"- Total Benchmarks: {total_comparisons}")
        report_lines.append(f"- Regressions: {regressions}")
        report_lines.append(f"- Improvements: {improvements}")
        report_lines.append(f"- Unchanged: {unchanged}")
        report_lines.append("")

        # Regressions section
        if regressions > 0:
            report_lines.append("## 🚨 Performance Regressions Detected")
            report_lines.append("")
            for comp in sorted([c for c in comparisons if c.is_regression],
                              key=lambda x: x.change_percent, reverse=True):
                report_lines.append(f"### {comp.name}")
                report_lines.append(f"- **Current**: {comp.current_time/1000000:.2f} ms")
                report_lines.append(f"- **Baseline**: {comp.baseline_time/1000000:.2f} ms")
                report_lines.append(f"- **Change**: +{comp.change_percent:.1f}%")
                report_lines.append("")

        # Improvements section
        if improvements > 0:
            report_lines.append("## 🎉 Performance Improvements")
            report_lines.append("")
            for comp in sorted([c for c in comparisons if c.is_improvement],
                              key=lambda x: x.change_percent):
                report_lines.append(f"### {comp.name}")
                report_lines.append(f"- **Current**: {comp.current_time/1000000:.2f} ms")
                report_lines.append(f"- **Baseline**: {comp.baseline_time/1000000:.2f} ms")
                report_lines.append(f"- **Change**: {comp.change_percent:.1f}%")
                report_lines.append("")

        # Detailed results table
        report_lines.append("## Detailed Results")
        report_lines.append("")
        report_lines.append("| Benchmark | Current (ms) | Baseline (ms) | Change | Status |")
        report_lines.append("|------------|---------------|---------------|--------|---------|")

        for comp in sorted(comparisons, key=lambda x: x.name):
            current_ms = comp.current_time / 1000000
            baseline_ms = comp.baseline_time / 1000000

            if comp.is_regression:
                status = "🚨 REGRESSION"
                change_str = f"+{comp.change_percent:.1f}%"
            elif comp.is_improvement:
                status = "🎉 IMPROVEMENT"
                change_str = f"{comp.change_percent:.1f}%"
            else:
                status = "✅ OK"
                change_str = f"{comp.change_percent:.1f}%"

            if comp.baseline_time == 0:
                change_str = "NEW"
                status = "📊 NEW"

            report_lines.append(f"| {comp.name} | {current_ms:.2f} | {baseline_ms:.2f} | {change_str} | {status} |")

        return "\n".join(report_lines)

    def save_report(self, report: str, filename: str = "performance_report.md"):
        """Save performance report to file"""
        with open(filename, 'w') as f:
            f.write(report)
        print(f"Performance report saved to {filename}")

    def check_ci_failure(self, comparisons: List[BenchmarkComparison]) -> bool:
        """Check if there are regressions that should fail CI"""
        regressions = [c for c in comparisons if c.is_regression]

        if regressions:
            print("❌ Performance regressions detected:")
            for reg in regressions:
                print(f"  - {reg.name}: +{reg.change_percent:.1f}%")
            return True
        else:
            print("✅ No performance regressions detected")
            return False

def main():
    parser = argparse.ArgumentParser(description='Compare TurboSnail performance benchmarks')
    parser.add_argument('current_file', help='Current benchmark results file')
    parser.add_argument('--baseline', '-b', help='Baseline results file (default: baseline_performance.json)')
    parser.add_argument('--threshold', '-t', type=float, default=10.0,
                       help='Regression threshold percentage (default: 10.0)')
    parser.add_argument('--save-baseline', action='store_true',
                       help='Save current results as new baseline')
    parser.add_argument('--output', '-o', default='performance_report.md',
                       help='Output report file (default: performance_report.md)')
    parser.add_argument('--ci', action='store_true',
                       help='Check for CI failures (exit with error code on regressions)')

    args = parser.parse_args()

    # Initialize analyzer
    analyzer = PerformanceAnalyzer(regression_threshold=args.threshold)

    if args.baseline:
        analyzer.baseline_file = args.baseline

    # Load results
    print(f"Loading current results from {args.current_file}")
    current_results = analyzer.load_benchmark_results(args.current_file)

    if not current_results:
        print("Error: No current benchmark results found")
        sys.exit(1)

    print(f"Loading baseline from {analyzer.baseline_file}")
    baseline_results = analyzer.load_benchmark_results(analyzer.baseline_file)

    if args.save_baseline:
        print("Saving current results as new baseline")
        analyzer.save_baseline(current_results)
        sys.exit(0)

    if not baseline_results:
        print("Warning: No baseline results found. Use --save-baseline to create one.")
        sys.exit(1)

    # Compare results
    print("Comparing results...")
    comparisons = analyzer.compare_results(current_results, baseline_results)

    # Generate and save report
    report = analyzer.generate_report(comparisons)
    analyzer.save_report(report, args.output)

    print(f"\nReport generated: {args.output}")

    # Check for CI failures
    if args.ci:
        has_regressions = analyzer.check_ci_failure(comparisons)
        if has_regressions:
            sys.exit(1)

if __name__ == "__main__":
    main()