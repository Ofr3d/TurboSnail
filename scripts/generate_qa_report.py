#!/usr/bin/env python3
"""
TurboSnail QA Report Generator
Generates comprehensive HTML reports from quality assurance data
"""

import json
import html
import os
import sys
from datetime import datetime
from typing import Dict, List, Any, Optional
import argparse

class QAReportGenerator:
    """Generates HTML QA reports from quality assurance data"""

    def __init__(self, qa_results_file: str):
        self.qa_results_file = qa_results_file
        self.qa_data = self._load_qa_data()
        self.report_html = ""

    def _load_qa_data(self) -> Dict[str, Any]:
        """Load QA data from JSON file"""
        try:
            with open(self.qa_results_file, 'r') as f:
                return json.load(f)
        except (FileNotFoundError, json.JSONDecodeError) as e:
            print(f"Error loading QA data from {self.qa_results_file}: {e}")
            return {}

    def _generate_html_header(self) -> str:
        """Generate HTML header with styling"""
        return """
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>TurboSnail Quality Assurance Report</title>
    <style>
        body {
            font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif;
            margin: 0;
            padding: 20px;
            background-color: #f5f5f5;
            color: #333;
        }
        .container {
            max-width: 1400px;
            margin: 0 auto;
            background: white;
            border-radius: 8px;
            box-shadow: 0 2px 10px rgba(0,0,0,0.1);
            padding: 30px;
        }
        .header {
            text-align: center;
            margin-bottom: 30px;
            padding-bottom: 20px;
            border-bottom: 2px solid #6f42c1;
        }
        .header h1 {
            color: #6f42c1;
            margin: 0;
            font-size: 2.5em;
        }
        .header .subtitle {
            color: #666;
            font-size: 1.1em;
            margin-top: 5px;
        }
        .qa-overview {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(200px, 1fr));
            gap: 20px;
            margin: 30px 0;
        }
        .qa-card {
            background: #f8f9fa;
            padding: 20px;
            border-radius: 6px;
            border-left: 4px solid #6f42c1;
            text-align: center;
        }
        .qa-card h3 {
            margin: 0 0 10px 0;
            color: #495057;
            font-size: 1.1em;
        }
        .qa-card .value {
            font-size: 2.5em;
            font-weight: bold;
            color: #6f42c1;
        }
        .qa-card .unit {
            color: #6c757d;
            font-size: 0.9em;
        }
        .qa-excellent {
            border-left-color: #28a745;
        }
        .qa-excellent .value {
            color: #28a745;
        }
        .qa-good {
            border-left-color: #17a2b8;
        }
        .qa-good .value {
            color: #17a2b8;
        }
        .qa-warning {
            border-left-color: #ffc107;
        }
        .qa-warning .value {
            color: #ffc107;
        }
        .qa-critical {
            border-left-color: #dc3545;
        }
        .qa-critical .value {
            color: #dc3545;
        }
        .qa-metrics {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(300px, 1fr));
            gap: 20px;
            margin: 30px 0;
        }
        .metric-section {
            background: #f8f9fa;
            border-radius: 6px;
            padding: 20px;
            border: 1px solid #dee2e6;
        }
        .metric-section h3 {
            color: #6f42c1;
            margin-top: 0;
            border-bottom: 2px solid #6f42c1;
            padding-bottom: 10px;
        }
        .metric-item {
            display: flex;
            justify-content: space-between;
            align-items: center;
            padding: 10px 0;
            border-bottom: 1px solid #e9ecef;
        }
        .metric-item:last-child {
            border-bottom: none;
        }
        .metric-name {
            font-weight: 500;
        }
        .metric-value {
            font-weight: bold;
            color: #6f42c1;
        }
        .quality-status {
            margin: 30px 0;
        }
        .status-card {
            background: #e7f3ff;
            border: 1px solid #b3d9ff;
            border-radius: 6px;
            padding: 20px;
            margin: 15px 0;
        }
        .status-card.success {
            background: #d4edda;
            border-color: #c3e6cb;
        }
        .status-card.warning {
            background: #fff3cd;
            border-color: #ffeaa7;
        }
        .status-card.error {
            background: #f8d7da;
            border-color: #f5c6cb;
        }
        .status-card h3 {
            margin-top: 0;
            color: #6f42c1;
        }
        .status-card.success h3 {
            color: #28a745;
        }
        .status-card.warning h3 {
            color: #ffc107;
        }
        .status-card.error h3 {
            color: #dc3545;
        }
        .test-results {
            margin: 30px 0;
        }
        .test-table {
            width: 100%;
            border-collapse: collapse;
            margin: 20px 0;
        }
        .test-table th,
        .test-table td {
            padding: 12px;
            text-align: left;
            border-bottom: 1px solid #ddd;
        }
        .test-table th {
            background-color: #6f42c1;
            color: white;
            font-weight: 600;
        }
        .test-table tr:hover {
            background-color: #f5f5f5;
        }
        .status-pass {
            color: #28a745;
            font-weight: bold;
        }
        .status-fail {
            color: #dc3545;
            font-weight: bold;
        }
        .status-warning {
            color: #ffc107;
            font-weight: bold;
        }
        .recommendations {
            background-color: #f8f9fa;
            border: 1px solid #dee2e6;
            border-radius: 6px;
            padding: 20px;
            margin: 30px 0;
        }
        .recommendations h3 {
            color: #6f42c1;
            margin-top: 0;
        }
        .recommendations ul {
            margin-bottom: 0;
        }
        .recommendations li {
            margin-bottom: 8px;
        }
        .progress-bar {
            width: 100%;
            height: 20px;
            background-color: #e9ecef;
            border-radius: 10px;
            overflow: hidden;
            margin: 5px 0;
        }
        .progress-fill {
            height: 100%;
            background-color: #6f42c1;
            transition: width 0.3s ease;
        }
        .progress-fill.success {
            background-color: #28a745;
        }
        .progress-fill.warning {
            background-color: #ffc107;
        }
        .progress-fill.danger {
            background-color: #dc3545;
        }
        .footer {
            margin-top: 40px;
            padding-top: 20px;
            border-top: 1px solid #ddd;
            text-align: center;
            color: #666;
            font-size: 0.9em;
        }
        .chart-container {
            margin: 20px 0;
            height: 300px;
            background: #f8f9fa;
            border-radius: 6px;
            display: flex;
            align-items: center;
            justify-content: center;
            color: #6c757d;
        }
    </style>
</head>
<body>
"""

    def _get_qa_class(self, score: float) -> str:
        """Get CSS class based on QA score"""
        if score >= 95:
            return "qa-excellent"
        elif score >= 85:
            return "qa-good"
        elif score >= 70:
            return "qa-warning"
        else:
            return "qa-critical"

    def _generate_qa_overview(self) -> str:
        """Generate QA overview cards"""
        if not self.qa_data:
            return ""

        # Extract QA metrics
        overall_score = self.qa_data.get('overall_quality_score', 0)
        test_coverage = self.qa_data.get('test_coverage', 0)
        performance_score = self.qa_data.get('performance_score', 0)
        security_score = self.qa_data.get('security_score', 0)

        overall_class = self._get_qa_class(overall_score)
        coverage_class = self._get_qa_class(test_coverage)
        performance_class = self._get_qa_class(performance_score)
        security_class = self._get_qa_class(security_score)

        return f"""
        <div class="qa-overview">
            <div class="qa-card {overall_class}">
                <h3>Overall Quality</h3>
                <div class="value">{overall_score:.1f}%</div>
                <div class="unit">Quality Score</div>
            </div>
            <div class="qa-card {coverage_class}">
                <h3>Test Coverage</h3>
                <div class="value">{test_coverage:.1f}%</div>
                <div class="unit">Coverage</div>
            </div>
            <div class="qa-card {performance_class}">
                <h3>Performance</h3>
                <div class="value">{performance_score:.1f}%</div>
                <div class="unit">Performance</div>
            </div>
            <div class="qa-card {security_class}">
                <h3>Security</h3>
                <div class="value">{security_score:.1f}%</div>
                <div class="unit">Security</div>
            </div>
        </div>
        """

    def _generate_quality_metrics(self) -> str:
        """Generate detailed quality metrics"""
        if not self.qa_data:
            return ""

        metrics = self.qa_data.get('quality_metrics', {})
        html = '<div class="qa-metrics">'

        # Test Quality
        html += """
        <div class="metric-section">
            <h3>🧪 Test Quality</h3>
        """
        test_metrics = [
            ("Unit Tests", metrics.get('unit_tests_passed', 0), metrics.get('unit_tests_total', 0)),
            ("Integration Tests", metrics.get('integration_tests_passed', 0), metrics.get('integration_tests_total', 0)),
            ("Performance Tests", metrics.get('performance_tests_passed', 0), metrics.get('performance_tests_total', 0)),
            ("Memory Tests", metrics.get('memory_tests_passed', 0), metrics.get('memory_tests_total', 0)),
        ]

        for name, passed, total in test_metrics:
            percentage = (passed / total * 100) if total > 0 else 0
            progress_class = "success" if percentage >= 90 else "warning" if percentage >= 75 else "danger"

            html += f"""
            <div class="metric-item">
                <span class="metric-name">{name}</span>
                <span class="metric-value">{passed}/{total} ({percentage:.1f}%)</span>
            </div>
            <div class="progress-bar">
                <div class="progress-fill {progress_class}" style="width: {percentage}%"></div>
            </div>
            """

        html += "</div>"

        # Code Quality
        html += """
        <div class="metric-section">
            <h3>📝 Code Quality</h3>
        """
        code_metrics = [
            ("Code Coverage", f"{metrics.get('code_coverage', 0):.1f}%"),
            ("Code Complexity", metrics.get('code_complexity', 0)),
            ("Technical Debt", f"{metrics.get('technical_debt', 0):.1f}%"),
            ("Documentation", f"{metrics.get('documentation_coverage', 0):.1f}%"),
        ]

        for name, value in code_metrics:
            html += f"""
            <div class="metric-item">
                <span class="metric-name">{name}</span>
                <span class="metric-value">{value}</span>
            </div>
            """

        html += "</div>"

        # Performance Metrics
        html += """
        <div class="metric-section">
            <h3>⚡ Performance Metrics</h3>
        """
        perf_metrics = [
            ("Build Time", f"{metrics.get('build_time_ms', 0):.0f}ms"),
            ("Test Execution Time", f"{metrics.get('test_execution_time_ms', 0):.0f}ms"),
            ("Memory Usage", f"{metrics.get('peak_memory_mb', 0):.1f}MB"),
            ("Performance Score", f"{metrics.get('performance_score', 0):.1f}%"),
        ]

        for name, value in perf_metrics:
            html += f"""
            <div class="metric-item">
                <span class="metric-name">{name}</span>
                <span class="metric-value">{value}</span>
            </div>
            """

        html += "</div>"

        html += "</div>"
        return html

    def _generate_quality_status(self) -> str:
        """Generate quality status assessment"""
        if not self.qa_data:
            return ""

        overall_score = self.qa_data.get('overall_quality_score', 0)
        status_html = '<div class="quality-status">'

        if overall_score >= 95:
            status_html += """
            <div class="status-card success">
                <h3>✅ Excellent Quality</h3>
                <p>The project demonstrates excellent quality standards with comprehensive testing, high code coverage, and strong performance metrics.</p>
            </div>
            """
        elif overall_score >= 85:
            status_html += """
            <div class="status-card success">
                <h3>✅ Good Quality</h3>
                <p>The project meets good quality standards with solid testing coverage and acceptable performance metrics.</p>
            </div>
            """
        elif overall_score >= 70:
            status_html += """
            <div class="status-card warning">
                <h3>⚠️ Moderate Quality</h3>
                <p>The project shows moderate quality but needs improvement in testing coverage and/or performance metrics.</p>
            </div>
            """
        else:
            status_html += """
            <div class="status-card error">
                <h3>🚨 Poor Quality</h3>
                <p>The project requires significant improvements in testing, performance, and code quality metrics.</p>
            </div>
            """

        status_html += "</div>"
        return status_html

    def _generate_test_results_table(self) -> str:
        """Generate detailed test results table"""
        if not self.qa_data:
            return ""

        test_results = self.qa_data.get('test_results', [])
        if not test_results:
            return ""

        html = """
        <div class="test-results">
            <h2>Test Results Summary</h2>
            <table class="test-table">
                <thead>
                    <tr>
                        <th>Test Category</th>
                        <th>Total Tests</th>
                        <th>Passed</th>
                        <th>Failed</th>
                        <th>Success Rate</th>
                        <th>Status</th>
                    </tr>
                </thead>
                <tbody>
        """

        for result in test_results:
            category = html.escape(result.get('category', 'Unknown'))
            total = result.get('total', 0)
            passed = result.get('passed', 0)
            failed = result.get('failed', 0)
            success_rate = (passed / total * 100) if total > 0 else 0

            status_class = "status-pass" if success_rate >= 95 else "status-warning" if success_rate >= 80 else "status-fail"
            status_text = "PASS" if success_rate >= 95 else "WARN" if success_rate >= 80 else "FAIL"

            html += f"""
                <tr>
                    <td>{category}</td>
                    <td>{total}</td>
                    <td>{passed}</td>
                    <td>{failed}</td>
                    <td>{success_rate:.1f}%</td>
                    <td class="{status_class}">{status_text}</td>
                </tr>
            """

        html += """
                </tbody>
            </table>
        </div>
        """

        return html

    def _generate_recommendations(self) -> str:
        """Generate quality improvement recommendations"""
        if not self.qa_data:
            return ""

        recommendations = self.qa_data.get('recommendations', [])
        if not recommendations:
            return ""

        html = '<div class="recommendations">'
        html += '<h3>🎯 Quality Improvement Recommendations</h3>'
        html += '<ul>'

        for rec in recommendations:
            html += f'<li>{html.escape(rec)}</li>'

        html += '</ul>'
        html += '</div>'

        return html

    def _generate_footer(self) -> str:
        """Generate HTML footer"""
        timestamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
        return f"""
        <div class="footer">
            <p>Generated on {timestamp}</p>
            <p>TurboSnail Quality Assurance Framework</p>
        </div>
    </body>
    </html>
        """

    def generate_report(self) -> str:
        """Generate complete HTML report"""
        html = self._generate_html_header()
        html += """
        <div class="container">
            <div class="header">
                <h1>TurboSnail Quality Assurance Report</h1>
                <div class="subtitle">Comprehensive Quality Analysis and Testing Metrics</div>
            </div>
        """

        html += self._generate_qa_overview()
        html += self._generate_quality_metrics()
        html += self._generate_quality_status()
        html += self._generate_test_results_table()
        html += self._generate_recommendations()
        html += self._generate_footer()

        return html

    def save_report(self, output_file: str = "qa_report.html") -> None:
        """Save the generated report to file"""
        report_html = self.generate_report()
        try:
            with open(output_file, 'w', encoding='utf-8') as f:
                f.write(report_html)
            print(f"QA report saved to {output_file}")
        except IOError as e:
            print(f"Error saving report: {e}")

def main():
    parser = argparse.ArgumentParser(description='Generate TurboSnail QA report')
    parser.add_argument('qa_results_file', help='QA results JSON file')
    parser.add_argument('--output', '-o', default='qa_report.html',
                       help='Output HTML file (default: qa_report.html)')

    args = parser.parse_args()

    if not os.path.exists(args.qa_results_file):
        print(f"Error: QA results file {args.qa_results_file} not found")
        sys.exit(1)

    generator = QAReportGenerator(args.qa_results_file)
    generator.save_report(args.output)

if __name__ == "__main__":
    main()