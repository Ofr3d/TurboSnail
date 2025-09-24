#!/usr/bin/env python3
"""
TurboSnail Release Readiness Checker
Validates that the project is ready for release based on quality metrics
"""

import json
import sys
import os
import argparse
from typing import Dict, List, Any, Optional
from datetime import datetime

class ReleaseReadinessChecker:
    """Checks if the project is ready for release"""

    def __init__(self):
        self.release_criteria = {
            'min_test_coverage': 85.0,
            'min_performance_score': 80.0,
            'min_security_score': 90.0,
            'max_critical_bugs': 0,
            'max_high_priority_bugs': 2,
            'max_build_time_ms': 300000,  # 5 minutes
            'max_memory_usage_mb': 100,  # Peak memory during tests
            'min_quality_score': 85.0
        }

        self.results = {
            'ready_for_release': False,
            'criteria_met': [],
            'criteria_failed': [],
            'warnings': [],
            'recommendations': [],
            'overall_score': 0.0
        }

    def load_qa_results(self, qa_file: str) -> Dict[str, Any]:
        """Load QA results from JSON file"""
        try:
            with open(qa_file, 'r') as f:
                return json.load(f)
        except (FileNotFoundError, json.JSONDecodeError) as e:
            print(f"Error loading QA results: {e}")
            return {}

    def check_release_readiness(self, qa_data: Dict[str, Any]) -> Dict[str, Any]:
        """Check if project meets release criteria"""
        if not qa_data:
            self.results['criteria_failed'].append("No QA data available")
            return self.results

        # Test Coverage Check
        test_coverage = qa_data.get('test_coverage', 0)
        if test_coverage >= self.release_criteria['min_test_coverage']:
            self.results['criteria_met'].append(f"✅ Test coverage: {test_coverage:.1f}% (≥{self.release_criteria['min_test_coverage']}%)")
        else:
            self.results['criteria_failed'].append(f"❌ Test coverage: {test_coverage:.1f}% (<{self.release_criteria['min_test_coverage']}%)")

        # Performance Score Check
        performance_score = qa_data.get('performance_score', 0)
        if performance_score >= self.release_criteria['min_performance_score']:
            self.results['criteria_met'].append(f"✅ Performance score: {performance_score:.1f}% (≥{self.release_criteria['min_performance_score']}%)")
        else:
            self.results['criteria_failed'].append(f"❌ Performance score: {performance_score:.1f}% (<{self.release_criteria['min_performance_score']}%)")

        # Security Score Check
        security_score = qa_data.get('security_score', 0)
        if security_score >= self.release_criteria['min_security_score']:
            self.results['criteria_met'].append(f"✅ Security score: {security_score:.1f}% (≥{self.release_criteria['min_security_score']}%)")
        else:
            self.results['criteria_failed'].append(f"❌ Security score: {security_score:.1f}% (<{self.release_criteria['min_security_score']}%)")

        # Quality Metrics Check
        metrics = qa_data.get('quality_metrics', {})

        # Build Time Check
        build_time = metrics.get('build_time_ms', 0)
        if build_time <= self.release_criteria['max_build_time_ms']:
            self.results['criteria_met'].append(f"✅ Build time: {build_time:.0f}ms (≤{self.release_criteria['max_build_time_ms']}ms)")
        else:
            self.results['warnings'].append(f"⚠️ Build time: {build_time:.0f}ms (> {self.release_criteria['max_build_time_ms']}ms)")

        # Memory Usage Check
        memory_usage = metrics.get('peak_memory_mb', 0)
        if memory_usage <= self.release_criteria['max_memory_usage_mb']:
            self.results['criteria_met'].append(f"✅ Memory usage: {memory_usage:.1f}MB (≤{self.release_criteria['max_memory_usage_mb']}MB)")
        else:
            self.results['warnings'].append(f"⚠️ Memory usage: {memory_usage:.1f}MB (> {self.release_criteria['max_memory_usage_mb']}MB)")

        # Test Success Rate Check
        total_tests = metrics.get('unit_tests_total', 0) + metrics.get('integration_tests_total', 0)
        passed_tests = metrics.get('unit_tests_passed', 0) + metrics.get('integration_tests_passed', 0)
        success_rate = (passed_tests / total_tests * 100) if total_tests > 0 else 0

        if success_rate >= 95:
            self.results['criteria_met'].append(f"✅ Test success rate: {success_rate:.1f}% (≥95%)")
        else:
            self.results['warnings'].append(f"⚠️ Test success rate: {success_rate:.1f}% (<95%)")

        # Overall Quality Score
        overall_score = qa_data.get('overall_quality_score', 0)
        self.results['overall_score'] = overall_score

        if overall_score >= self.release_criteria['min_quality_score']:
            self.results['criteria_met'].append(f"✅ Overall quality score: {overall_score:.1f}% (≥{self.release_criteria['min_quality_score']}%)")
        else:
            self.results['criteria_failed'].append(f"❌ Overall quality score: {overall_score:.1f}% (<{self.release_criteria['min_quality_score']}%)")

        # Determine release readiness
        critical_failures = len(self.results['criteria_failed'])
        warnings = len(self.results['warnings'])

        if critical_failures == 0 and warnings <= 2:
            self.results['ready_for_release'] = True
            if warnings == 0:
                self.results['recommendations'].append("🎉 Project is ready for release with no issues!")
            else:
                self.results['recommendations'].append("✅ Project is ready for release with minor warnings.")
        elif critical_failures == 0:
            self.results['ready_for_release'] = True
            self.results['recommendations'].append("✅ Project is ready for release. Monitor warnings in production.")
        else:
            self.results['ready_for_release'] = False
            self.results['recommendations'].append("❌ Project is NOT ready for release. Critical issues must be resolved.")

        return self.results

    def generate_report(self, results: Dict[str, Any], format: str = 'text') -> str:
        """Generate release readiness report"""
        if format == 'json':
            return json.dumps(results, indent=2)

        # Text format
        report = []
        report.append("=" * 80)
        report.append("TurboSnail Release Readiness Assessment")
        report.append("=" * 80)
        report.append(f"Generated: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}")
        report.append("")

        # Overall Status
        if results['ready_for_release']:
            report.append("🎉 RELEASE STATUS: READY FOR RELEASE")
        else:
            report.append("🚫 RELEASE STATUS: NOT READY FOR RELEASE")
        report.append("")

        # Overall Score
        report.append(f"📊 Overall Quality Score: {results['overall_score']:.1f}%")
        report.append("")

        # Criteria Met
        if results['criteria_met']:
            report.append("✅ CRITERIA MET:")
            for criterion in results['criteria_met']:
                report.append(f"  {criterion}")
            report.append("")

        # Criteria Failed
        if results['criteria_failed']:
            report.append("❌ CRITERIA FAILED:")
            for criterion in results['criteria_failed']:
                report.append(f"  {criterion}")
            report.append("")

        # Warnings
        if results['warnings']:
            report.append("⚠️ WARNINGS:")
            for warning in results['warnings']:
                report.append(f"  {warning}")
            report.append("")

        # Recommendations
        if results['recommendations']:
            report.append("💡 RECOMMENDATIONS:")
            for rec in results['recommendations']:
                report.append(f"  {rec}")
            report.append("")

        # Release Criteria Summary
        report.append("📋 RELEASE CRITERIA:")
        for criterion, value in self.release_criteria.items():
            if isinstance(value, float):
                report.append(f"  {criterion.replace('_', ' ').title()}: ≥{value}%")
            else:
                report.append(f"  {criterion.replace('_', ' ').title()}: ≤{value}")

        return "\n".join(report)

    def generate_html_report(self, results: Dict[str, Any]) -> str:
        """Generate HTML release readiness report"""
        html = f"""
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>TurboSnail Release Readiness Report</title>
    <style>
        body {{
            font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif;
            margin: 0;
            padding: 20px;
            background-color: #f5f5f5;
            color: #333;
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
            margin-bottom: 30px;
            padding-bottom: 20px;
            border-bottom: 2px solid {self._get_status_color(results)};
        }}
        .header h1 {{
            color: {self._get_status_color(results)};
            margin: 0;
            font-size: 2.5em;
        }}
        .status-card {{
            background: {self._get_status_bg_color(results)};
            border: 1px solid {self._get_status_border_color(results)};
            border-radius: 8px;
            padding: 20px;
            margin: 20px 0;
            text-align: center;
        }}
        .status-card h2 {{
            color: {self._get_status_color(results)};
            margin: 0 0 10px 0;
        }}
        .overall-score {{
            font-size: 3em;
            font-weight: bold;
            color: {self._get_status_color(results)};
            text-align: center;
            margin: 20px 0;
        }}
        .criteria-section {{
            margin: 30px 0;
        }}
        .criteria-section h3 {{
            color: #495057;
            border-bottom: 2px solid #dee2e6;
            padding-bottom: 10px;
        }}
        .criteria-item {{
            padding: 10px;
            margin: 5px 0;
            border-radius: 4px;
            background: #f8f9fa;
        }}
        .criteria-met {{
            background: #d4edda;
            border-left: 4px solid #28a745;
        }}
        .criteria-failed {{
            background: #f8d7da;
            border-left: 4px solid #dc3545;
        }}
        .criteria-warning {{
            background: #fff3cd;
            border-left: 4px solid #ffc107;
        }}
        .recommendations {{
            background: #e7f3ff;
            border: 1px solid #b3d9ff;
            border-radius: 6px;
            padding: 20px;
            margin: 30px 0;
        }}
        .recommendations h3 {{
            color: #0066cc;
            margin-top: 0;
        }}
        .footer {{
            margin-top: 40px;
            padding-top: 20px;
            border-top: 1px solid #ddd;
            text-align: center;
            color: #666;
            font-size: 0.9em;
        }}
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <h1>TurboSnail Release Readiness Report</h1>
            <div class="subtitle">Comprehensive Release Assessment and Quality Validation</div>
        </div>
"""

        if results['ready_for_release']:
            html += """
        <div class="status-card">
            <h2>🎉 READY FOR RELEASE</h2>
            <p>The project meets all critical release criteria and is ready for deployment.</p>
        </div>
"""
        else:
            html += """
        <div class="status-card">
            <h2>🚫 NOT READY FOR RELEASE</h2>
            <p>Critical issues must be resolved before the project can be released.</p>
        </div>
"""

        html += f"""
        <div class="overall-score">
            Overall Quality Score: {results['overall_score']:.1f}%
        </div>
"""

        # Criteria Met
        if results['criteria_met']:
            html += """
        <div class="criteria-section">
            <h3>✅ Criteria Met</h3>
"""
            for criterion in results['criteria_met']:
                html += f'<div class="criteria-item criteria-met">{criterion}</div>'
            html += "</div>"

        # Criteria Failed
        if results['criteria_failed']:
            html += """
        <div class="criteria-section">
            <h3>❌ Criteria Failed</h3>
"""
            for criterion in results['criteria_failed']:
                html += f'<div class="criteria-item criteria-failed">{criterion}</div>'
            html += "</div>"

        # Warnings
        if results['warnings']:
            html += """
        <div class="criteria-section">
            <h3>⚠️ Warnings</h3>
"""
            for warning in results['warnings']:
                html += f'<div class="criteria-item criteria-warning">{warning}</div>'
            html += "</div>"

        # Recommendations
        if results['recommendations']:
            html += """
        <div class="recommendations">
            <h3>💡 Recommendations</h3>
            <ul>
"""
            for rec in results['recommendations']:
                html += f'<li>{rec}</li>'
            html += """
            </ul>
        </div>
"""

        html += f"""
        <div class="footer">
            <p>Generated on {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}</p>
            <p>TurboSnail Release Readiness Framework</p>
        </div>
    </div>
</body>
</html>
"""
        return html

    def _get_status_color(self, results: Dict[str, Any]) -> str:
        """Get status color based on readiness"""
        return "#28a745" if results['ready_for_release'] else "#dc3545"

    def _get_status_bg_color(self, results: Dict[str, Any]) -> str:
        """Get status background color"""
        return "#d4edda" if results['ready_for_release'] else "#f8d7da"

    def _get_status_border_color(self, results: Dict[str, Any]) -> str:
        """Get status border color"""
        return "#c3e6cb" if results['ready_for_release'] else "#f5c6cb"

    def save_report(self, results: Dict[str, Any], output_file: str, format: str = 'html') -> None:
        """Save the release readiness report"""
        if format == 'html':
            report = self.generate_html_report(results)
        else:
            report = self.generate_report(results, format)

        try:
            with open(output_file, 'w', encoding='utf-8') as f:
                f.write(report)
            print(f"Release readiness report saved to {output_file}")
        except IOError as e:
            print(f"Error saving report: {e}")

def main():
    parser = argparse.ArgumentParser(description='Check TurboSnail release readiness')
    parser.add_argument('qa_results_file', help='QA results JSON file')
    parser.add_argument('--output', '-o', help='Output file for results')
    parser.add_argument('--format', '-f', choices=['text', 'json', 'html'], default='html',
                       help='Output format (default: html)')
    parser.add_argument('--strict', action='store_true',
                       help='Exit with error code if not ready for release')

    args = parser.parse_args()

    if not os.path.exists(args.qa_results_file):
        print(f"Error: QA results file {args.qa_results_file} not found")
        sys.exit(1)

    checker = ReleaseReadinessChecker()
    qa_data = checker.load_qa_results(args.qa_results_file)
    results = checker.check_release_readiness(qa_data)

    if args.output:
        checker.save_report(results, args.output, args.format)
    else:
        print(checker.generate_report(results))

    # Exit with error code if not ready and strict mode
    if args.strict and not results['ready_for_release']:
        sys.exit(1)
    elif results['ready_for_release']:
        sys.exit(0)
    else:
        sys.exit(1)

if __name__ == "__main__":
    main()