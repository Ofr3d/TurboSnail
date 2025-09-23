#!/usr/bin/env python3
"""
Enhanced Test Coverage Report Generator for TurboSnail

This script generates comprehensive coverage reports including:
- Code coverage analysis
- Test coverage metrics
- Module coverage breakdown
- Coverage trends and recommendations
"""

import json
import xml.etree.ElementTree as ET
import os
import sys
from datetime import datetime
from pathlib import Path
from typing import Dict, List, Any, Optional, Tuple
import dataclasses

@dataclasses.dataclass
class CoverageData:
    """Represents coverage data for a file or function"""
    name: str
    line_count: int
    covered_lines: int
    coverage_percent: float
    function_count: int = 0
    covered_functions: int = 0
    branch_count: int = 0
    covered_branches: int = 0

@dataclasses.dataclass
class ModuleCoverage:
    """Represents coverage data for a module"""
    name: str
    files: List[CoverageData]
    total_lines: int
    covered_lines: int
    coverage_percent: float
    total_functions: int
    covered_functions: int
    total_branches: int
    covered_branches: int

class CoverageAnalyzer:
    """Analyzes test coverage data and generates reports"""

    def __init__(self):
        self.modules = {}
        self.overall_stats = {
            'total_lines': 0,
            'covered_lines': 0,
            'coverage_percent': 0.0,
            'total_functions': 0,
            'covered_functions': 0,
            'total_branches': 0,
            'covered_branches': 0,
            'total_files': 0,
            'covered_files': 0
        }
        self.coverage_thresholds = {
            'excellent': 90.0,
            'good': 80.0,
            'acceptable': 70.0,
            'poor': 60.0
        }

    def parse_lcov_info(self, file_path: str) -> Dict[str, CoverageData]:
        """Parse LCOV coverage info file"""
        try:
            with open(file_path, 'r') as f:
                content = f.read()

        except FileNotFoundError:
            print(f"Warning: Coverage file {file_path} not found")
            return {}

        # Parse LCOV format
        files_data = {}
        current_file = None
        current_lines = {}

        for line in content.split('\n'):
            line = line.strip()

            if line.startswith('SF:'):
                current_file = line[3:]
                current_lines = {}
            elif line.startswith('end_of_record'):
                if current_file and current_lines:
                    files_data[current_file] = current_lines
                current_file = None
                current_lines = {}
            elif line.startswith('DA:'):
                parts = line[3:].split(',')
                if len(parts) == 2:
                    line_num = int(parts[0])
                    hit_count = int(parts[1])
                    current_lines[line_num] = hit_count

        # Convert to CoverageData objects
        coverage_data = {}
        for file_path, line_hits in files_data.items():
            total_lines = len(line_hits)
            covered_lines = sum(1 for hits in line_hits.values() if hits > 0)
            coverage_percent = (covered_lines / total_lines * 100.0) if total_lines > 0 else 0.0

            coverage_data[file_path] = CoverageData(
                name=file_path,
                line_count=total_lines,
                covered_lines=covered_lines,
                coverage_percent=coverage_percent
            )

        return coverage_data

    def parse_cobertura_xml(self, file_path: str) -> Dict[str, CoverageData]:
        """Parse Cobertura XML coverage report"""
        try:
            tree = ET.parse(file_path)
            root = tree.get_root()
        except Exception as e:
            print(f"Error parsing Cobertura XML {file_path}: {e}")
            return {}

        coverage_data = {}
        coverage_elem = root.find('coverage')

        if coverage_elem is None:
            return {}

        for package in coverage_elem.findall('.//package'):
            package_name = package.get('name', '')

            for classes in package.findall('.//classes'):
                for class_elem in classes.findall('class'):
                    class_name = class_elem.get('name', '')
                    file_path = class_elem.get('filename', '')

                    total_lines = int(class_elem.get('line-rate', '0').split('.')[1])  # Simplified
                    covered_lines = int(float(class_elem.get('line-rate', '0')) * total_lines)

                    coverage_percent = float(class_elem.get('line-rate', '0')) * 100.0

                    coverage_data[file_path] = CoverageData(
                        name=f"{package_name}.{class_name}",
                        line_count=total_lines,
                        covered_lines=covered_lines,
                        coverage_percent=coverage_percent
                    )

        return coverage_data

    def categorize_file_by_module(self, file_path: str) -> str:
        """Categorize file by TurboSnail module"""
        path_lower = file_path.lower()

        if 'engine' in path_lower or 'geometry' in path_lower:
            return 'Engine'
        elif 'input' in path_lower or 'loader' in path_lower:
            return 'Input'
        elif 'output' in path_lower or 'gcode' in path_lower:
            return 'Output'
        elif 'config' in path_lower or 'settings' in path_lower:
            return 'Config'
        elif 'utils' in path_lower or 'logging' in path_lower:
            return 'Utils'
        elif 'ui' in path_lower or 'gui' in path_lower:
            return 'UI'
        elif 'test' in path_lower:
            return 'Tests'
        else:
            return 'Other'

    def organize_by_modules(self, coverage_data: Dict[str, CoverageData]) -> Dict[str, ModuleCoverage]:
        """Organize coverage data by modules"""
        modules = {}

        for file_path, file_coverage in coverage_data.items():
            module_name = self.categorize_file_by_module(file_path)

            if module_name not in modules:
                modules[module_name] = ModuleCoverage(
                    name=module_name,
                    files=[],
                    total_lines=0,
                    covered_lines=0,
                    coverage_percent=0.0,
                    total_functions=0,
                    covered_functions=0,
                    total_branches=0,
                    covered_branches=0
                )

            modules[module_name].files.append(file_coverage)

        # Calculate module statistics
        for module in modules.values():
            module.total_lines = sum(f.line_count for f in module.files)
            module.covered_lines = sum(f.covered_lines for f in module.files)
            module.coverage_percent = (module.covered_lines / module.total_lines * 100.0) if module.total_lines > 0 else 0.0
            module.total_functions = sum(f.function_count for f in module.files)
            module.covered_functions = sum(f.covered_functions for f in module.files)
            module.total_branches = sum(f.branch_count for f in module.files)
            module.covered_branches = sum(f.covered_branches for f in module.files)

        return modules

    def calculate_overall_stats(self, modules: Dict[str, ModuleCoverage]):
        """Calculate overall coverage statistics"""
        for module in modules.values():
            self.overall_stats['total_lines'] += module.total_lines
            self.overall_stats['covered_lines'] += module.covered_lines
            self.overall_stats['total_functions'] += module.total_functions
            self.overall_stats['covered_functions'] += module.covered_functions
            self.overall_stats['total_branches'] += module.total_branches
            self.overall_stats['covered_branches'] += module.covered_branches
            self.overall_stats['total_files'] += len(module.files)

        # Calculate coverage percentage
        if self.overall_stats['total_lines'] > 0:
            self.overall_stats['coverage_percent'] = (
                self.overall_stats['covered_lines'] / self.overall_stats['total_lines'] * 100.0
            )

        # Calculate covered files (files with > 70% coverage)
        for module in modules.values():
            for file in module.files:
                if file.coverage_percent >= 70.0:
                    self.overall_stats['covered_files'] += 1

    def get_coverage_grade(self, coverage_percent: float) -> str:
        """Get coverage grade based on percentage"""
        if coverage_percent >= self.coverage_thresholds['excellent']:
            return "Excellent"
        elif coverage_percent >= self.coverage_thresholds['good']:
            return "Good"
        elif coverage_percent >= self.coverage_thresholds['acceptable']:
            return "Acceptable"
        elif coverage_percent >= self.coverage_thresholds['poor']:
            return "Poor"
        else:
            return "Critical"

    def get_coverage_color(self, coverage_percent: float) -> str:
        """Get color code for coverage percentage"""
        if coverage_percent >= self.coverage_thresholds['excellent']:
            return "#28a745"  # Green
        elif coverage_percent >= self.coverage_thresholds['good']:
            return "#17a2b8"  # Blue
        elif coverage_percent >= self.coverage_thresholds['acceptable']:
            return "#ffc107"  # Yellow
        elif coverage_percent >= self.coverage_thresholds['poor']:
            return "#fd7e14"  # Orange
        else:
            return "#dc3545"  # Red

    def generate_recommendations(self) -> List[str]:
        """Generate coverage improvement recommendations"""
        recommendations = []

        overall_grade = self.get_coverage_grade(self.overall_stats['coverage_percent'])

        if self.overall_stats['coverage_percent'] < 70.0:
            recommendations.append("🔴 Overall coverage is below 70%. Focus on increasing test coverage across all modules.")
        elif self.overall_stats['coverage_percent'] < 80.0:
            recommendations.append("🟡 Overall coverage is acceptable but could be improved. Target 80%+ coverage.")

        # Module-specific recommendations
        for module_name, module in self.modules.items():
            if module.coverage_percent < 50.0:
                recommendations.append(f"🚨 {module_name} module has very low coverage ({module.coverage_percent:.1f}%). This requires immediate attention.")
            elif module.coverage_percent < 70.0:
                recommendations.append(f"⚠️ {module_name} module needs more test coverage ({module.coverage_percent:.1f}%).")

        # Check for uncovered files
        uncovered_files = []
        for module_name, module in self.modules.items():
            for file in module.files:
                if file.coverage_percent < 10.0:
                    uncovered_files.append(f"{module_name}/{file.name}")

        if uncovered_files:
            recommendations.append(f"📋 Found {len(uncovered_files)} files with minimal coverage. Consider adding tests for these.")

        # Function coverage recommendations
        if self.overall_stats['total_functions'] > 0:
            function_coverage = (self.overall_stats['covered_functions'] / self.overall_stats['total_functions'] * 100.0)
            if function_coverage < 80.0:
                recommendations.append(f"🔧 Function coverage is {function_coverage:.1f}%. Add more unit tests for individual functions.")

        return recommendations

    def generate_html_report(self) -> str:
        """Generate comprehensive HTML coverage report"""
        report = f"""
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>TurboSnail Coverage Report</title>
    <style>
        body {{
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            margin: 0;
            padding: 20px;
            background-color: #f8f9fa;
        }}
        .container {{
            max-width: 1400px;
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
        .coverage-summary {{
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(200px, 1fr));
            gap: 20px;
            margin-bottom: 30px;
        }}
        .summary-card {{
            background: #f8f9fa;
            padding: 20px;
            border-radius: 8px;
            text-align: center;
            border-left: 4px solid #007acc;
        }}
        .summary-card h3 {{
            margin: 0 0 10px 0;
            color: #333;
            font-size: 0.9em;
            text-transform: uppercase;
            letter-spacing: 1px;
        }}
        .summary-card .value {{
            font-size: 2em;
            font-weight: bold;
            color: #007acc;
        }}
        .coverage-bar {{
            width: 100%;
            height: 20px;
            background: #e9ecef;
            border-radius: 10px;
            overflow: hidden;
            margin: 10px 0;
        }}
        .coverage-fill {{
            height: 100%;
            background: linear-gradient(90deg, #dc3545, #fd7e14, #ffc107, #28a745);
            transition: width 0.3s ease;
        }}
        .module-section {{
            margin-bottom: 30px;
            border: 1px solid #ddd;
            border-radius: 8px;
            overflow: hidden;
        }}
        .module-header {{
            background: #007acc;
            color: white;
            padding: 15px 20px;
            font-weight: bold;
            display: flex;
            justify-content: space-between;
            align-items: center;
        }}
        .module-header.low {{ background: #dc3545; }}
        .module-header.medium {{ background: #fd7e14; }}
        .module-header.good {{ background: #28a745; }}
        .file-list {{
            max-height: 300px;
            overflow-y: auto;
        }}
        .file-item {{
            padding: 12px 20px;
            border-bottom: 1px solid #eee;
            display: flex;
            justify-content: space-between;
            align-items: center;
        }}
        .file-item:last-child {{
            border-bottom: none;
        }}
        .file-name {{
            font-family: 'Consolas', 'Monaco', monospace;
            font-size: 0.9em;
            flex-grow: 1;
            margin-right: 20px;
        }}
        .coverage-badge {{
            padding: 4px 12px;
            border-radius: 20px;
            font-size: 0.8em;
            font-weight: bold;
            color: white;
            min-width: 60px;
            text-align: center;
        }}
        .recommendations {{
            background: #fff3cd;
            border: 1px solid #ffeaa7;
            border-radius: 8px;
            padding: 20px;
            margin-bottom: 30px;
        }}
        .recommendations h3 {{
            color: #856404;
            margin-top: 0;
        }}
        .recommendations ul {{
            margin: 0;
            padding-left: 20px;
        }}
        .recommendations li {{
            margin-bottom: 10px;
            color: #856404;
        }}
        .progress-indicator {{
            display: inline-block;
            width: 10px;
            height: 10px;
            border-radius: 50%;
            margin-right: 5px;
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
            <h1>📊 TurboSnail Coverage Report</h1>
            <div class="subtitle">
                Generated on {datetime.now().strftime('%Y-%m-%d %H:%M:%S UTC')}
            </div>
        </div>

        <div class="coverage-summary">
            <div class="summary-card">
                <h3>Overall Coverage</h3>
                <div class="value">{self.overall_stats['coverage_percent']:.1f}%</div>
                <div class="coverage-bar">
                    <div class="coverage-fill" style="width: {self.overall_stats['coverage_percent']:.1f}%"></div>
                </div>
                <small>Grade: {self.get_coverage_grade(self.overall_stats['coverage_percent'])}</small>
            </div>
            <div class="summary-card">
                <h3>Total Lines</h3>
                <div class="value">{self.overall_stats['total_lines']}</div>
                <small>{self.overall_stats['covered_lines']} covered</small>
            </div>
            <div class="summary-card">
                <h3>Functions</h3>
                <div class="value">{self.overall_stats['total_functions']}</div>
                <small>{self.overall_stats['covered_functions']} covered</small>
            </div>
            <div class="summary-card">
                <h3>Test Files</h3>
                <div class="value">{self.overall_stats['total_files']}</div>
                <small>{self.overall_stats['covered_files']} with >70% coverage</small>
            </div>
        </div>

        <div class="recommendations">
            <h3>🎯 Coverage Improvement Recommendations</h3>
            <ul>
"""

        for rec in self.generate_recommendations():
            report += f"                <li>{rec}</li>\n"

        report += """
            </ul>
        </div>

        <h3>📂 Module Coverage Breakdown</h3>
"""

        # Add module coverage details
        for module_name, module in sorted(self.modules.items()):
            module_class = "low" if module.coverage_percent < 60 else "medium" if module.coverage_percent < 80 else "good"

            report += f"""
        <div class="module-section">
            <div class="module-header {module_class}">
                <span>{module_name} Module</span>
                <span>
                    {module.coverage_percent:.1f}% coverage
                    ({module.covered_lines}/{module.total_lines} lines)
                </span>
            </div>
            <div class="file-list">
"""

            # Sort files by coverage (lowest first)
            sorted_files = sorted(module.files, key=lambda f: f.coverage_percent)

            for file in sorted_files:
                coverage_color = self.get_coverage_color(file.coverage_percent)
                badge_style = f"background-color: {coverage_color};"

                report += f"""
                <div class="file-item">
                    <div class="file-name">{file.name}</div>
                    <div>
                        <span class="coverage-badge" style="{badge_style}">
                            {file.coverage_percent:.1f}%
                        </span>
                        <small style="margin-left: 10px;">
                            {file.covered_lines}/{file.line_count}
                        </small>
                    </div>
                </div>
"""

            report += """
            </div>
        </div>
"""

        report += """
        <div class="footer">
            <p>TurboSnail Coverage Analysis Tool</p>
            <p>Report generated automatically by CI/CD pipeline</p>
        </div>
    </div>
</body>
</html>
"""
        return report

    def analyze_coverage(self, search_path: str = ".") -> Dict[str, Any]:
        """Analyze coverage data from various sources"""
        search_dir = Path(search_path)

        coverage_data = {}

        # Look for LCOV files
        for lcov_file in search_dir.rglob("*.info"):
            print(f"Found LCOV coverage: {lcov_file}")
            lcov_data = self.parse_lcov_info(lcov_file)
            coverage_data.update(lcov_data)

        # Look for Cobertura XML files
        for xml_file in search_dir.rglob("coverage.xml"):
            print(f"Found Cobertura XML: {xml_file}")
            xml_data = self.parse_cobertura_xml(xml_file)
            coverage_data.update(xml_data)

        # Organize by modules
        self.modules = self.organize_by_modules(coverage_data)
        self.calculate_overall_stats(self.modules)

        return {
            'overall_stats': self.overall_stats,
            'modules': {name: {
                'coverage_percent': module.coverage_percent,
                'total_lines': module.total_lines,
                'covered_lines': module.covered_lines,
                'file_count': len(module.files)
            } for name, module in self.modules.items()},
            'recommendations': self.generate_recommendations()
        }

    def save_report(self, filename: str = "coverage_report.html"):
        """Save coverage report to file"""
        report = self.generate_html_report()
        with open(filename, 'w', encoding='utf-8') as f:
            f.write(report)
        print(f"Coverage report saved to {filename}")

    def should_fail_ci(self) -> bool:
        """Determine if CI should fail based on coverage"""
        # Fail if overall coverage is below acceptable threshold
        if self.overall_stats['coverage_percent'] < self.coverage_thresholds['acceptable']:
            return True

        # Fail if any critical module has very low coverage
        critical_modules = ['Engine', 'Input', 'Output', 'Config']
        for module_name in critical_modules:
            if module_name in self.modules:
                module = self.modules[module_name]
                if module.coverage_percent < 50.0:
                    return True

        return False

def main():
    import argparse

    parser = argparse.ArgumentParser(description='Generate TurboSnail coverage report')
    parser.add_argument('--search-path', '-s', default='.',
                       help='Path to search for coverage files')
    parser.add_argument('--output', '-o', default='coverage_report.html',
                       help='Output HTML file name')
    parser.add_argument('--ci', action='store_true',
                       help='Check if CI should fail and exit with appropriate code')
    parser.add_argument('--threshold', '-t', type=float, default=70.0,
                       help='Coverage threshold percentage (default: 70.0)')

    args = parser.parse_args()

    # Analyze coverage
    analyzer = CoverageAnalyzer()
    analyzer.coverage_thresholds['acceptable'] = args.threshold

    results = analyzer.analyze_coverage(args.search_path)

    # Save report
    analyzer.save_report(args.output)

    # Print summary to console
    print(f"\n📊 Coverage Summary:")
    print(f"  Overall Coverage: {analyzer.overall_stats['coverage_percent']:.1f}%")
    print(f"  Grade: {analyzer.get_coverage_grade(analyzer.overall_stats['coverage_percent'])}")
    print(f"  Total Lines: {analyzer.overall_stats['total_lines']}")
    print(f"  Covered Lines: {analyzer.overall_stats['covered_lines']}")
    print(f"  Total Files: {analyzer.overall_stats['total_files']}")

    print(f"\n📂 Module Coverage:")
    for module_name, module in analyzer.modules.items():
        print(f"  {module_name}: {module.coverage_percent:.1f}% ({module.covered_lines}/{module.total_lines})")

    print(f"\n🎯 Recommendations:")
    for rec in analyzer.generate_recommendations():
        print(f"  {rec}")

    # Check CI status
    if args.ci:
        if analyzer.should_fail_ci():
            print(f"\n❌ CI FAILED: Coverage below threshold ({args.threshold}%)")
            sys.exit(1)
        else:
            print(f"\n✅ CI PASSED: Coverage meets requirements")
            sys.exit(0)

if __name__ == "__main__":
    main()