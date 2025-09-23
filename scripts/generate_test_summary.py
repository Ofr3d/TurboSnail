#!/usr/bin/env python3
"""
Test Summary Generator for TurboSnail CI/CD

This script aggregates test results from multiple sources and generates
a comprehensive test summary report.
"""

import json
import xml.etree.ElementTree as ET
import os
import sys
from datetime import datetime
from pathlib import Path
from typing import Dict, List, Any, Optional
import dataclasses

@dataclasses.dataclass
class TestResult:
    """Represents a single test result"""
    name: str
    status: str  # 'passed', 'failed', 'skipped', 'error'
    execution_time: float
    error_message: Optional[str] = None
    category: Optional[str] = None

@dataclasses.dataclass
class TestSuite:
    """Represents a test suite"""
    name: str
    tests: List[TestResult]
    total_tests: int
    passed_tests: int
    failed_tests: int
    skipped_tests: int
    error_tests: int
    execution_time: float

class TestSummaryGenerator:
    """Generates comprehensive test summaries from various test result formats"""

    def __init__(self):
        self.test_suites = []
        self.overall_stats = {
            'total_tests': 0,
            'passed_tests': 0,
            'failed_tests': 0,
            'skipped_tests': 0,
            'error_tests': 0,
            'total_time': 0.0,
            'success_rate': 0.0
        }

    def parse_junit_xml(self, file_path: str) -> TestSuite:
        """Parse JUnit XML test results"""
        try:
            tree = ET.parse(file_path)
            root = tree.getroot()

            # Handle different JUnit XML formats
            if root.tag == 'testsuites':
                # Multiple test suites
                test_suites = []
                for suite in root.findall('testsuite'):
                    test_suites.append(self._parse_junit_suite(suite))
                return self._merge_test_suites(test_suites)
            elif root.tag == 'testsuite':
                # Single test suite
                return self._parse_junit_suite(root)
            else:
                print(f"Unknown JUnit XML format in {file_path}")
                return TestSuite("unknown", [], 0, 0, 0, 0, 0, 0.0)

        except Exception as e:
            print(f"Error parsing JUnit XML {file_path}: {e}")
            return TestSuite("error", [], 0, 0, 0, 0, 0, 0.0)

    def _parse_junit_suite(self, suite_elem: ET.Element) -> TestSuite:
        """Parse a single JUnit test suite element"""
        name = suite_elem.get('name', 'unknown')
        total_tests = int(suite_elem.get('tests', 0))
        failed_tests = int(suite_elem.get('failures', 0))
        skipped_tests = int(suite_elem.get('skipped', 0))
        error_tests = int(suite_elem.get('errors', 0))
        execution_time = float(suite_elem.get('time', 0.0))

        passed_tests = total_tests - failed_tests - skipped_tests - error_tests

        tests = []
        for testcase in suite_elem.findall('testcase'):
            test_name = testcase.get('name', 'unknown')
            test_time = float(testcase.get('time', 0.0))
            test_status = 'passed'

            error_message = None
            failure = testcase.find('failure')
            error = testcase.find('error')
            skipped = testcase.find('skipped')

            if failure is not None:
                test_status = 'failed'
                error_message = failure.get('message', '')
            elif error is not None:
                test_status = 'error'
                error_message = error.get('message', '')
            elif skipped is not None:
                test_status = 'skipped'

            test = TestResult(
                name=test_name,
                status=test_status,
                execution_time=test_time,
                error_message=error_message,
                category=name
            )
            tests.append(test)

        return TestSuite(name, tests, total_tests, passed_tests, failed_tests,
                        skipped_tests, error_tests, execution_time)

    def _merge_test_suites(self, suites: List[TestSuite]) -> TestSuite:
        """Merge multiple test suites into one"""
        total_tests = sum(s.total_tests for s in suites)
        passed_tests = sum(s.passed_tests for s in suites)
        failed_tests = sum(s.failed_tests for s in suites)
        skipped_tests = sum(s.skipped_tests for s in suites)
        error_tests = sum(s.error_tests for s in suites)
        total_time = sum(s.execution_time for s in suites)

        all_tests = []
        for suite in suites:
            all_tests.extend(suite.tests)

        return TestSuite("merged", all_tests, total_tests, passed_tests,
                        failed_tests, skipped_tests, error_tests, total_time)

    def parse_json_results(self, file_path: str) -> TestSuite:
        """Parse JSON test results (TurboSnail format)"""
        try:
            with open(file_path, 'r') as f:
                data = json.load(f)

            test_summary = data.get('test_summary', {})
            test_results = data.get('test_results', [])

            total_tests = test_summary.get('total_tests', 0)
            passed_tests = test_summary.get('passed_tests', 0)
            failed_tests = test_summary.get('failed_tests', 0)
            skipped_tests = test_summary.get('skipped_tests', 0)
            error_tests = 0  # Assume no errors in this format
            total_time = test_summary.get('execution_time_seconds', 0.0)

            tests = []
            for test_data in test_results:
                status = 'passed' if test_data.get('status', '').upper() == 'PASSED' else 'failed'
                test = TestResult(
                    name=test_data.get('name', 'unknown'),
                    status=status,
                    execution_time=test_data.get('execution_time_ms', 0.0) / 1000.0,
                    error_message=test_data.get('error_message'),
                    category='json_test'
                )
                tests.append(test)

            return TestSuite("json_results", tests, total_tests, passed_tests,
                            failed_tests, skipped_tests, error_tests, total_time)

        except Exception as e:
            print(f"Error parsing JSON results {file_path}: {e}")
            return TestSuite("error", [], 0, 0, 0, 0, 0, 0.0)

    def add_test_suite(self, suite: TestSuite):
        """Add a test suite to the summary"""
        self.test_suites.append(suite)

    def calculate_overall_stats(self):
        """Calculate overall test statistics"""
        for suite in self.test_suites:
            self.overall_stats['total_tests'] += suite.total_tests
            self.overall_stats['passed_tests'] += suite.passed_tests
            self.overall_stats['failed_tests'] += suite.failed_tests
            self.overall_stats['skipped_tests'] += suite.skipped_tests
            self.overall_stats['error_tests'] += suite.error_tests
            self.overall_stats['total_time'] += suite.execution_time

        run_tests = (self.overall_stats['total_tests'] -
                    self.overall_stats['skipped_tests'])
        if run_tests > 0:
            self.overall_stats['success_rate'] = (
                self.overall_stats['passed_tests'] / run_tests * 100
            )
        else:
            self.overall_stats['success_rate'] = 100.0

    def discover_test_results(self, search_path: str = "."):
        """Discover and parse test result files"""
        search_dir = Path(search_path)

        # Look for JUnit XML files
        for xml_file in search_dir.rglob("*.xml"):
            if any(keyword in xml_file.name.lower() for keyword in ['test', 'result']):
                print(f"Found test results: {xml_file}")
                suite = self.parse_junit_xml(xml_file)
                if suite.total_tests > 0:
                    self.add_test_suite(suite)

        # Look for JSON test results
        for json_file in search_dir.rglob("*.json"):
            if any(keyword in json_file.name.lower() for keyword in ['test', 'result']):
                print(f"Found test results: {json_file}")
                suite = self.parse_json_results(json_file)
                if suite.total_tests > 0:
                    self.add_test_suite(suite)

        self.calculate_overall_stats()

    def generate_html_report(self) -> str:
        """Generate HTML test summary report"""
        report = f"""
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>TurboSnail Test Summary</title>
    <style>
        body {{
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            margin: 0;
            padding: 20px;
            background-color: #f5f5f5;
        }}
        .container {{
            max-width: 1200px;
            margin: 0 auto;
            background: white;
            border-radius: 8px;
            box-shadow: 0 2px 10px rgba(0,0,0,0.1);
            padding: 30px;
        }}
        .header {{
            text-align: center;
            border-bottom: 2px solid #007acc;
            padding-bottom: 20px;
            margin-bottom: 30px;
        }}
        .header h1 {{
            color: #007acc;
            margin: 0;
            font-size: 2.5em;
        }}
        .header .subtitle {{
            color: #666;
            font-size: 1.1em;
            margin-top: 5px;
        }}
        .summary {{
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(200px, 1fr));
            gap: 20px;
            margin-bottom: 30px;
        }}
        .stat-card {{
            background: #f8f9fa;
            padding: 20px;
            border-radius: 8px;
            text-align: center;
            border-left: 4px solid #007acc;
        }}
        .stat-card h3 {{
            margin: 0 0 10px 0;
            color: #333;
            font-size: 0.9em;
            text-transform: uppercase;
            letter-spacing: 1px;
        }}
        .stat-card .value {{
            font-size: 2em;
            font-weight: bold;
            color: #007acc;
        }}
        .stat-card.passed {{ border-left-color: #28a745; }}
        .stat-card.passed .value {{ color: #28a745; }}
        .stat-card.failed {{ border-left-color: #dc3545; }}
        .stat-card.failed .value {{ color: #dc3545; }}
        .stat-card.skipped {{ border-left-color: #ffc107; }}
        .stat-card.skipped .value {{ color: #ffc107; }}
        .stat-card.error {{ border-left-color: #fd7e14; }}
        .stat-card.error .value {{ color: #fd7e14; }}
        .test-suite {{
            margin-bottom: 30px;
            border: 1px solid #ddd;
            border-radius: 8px;
            overflow: hidden;
        }}
        .suite-header {{
            background: #007acc;
            color: white;
            padding: 15px 20px;
            font-weight: bold;
            display: flex;
            justify-content: space-between;
            align-items: center;
        }}
        .suite-header.failed {{ background: #dc3545; }}
        .suite-header.error {{ background: #fd7e14; }}
        .test-list {{
            max-height: 400px;
            overflow-y: auto;
        }}
        .test-item {{
            padding: 12px 20px;
            border-bottom: 1px solid #eee;
            display: flex;
            justify-content: space-between;
            align-items: center;
        }}
        .test-item:last-child {{
            border-bottom: none;
        }}
        .test-item.failed {{ background: #fff5f5; }}
        .test-item.error {{ background: #fef9e7; }}
        .test-item.skipped {{ background: #f9f9f9; }}
        .test-name {{
            font-family: 'Consolas', 'Monaco', monospace;
            font-size: 0.9em;
        }}
        .test-status {{
            padding: 4px 8px;
            border-radius: 4px;
            font-size: 0.8em;
            font-weight: bold;
            text-transform: uppercase;
        }}
        .status-passed {{ background: #d4edda; color: #155724; }}
        .status-failed {{ background: #f8d7da; color: #721c24; }}
        .status-error {{ background: #fff3cd; color: #856404; }}
        .status-skipped {{ background: #e2e3e5; color: #383d41; }}
        .error-message {{
            font-family: 'Consolas', 'Monaco', monospace;
            font-size: 0.8em;
            color: #dc3545;
            margin-top: 5px;
            background: #f8f9fa;
            padding: 8px;
            border-radius: 4px;
            border-left: 3px solid #dc3545;
        }}
        .footer {{
            text-align: center;
            margin-top: 30px;
            padding-top: 20px;
            border-top: 1px solid #ddd;
            color: #666;
            font-size: 0.9em;
        }}
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <h1>🧪 TurboSnail Test Summary</h1>
            <div class="subtitle">
                Generated on {datetime.now().strftime('%Y-%m-%d %H:%M:%S UTC')}
            </div>
        </div>

        <div class="summary">
            <div class="stat-card">
                <h3>Total Tests</h3>
                <div class="value">{self.overall_stats['total_tests']}</div>
            </div>
            <div class="stat-card passed">
                <h3>Passed</h3>
                <div class="value">{self.overall_stats['passed_tests']}</div>
            </div>
            <div class="stat-card failed">
                <h3>Failed</h3>
                <div class="value">{self.overall_stats['failed_tests']}</div>
            </div>
            <div class="stat-card skipped">
                <h3>Skipped</h3>
                <div class="value">{self.overall_stats['skipped_tests']}</div>
            </div>
            <div class="stat-card error">
                <h3>Errors</h3>
                <div class="value">{self.overall_stats['error_tests']}</div>
            </div>
            <div class="stat-card">
                <h3>Success Rate</h3>
                <div class="value">{self.overall_stats['success_rate']:.1f}%</div>
            </div>
            <div class="stat-card">
                <h3>Total Time</h3>
                <div class="value">{self.overall_stats['total_time']:.1f}s</div>
            </div>
        </div>
"""

        # Add test suite details
        for suite in self.test_suites:
            if suite.total_tests == 0:
                continue

            suite_class = "failed" if suite.failed_tests > 0 or suite.error_tests > 0 else ""
            if suite.error_tests > 0:
                suite_class = "error"

            report += f"""
        <div class="test-suite">
            <div class="suite-header {suite_class}">
                <span>{suite.name}</span>
                <span>
                    {suite.passed_tests} passed,
                    {suite.failed_tests} failed,
                    {suite.skipped_tests} skipped,
                    {suite.error_tests} errors
                    ({suite.execution_time:.2f}s)
                </span>
            </div>
            <div class="test-list">
"""

            # Add test items
            for test in suite.tests:
                status_class = f"status-{test.status}"
                report += f"""
                <div class="test-item {test.status}">
                    <div>
                        <div class="test-name">{test.name}</div>
                        {f'<div class="error-message">{test.error_message}</div>' if test.error_message else ''}
                    </div>
                    <div>
                        <span class="test-status {status_class}">{test.status}</span>
                        <span style="margin-left: 10px; color: #666; font-size: 0.8em;">
                            {test.execution_time:.3f}s
                        </span>
                    </div>
                </div>
"""

            report += """
            </div>
        </div>
"""

        report += """
        <div class="footer">
            <p>TurboSnail Automated Test Suite</p>
            <p>Report generated by CI/CD pipeline</p>
        </div>
    </div>
</body>
</html>
"""
        return report

    def save_report(self, filename: str = "test_summary.html"):
        """Save the test summary report"""
        report = self.generate_html_report()
        with open(filename, 'w', encoding='utf-8') as f:
            f.write(report)
        print(f"Test summary saved to {filename}")

    def should_fail_ci(self) -> bool:
        """Determine if CI should fail based on test results"""
        return (self.overall_stats['failed_tests'] > 0 or
                self.overall_stats['error_tests'] > 0)

def main():
    import argparse

    parser = argparse.ArgumentParser(description='Generate TurboSnail test summary')
    parser.add_argument('--search-path', '-s', default='.',
                       help='Path to search for test result files')
    parser.add_argument('--output', '-o', default='test_summary.html',
                       help='Output HTML file name')
    parser.add_argument('--ci', action='store_true',
                       help='Check if CI should fail and exit with appropriate code')

    args = parser.parse_args()

    # Generate test summary
    generator = TestSummaryGenerator()
    generator.discover_test_results(args.search_path)

    # Save report
    generator.save_report(args.output)

    # Print summary to console
    print(f"\n🧪 Test Summary:")
    print(f"  Total Tests: {generator.overall_stats['total_tests']}")
    print(f"  Passed: {generator.overall_stats['passed_tests']}")
    print(f"  Failed: {generator.overall_stats['failed_tests']}")
    print(f"  Skipped: {generator.overall_stats['skipped_tests']}")
    print(f"  Errors: {generator.overall_stats['error_tests']}")
    print(f"  Success Rate: {generator.overall_stats['success_rate']:.1f}%")
    print(f"  Total Time: {generator.overall_stats['total_time']:.1f}s")

    # Check CI status
    if args.ci:
        if generator.should_fail_ci():
            print(f"\n❌ CI FAILED: {generator.overall_stats['failed_tests']} failed tests")
            sys.exit(1)
        else:
            print(f"\n✅ CI PASSED: All tests passed")
            sys.exit(0)

if __name__ == "__main__":
    main()