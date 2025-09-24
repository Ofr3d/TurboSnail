#!/usr/bin/env python3
"""
TurboSnail Performance Report Generator
Generates comprehensive HTML reports from benchmark results
"""

import json
import html
import os
import sys
from datetime import datetime
from typing import Dict, List, Any
import argparse

class PerformanceReportGenerator:
    """Generates HTML performance reports from benchmark data"""

    def __init__(self, benchmark_file: str):
        self.benchmark_file = benchmark_file
        self.benchmark_data = self._load_benchmark_data()
        self.report_html = ""

    def _load_benchmark_data(self) -> Dict[str, Any]:
        """Load benchmark data from JSON file"""
        try:
            with open(self.benchmark_file, 'r') as f:
                return json.load(f)
        except FileNotFoundError:
            print(f"Error: Benchmark file {self.benchmark_file} not found")
            return {}
        except json.JSONDecodeError as e:
            print(f"Error parsing benchmark JSON: {e}")
            return {}

    def _generate_html_header(self) -> str:
        """Generate HTML header with styling"""
        return """
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>TurboSnail Performance Report</title>
    <style>
        body {
            font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif;
            margin: 0;
            padding: 20px;
            background-color: #f5f5f5;
            color: #333;
        }
        .container {
            max-width: 1200px;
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
            border-bottom: 2px solid #007acc;
        }
        .header h1 {
            color: #007acc;
            margin: 0;
            font-size: 2.5em;
        }
        .header .subtitle {
            color: #666;
            font-size: 1.1em;
            margin-top: 5px;
        }
        .summary {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(200px, 1fr));
            gap: 20px;
            margin: 30px 0;
        }
        .summary-card {
            background: #f8f9fa;
            padding: 20px;
            border-radius: 6px;
            border-left: 4px solid #007acc;
        }
        .summary-card h3 {
            margin: 0 0 10px 0;
            color: #007acc;
            font-size: 1.1em;
        }
        .summary-card .value {
            font-size: 2em;
            font-weight: bold;
            color: #333;
        }
        .summary-card .unit {
            font-size: 0.9em;
            color: #666;
        }
        .benchmark-table {
            width: 100%;
            border-collapse: collapse;
            margin: 20px 0;
        }
        .benchmark-table th,
        .benchmark-table td {
            padding: 12px;
            text-align: left;
            border-bottom: 1px solid #ddd;
        }
        .benchmark-table th {
            background-color: #007acc;
            color: white;
            font-weight: 600;
        }
        .benchmark-table tr:hover {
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
        .performance-chart {
            margin: 30px 0;
            padding: 20px;
            background: #f8f9fa;
            border-radius: 6px;
        }
        .footer {
            margin-top: 40px;
            padding-top: 20px;
            border-top: 1px solid #ddd;
            text-align: center;
            color: #666;
            font-size: 0.9em;
        }
        .regression-warning {
            background-color: #fff3cd;
            border: 1px solid #ffeaa7;
            color: #856404;
            padding: 15px;
            border-radius: 6px;
            margin: 20px 0;
        }
        .improvement-note {
            background-color: #d4edda;
            border: 1px solid #c3e6cb;
            color: #155724;
            padding: 15px;
            border-radius: 6px;
            margin: 20px 0;
        }
    </style>
</head>
<body>
"""

    def _generate_summary_cards(self) -> str:
        """Generate summary cards with key metrics"""
        if not self.benchmark_data:
            return ""

        # Extract key metrics
        total_tests = len(self.benchmark_data.get('benchmarks', []))
        passed_tests = sum(1 for b in self.benchmark_data.get('benchmarks', []) if b.get('success', False))
        failed_tests = total_tests - passed_tests

        # Calculate average performance
        avg_time = 0
        if self.benchmark_data.get('benchmarks'):
            times = [b.get('execution_time_ms', 0) for b in self.benchmark_data['benchmarks']]
            avg_time = sum(times) / len(times) if times else 0

        return f"""
        <div class="summary">
            <div class="summary-card">
                <h3>Total Tests</h3>
                <div class="value">{total_tests}</div>
            </div>
            <div class="summary-card">
                <h3>Passed</h3>
                <div class="value status-pass">{passed_tests}</div>
            </div>
            <div class="summary-card">
                <h3>Failed</h3>
                <div class="value status-fail">{failed_tests}</div>
            </div>
            <div class="summary-card">
                <h3>Avg Time</h3>
                <div class="value">{avg_time:.2f}</div>
                <div class="unit">ms</div>
            </div>
        </div>
        """

    def _generate_benchmark_table(self) -> str:
        """Generate detailed benchmark results table"""
        if not self.benchmark_data or 'benchmarks' not in self.benchmark_data:
            return ""

        html = """
        <h2>Detailed Benchmark Results</h2>
        <table class="benchmark-table">
            <thead>
                <tr>
                    <th>Test Name</th>
                    <th>Status</th>
                    <th>Execution Time (ms)</th>
                    <th>Operations/sec</th>
                    <th>Memory Usage (MB)</th>
                    <th>Notes</th>
                </tr>
            </thead>
            <tbody>
        """

        for benchmark in self.benchmark_data['benchmarks']:
            status_class = "status-pass" if benchmark.get('success', False) else "status-fail"
            status_text = "PASS" if benchmark.get('success', False) else "FAIL"

            execution_time = benchmark.get('execution_time_ms', 0)
            operations_per_sec = benchmark.get('operations_per_second', 0)
            memory_usage = benchmark.get('memory_usage_mb', 0)
            notes = benchmark.get('notes', '')

            html += f"""
                <tr>
                    <td>{html.escape(benchmark.get('name', 'Unknown'))}</td>
                    <td class="{status_class}">{status_text}</td>
                    <td>{execution_time:.3f}</td>
                    <td>{operations_per_sec:.0f}</td>
                    <td>{memory_usage:.2f}</td>
                    <td>{html.escape(notes)}</td>
                </tr>
            """

        html += """
            </tbody>
        </table>
        """

        return html

    def _generate_performance_analysis(self) -> str:
        """Generate performance analysis and recommendations"""
        if not self.benchmark_data:
            return ""

        analysis = []
        benchmarks = self.benchmark_data.get('benchmarks', [])

        if benchmarks:
            # Find slowest tests
            sorted_by_time = sorted(benchmarks, key=lambda x: x.get('execution_time_ms', 0), reverse=True)
            slowest = sorted_by_time[:3]

            analysis.append("<h2>Performance Analysis</h2>")

            if slowest:
                analysis.append("<div class='performance-chart'>")
                analysis.append("<h3>Slowest Tests</h3>")
                analysis.append("<ul>")
                for test in slowest:
                    analysis.append(f"<li>{html.escape(test.get('name', 'Unknown'))}: {test.get('execution_time_ms', 0):.2f}ms</li>")
                analysis.append("</ul>")
                analysis.append("</div>")

            # Memory usage analysis
            high_memory = [b for b in benchmarks if b.get('memory_usage_mb', 0) > 100]
            if high_memory:
                analysis.append("<div class='regression-warning'>")
                analysis.append("<h3>High Memory Usage Detected</h3>")
                analysis.append("<ul>")
                for test in high_memory:
                    analysis.append(f"<li>{html.escape(test.get('name', 'Unknown'))}: {test.get('memory_usage_mb', 0):.2f}MB</li>")
                analysis.append("</ul>")
                analysis.append("</div>")

        return "\n".join(analysis)

    def _generate_footer(self) -> str:
        """Generate HTML footer"""
        timestamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
        return f"""
        <div class="footer">
            <p>Generated on {timestamp}</p>
            <p>TurboSnail Performance Testing Framework</p>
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
                <h1>TurboSnail Performance Report</h1>
                <div class="subtitle">Comprehensive Benchmark Analysis and Performance Metrics</div>
            </div>
        """

        html += self._generate_summary_cards()
        html += self._generate_benchmark_table()
        html += self._generate_performance_analysis()
        html += self._generate_footer()

        return html

    def save_report(self, output_file: str = "performance_report.html") -> None:
        """Save the generated report to file"""
        report_html = self.generate_report()
        try:
            with open(output_file, 'w', encoding='utf-8') as f:
                f.write(report_html)
            print(f"Performance report saved to {output_file}")
        except IOError as e:
            print(f"Error saving report: {e}")

def main():
    parser = argparse.ArgumentParser(description='Generate TurboSnail performance report')
    parser.add_argument('benchmark_file', help='Benchmark results JSON file')
    parser.add_argument('--output', '-o', default='performance_report.html',
                       help='Output HTML file (default: performance_report.html)')

    args = parser.parse_args()

    if not os.path.exists(args.benchmark_file):
        print(f"Error: Benchmark file {args.benchmark_file} not found")
        sys.exit(1)

    generator = PerformanceReportGenerator(args.benchmark_file)
    generator.save_report(args.output)

if __name__ == "__main__":
    main()