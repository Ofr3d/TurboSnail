#!/usr/bin/env python3
"""
Quality gate automation for TurboSnail CI/CD pipeline.
Implements automated quality checks and gates.
"""

import os
import sys
import json
import xml.etree.ElementTree as ET
from pathlib import Path
from typing import Dict, List, Optional, Tuple, Any
import subprocess
from datetime import datetime
import re

class QualityGate:
    """Implements quality gate checks for CI/CD pipeline."""

    def __init__(self, build_dir: str = "build"):
        self.build_dir = Path(build_dir)
        self.reports_dir = Path("quality_reports")
        self.reports_dir.mkdir(exist_ok=True)

        # Quality thresholds
        self.thresholds = self._load_thresholds()

    def _load_thresholds(self) -> Dict[str, Any]:
        """Load quality thresholds from configuration."""
        return {
            "code_coverage": {
                "minimum": 80.0,  # 80% coverage required
                "warning": 85.0   # Warning below 85%
            },
            "static_analysis": {
                "max_errors": 0,
                "max_warnings": 10
            },
            "memory_safety": {
                "max_leaks": 0,
                "max_errors": 0
            },
            "thread_safety": {
                "max_races": 0,
                "max_deadlocks": 0
            },
            "performance": {
                "max_regression_percent": 5.0,  # 5% performance regression allowed
                "timeout_seconds": 300
            },
            "security": {
                "max_critical": 0,
                "max_high": 0,
                "max_medium": 5
            },
            "documentation": {
                "minimum_coverage": 70.0
            }
        }

    def check_code_coverage(self) -> Dict[str, Any]:
        """Check code coverage against thresholds."""
        print("Checking code coverage...")

        # Look for coverage reports
        coverage_files = [
            self.build_dir / "coverage_report" / "index.html",
            self.build_dir / "coverage.info",
            self.build_dir / "coverage.xml"
        ]

        coverage_data = None
        for file_path in coverage_files:
            if file_path.exists():
                coverage_data = self._parse_coverage_report(file_path)
                break

        if coverage_data is None:
            return {
                "passed": False,
                "message": "No coverage report found",
                "coverage_percent": 0.0
            }

        coverage_percent = coverage_data.get("line_coverage", 0.0)
        threshold = self.thresholds["code_coverage"]["minimum"]
        warning_threshold = self.thresholds["code_coverage"]["warning"]

        passed = coverage_percent >= threshold
        warning = coverage_percent < warning_threshold

        result = {
            "passed": passed,
            "warning": warning,
            "coverage_percent": coverage_percent,
            "threshold": threshold,
            "warning_threshold": warning_threshold,
            "message": f"Coverage: {coverage_percent:.1f}% (threshold: {threshold}%)"
        }

        if not passed:
            result["message"] += f" ❌ FAILED - below minimum threshold"
        elif warning:
            result["message"] += f" ⚠️ WARNING - below recommended threshold"
        else:
            result["message"] += f" ✅ PASSED"

        return result

    def _parse_coverage_report(self, report_path: Path) -> Dict[str, Any]:
        """Parse coverage report file."""
        if report_path.suffix == ".xml":
            return self._parse_coverage_xml(report_path)
        elif report_path.suffix == ".info":
            return self._parse_coverage_info(report_path)
        elif report_path.suffix == ".html":
            return self._parse_coverage_html(report_path)
        else:
            return {"line_coverage": 0.0}

    def _parse_coverage_xml(self, xml_path: Path) -> Dict[str, Any]:
        """Parse XML coverage report."""
        try:
            tree = ET.parse(xml_path)
            root = tree.getroot()

            # Extract coverage percentage
            coverage_attr = root.get("line-rate", "0")
            coverage_percent = float(coverage_attr) * 100

            return {
                "line_coverage": coverage_percent,
                "branches_covered": int(root.get("branches-covered", "0")),
                "branches_valid": int(root.get("branches-valid", "0"))
            }
        except Exception as e:
            print(f"Error parsing coverage XML: {e}")
            return {"line_coverage": 0.0}

    def _parse_coverage_info(self, info_path: Path) -> Dict[str, Any]:
        """Parse gcov coverage info file."""
        try:
            # This is a simplified parser - in practice you'd use lcov or similar
            with open(info_path, "r") as f:
                content = f.read()

            # Extract coverage percentage from file
            lines = content.split("\n")
            total_lines = 0
            covered_lines = 0

            for line in lines:
                if line.startswith("SF:"):
                    total_lines = 0
                    covered_lines = 0
                elif line.startswith("LF:"):
                    total_lines = int(line.split(":")[1])
                elif line.startswith("LH:"):
                    covered_lines = int(line.split(":")[1])

            if total_lines > 0:
                coverage_percent = (covered_lines / total_lines) * 100
            else:
                coverage_percent = 0.0

            return {"line_coverage": coverage_percent}
        except Exception as e:
            print(f"Error parsing coverage info: {e}")
            return {"line_coverage": 0.0}

    def _parse_coverage_html(self, html_path: Path) -> Dict[str, Any]:
        """Parse HTML coverage report."""
        try:
            with open(html_path, "r") as f:
                content = f.read()

            # Look for coverage percentage in HTML
            match = re.search(r'(\d+\.?\d*)%.*coverage', content, re.IGNORECASE)
            if match:
                return {"line_coverage": float(match.group(1))}
            else:
                return {"line_coverage": 0.0}
        except Exception as e:
            print(f"Error parsing coverage HTML: {e}")
            return {"line_coverage": 0.0}

    def check_static_analysis(self) -> Dict[str, Any]:
        """Check static analysis results."""
        print("Checking static analysis results...")

        # Look for static analysis reports
        analysis_files = [
            self.build_dir / "cppcheck-report.txt",
            self.build_dir / "clang-tidy-report.txt",
            self.build_dir / "static-analysis.xml"
        ]

        total_errors = 0
        total_warnings = 0

        for file_path in analysis_files:
            if file_path.exists():
                errors, warnings = self._parse_static_analysis_report(file_path)
                total_errors += errors
                total_warnings += warnings

        threshold = self.thresholds["static_analysis"]
        passed = total_errors <= threshold["max_errors"] and total_warnings <= threshold["max_warnings"]

        result = {
            "passed": passed,
            "errors": total_errors,
            "warnings": total_warnings,
            "threshold": threshold,
            "message": f"Static analysis: {total_errors} errors, {total_warnings} warnings"
        }

        if not passed:
            result["message"] += f" ❌ FAILED - exceeds thresholds"
        else:
            result["message"] += f" ✅ PASSED"

        return result

    def _parse_static_analysis_report(self, report_path: Path) -> Tuple[int, int]:
        """Parse static analysis report."""
        errors = 0
        warnings = 0

        try:
            with open(report_path, "r") as f:
                content = f.read()

            if report_path.suffix == ".txt":
                # Parse text format
                lines = content.split("\n")
                for line in lines:
                    if "error:" in line.lower():
                        errors += 1
                    elif "warning:" in line.lower():
                        warnings += 1
            elif report_path.suffix == ".xml":
                # Parse XML format
                tree = ET.parse(report_path)
                root = tree.getroot()

                for defect in root.findall(".//defect"):
                    severity = defect.get("severity", "").lower()
                    if severity == "error":
                        errors += 1
                    elif severity == "warning":
                        warnings += 1

        except Exception as e:
            print(f"Error parsing static analysis report: {e}")

        return errors, warnings

    def check_memory_safety(self) -> Dict[str, Any]:
        """Check memory safety test results."""
        print("Checking memory safety...")

        # Look for memory test reports
        memory_reports = [
            self.build_dir / "memory-test-report.xml",
            self.build_dir / "asan-report.txt",
            self.build_dir / "memory-leak-report.txt"
        ]

        total_leaks = 0
        total_errors = 0

        for report_path in memory_reports:
            if report_path.exists():
                leaks, errors = self._parse_memory_report(report_path)
                total_leaks += leaks
                total_errors += errors

        threshold = self.thresholds["memory_safety"]
        passed = total_leaks <= threshold["max_leaks"] and total_errors <= threshold["max_errors"]

        result = {
            "passed": passed,
            "leaks": total_leaks,
            "errors": total_errors,
            "threshold": threshold,
            "message": f"Memory safety: {total_leaks} leaks, {total_errors} errors"
        }

        if not passed:
            result["message"] += f" ❌ FAILED - memory safety violations detected"
        else:
            result["message"] += f" ✅ PASSED"

        return result

    def _parse_memory_report(self, report_path: Path) -> Tuple[int, int]:
        """Parse memory safety report."""
        leaks = 0
        errors = 0

        try:
            with open(report_path, "r") as f:
                content = f.read()

            if "asan-report.txt" in report_path.name:
                # Parse AddressSanitizer report
                if "ERROR: AddressSanitizer" in content:
                    errors += 1
                if "leak" in content.lower():
                    leaks += 1
            elif "memory-leak-report.txt" in report_path.name:
                # Parse memory leak report
                lines = content.split("\n")
                for line in lines:
                    if "leak" in line.lower():
                        leaks += 1
            elif report_path.suffix == ".xml":
                # Parse XML format
                tree = ET.parse(report_path)
                root = tree.getroot()

                for test in root.findall(".//testcase"):
                    failure = test.find("failure")
                    if failure is not None:
                        message = failure.get("message", "").lower()
                        if "leak" in message:
                            leaks += 1
                        else:
                            errors += 1

        except Exception as e:
            print(f"Error parsing memory report: {e}")

        return leaks, errors

    def check_performance_regression(self, baseline_file: str = "baseline_performance.json") -> Dict[str, Any]:
        """Check for performance regressions."""
        print("Checking performance regression...")

        # Look for benchmark results
        benchmark_files = [
            self.build_dir / "benchmark_results.json",
            self.build_dir / "performance-benchmarks.json"
        ]

        current_results = None
        for file_path in benchmark_files:
            if file_path.exists():
                current_results = self._load_benchmark_results(file_path)
                break

        if current_results is None:
            return {
                "passed": True,
                "message": "No benchmark results found - skipping performance check"
            }

        # Load baseline
        baseline_path = Path(baseline_file)
        if not baseline_path.exists():
            return {
                "passed": True,
                "message": "No baseline found - skipping performance regression check"
            }

        baseline_results = self._load_benchmark_results(baseline_path)

        # Compare results
        regression_detected = False
        max_regression = 0.0

        for benchmark_name, current_data in current_results.items():
            if benchmark_name in baseline_results:
                baseline_data = baseline_results[benchmark_name]
                regression = self._calculate_regression(current_data, baseline_data)
                max_regression = max(max_regression, regression)

                if regression > self.thresholds["performance"]["max_regression_percent"]:
                    regression_detected = True

        threshold = self.thresholds["performance"]["max_regression_percent"]
        passed = not regression_detected

        result = {
            "passed": passed,
            "max_regression": max_regression,
            "threshold": threshold,
            "message": f"Performance regression: {max_regression:.2f}% (threshold: {threshold}%)"
        }

        if not passed:
            result["message"] += f" ❌ FAILED - regression detected"
        else:
            result["message"] += f" ✅ PASSED"

        return result

    def _load_benchmark_results(self, file_path: Path) -> Dict[str, Any]:
        """Load benchmark results from JSON file."""
        try:
            with open(file_path, "r") as f:
                return json.load(f)
        except Exception as e:
            print(f"Error loading benchmark results: {e}")
            return {}

    def _calculate_regression(self, current: Dict[str, Any], baseline: Dict[str, Any]) -> float:
        """Calculate performance regression percentage."""
        try:
            current_time = current.get("real_time", 0) or current.get("cpu_time", 0)
            baseline_time = baseline.get("real_time", 0) or baseline.get("cpu_time", 0)

            if baseline_time == 0:
                return 0.0

            regression = ((current_time - baseline_time) / baseline_time) * 100
            return max(0.0, regression)  # Only positive regression
        except Exception as e:
            print(f"Error calculating regression: {e}")
            return 0.0

    def check_security_vulnerabilities(self) -> Dict[str, Any]:
        """Check security vulnerability scan results."""
        print("Checking security vulnerabilities...")

        # Look for security scan reports
        security_reports = [
            self.build_dir / "security-report.json",
            self.build_dir / "snyk-report.json",
            self.build_dir / "trivy-report.json"
        ]

        total_critical = 0
        total_high = 0
        total_medium = 0

        for report_path in security_reports:
            if report_path.exists():
                critical, high, medium = self._parse_security_report(report_path)
                total_critical += critical
                total_high += high
                total_medium += medium

        threshold = self.thresholds["security"]
        passed = (total_critical <= threshold["max_critical"] and
                  total_high <= threshold["max_high"] and
                  total_medium <= threshold["max_medium"])

        result = {
            "passed": passed,
            "critical": total_critical,
            "high": total_high,
            "medium": total_medium,
            "threshold": threshold,
            "message": f"Security: {total_critical} critical, {total_high} high, {total_medium} medium"
        }

        if not passed:
            result["message"] += f" ❌ FAILED - security vulnerabilities detected"
        else:
            result["message"] += f" ✅ PASSED"

        return result

    def _parse_security_report(self, report_path: Path) -> Tuple[int, int, int]:
        """Parse security vulnerability report."""
        critical = 0
        high = 0
        medium = 0

        try:
            with open(report_path, "r") as f:
                content = f.read()

            if report_path.suffix == ".json":
                data = json.loads(content)
                for vulnerability in data.get("vulnerabilities", []):
                    severity = vulnerability.get("severity", "").lower()
                    if severity == "critical":
                        critical += 1
                    elif severity == "high":
                        high += 1
                    elif severity == "medium":
                        medium += 1

        except Exception as e:
            print(f"Error parsing security report: {e}")

        return critical, high, medium

    def run_all_quality_gates(self) -> Dict[str, Any]:
        """Run all quality gate checks."""
        print("Running all quality gate checks...")

        results = {}

        # Run all checks
        results["code_coverage"] = self.check_code_coverage()
        results["static_analysis"] = self.check_static_analysis()
        results["memory_safety"] = self.check_memory_safety()
        results["performance_regression"] = self.check_performance_regression()
        results["security_vulnerabilities"] = self.check_security_vulnerabilities()

        # Overall result
        all_passed = all(check["passed"] for check in results.values())
        has_warnings = any(check.get("warning", False) for check in results.values())

        overall_result = {
            "timestamp": datetime.now().isoformat(),
            "overall_passed": all_passed,
            "has_warnings": has_warnings,
            "checks": results,
            "summary": self._generate_summary(results)
        }

        # Save report
        report_path = self.reports_dir / f"quality-gate-{datetime.now().strftime('%Y%m%d_%H%M%S')}.json"
        with open(report_path, "w") as f:
            json.dump(overall_result, f, indent=2)

        print(f"\nQuality Gate Summary:")
        print(f"Overall: {'✅ PASSED' if all_passed else '❌ FAILED'}")
        if has_warnings:
            print(f"⚠️ Warnings detected")

        for check_name, result in results.items():
            print(f"  {result['message']}")

        print(f"\nReport saved to: {report_path}")

        return overall_result

    def _generate_summary(self, results: Dict[str, Any]) -> str:
        """Generate a summary of quality gate results."""
        passed_count = sum(1 for result in results.values() if result["passed"])
        total_count = len(results)

        if passed_count == total_count:
            return f"All {total_count} quality gates passed"
        else:
            return f"{passed_count}/{total_count} quality gates passed"

def main():
    """Main entry point."""
    import argparse

    parser = argparse.ArgumentParser(description="Run quality gates for TurboSnail")
    parser.add_argument("--build-dir", default="build", help="Build directory")
    parser.add_argument("--baseline", default="baseline_performance.json", help="Baseline performance file")

    args = parser.parse_args()

    gate = QualityGate(args.build_dir)

    try:
        results = gate.run_all_quality_gates()

        if results["overall_passed"]:
            print("Quality gates passed!")
            return 0
        else:
            print("Quality gates failed!")
            return 1

    except Exception as e:
        print(f"Quality gate execution failed: {e}", file=sys.stderr)
        return 1

if __name__ == "__main__":
    sys.exit(main())