#!/usr/bin/env python3
"""
Security scanning automation for TurboSnail CI/CD pipeline.
Implements automated security vulnerability scanning and analysis.
"""

import os
import sys
import json
import subprocess
import requests
from pathlib import Path
from typing import Dict, List, Optional, Tuple, Any
from datetime import datetime
import re
import xml.etree.ElementTree as ET

class SecurityScanner:
    """Implements automated security scanning for CI/CD pipeline."""

    def __init__(self, project_dir: str = "."):
        self.project_dir = Path(project_dir)
        self.reports_dir = Path("security_reports")
        self.reports_dir.mkdir(exist_ok=True)

        # Security tools configuration
        self.tools = {
            "codeql": self._scan_with_codeql,
            "cppcheck": self._scan_with_cppcheck,
            "bandit": self._scan_with_bandit,
            "dependency_check": self._scan_with_dependency_check,
            "trivy": self._scan_with_trivy,
            "semgrep": self._scan_with_semgrep
        }

    def scan_all(self, tools: List[str] = None) -> Dict[str, Any]:
        """Run security scans with specified tools."""
        if tools is None:
            tools = ["codeql", "cppcheck", "dependency_check"]

        print(f"Starting security scan with tools: {', '.join(tools)}")

        results = {}
        for tool in tools:
            if tool in self.tools:
                print(f"\nRunning {tool} scan...")
                try:
                    result = self.tools[tool]()
                    results[tool] = result
                except Exception as e:
                    print(f"Error running {tool}: {e}")
                    results[tool] = {
                        "success": False,
                        "error": str(e),
                        "vulnerabilities": []
                    }
            else:
                print(f"Unknown security tool: {tool}")

        # Generate summary report
        summary = self._generate_summary(results)

        # Save report
        report_path = self.reports_dir / f"security-scan-{datetime.now().strftime('%Y%m%d_%H%M%S')}.json"
        with open(report_path, "w") as f:
            json.dump({"scan": summary, "results": results}, f, indent=2)

        print(f"\nSecurity scan completed. Report saved to: {report_path}")
        return summary

    def _scan_with_codeql(self) -> Dict[str, Any]:
        """Run CodeQL security scan."""
        try:
            # Initialize CodeQL database
            cmd = ["codeql", "database", "create", "codeql-db", "--language=cpp"]
            subprocess.run(cmd, check=True, capture_output=True)

            # Run analysis
            cmd = ["codeql", "database", "analyze", "codeql-db", "--format=sarif-latest", "--output=codeql-results.sarif"]
            subprocess.run(cmd, check=True, capture_output=True)

            # Parse results
            vulnerabilities = self._parse_sarif_report(Path("codeql-results.sarif"))

            return {
                "success": True,
                "vulnerabilities": vulnerabilities,
                "report_file": "codeql-results.sarif"
            }

        except subprocess.CalledProcessError as e:
            return {
                "success": False,
                "error": f"CodeQL failed: {e.stderr.decode() if e.stderr else str(e)}",
                "vulnerabilities": []
            }

    def _scan_with_cppcheck(self) -> Dict[str, Any]:
        """Run Cppcheck security scan."""
        try:
            cmd = [
                "cppcheck",
                "--enable=all",
                "--inconclusive",
                "--xml",
                "--xml-version=2",
                str(self.project_dir),
                "--suppress=missingIncludeSystem",
                "--suppress=unusedFunction"
            ]

            result = subprocess.run(cmd, check=True, capture_output=True, text=True)

            # Parse XML output
            vulnerabilities = self._parse_cppcheck_xml(result.stdout)

            return {
                "success": True,
                "vulnerabilities": vulnerabilities,
                "report_file": "cppcheck-results.xml"
            }

        except subprocess.CalledProcessError as e:
            return {
                "success": False,
                "error": f"Cppcheck failed: {e.stderr if e.stderr else str(e)}",
                "vulnerabilities": []
            }

    def _scan_with_bandit(self) -> Dict[str, Any]:
        """Run Bandit security scan for Python files."""
        try:
            python_files = list(self.project_dir.rglob("*.py"))
            if not python_files:
                return {
                    "success": True,
                    "vulnerabilities": [],
                    "message": "No Python files found"
                }

            cmd = [
                "bandit",
                "-r",
                "-f", "json",
                "-o", "bandit-results.json",
                str(self.project_dir)
            ]

            subprocess.run(cmd, check=True, capture_output=True)

            # Parse JSON results
            with open("bandit-results.json", "r") as f:
                bandit_results = json.load(f)

            vulnerabilities = self._parse_bandit_results(bandit_results)

            return {
                "success": True,
                "vulnerabilities": vulnerabilities,
                "report_file": "bandit-results.json"
            }

        except subprocess.CalledProcessError as e:
            return {
                "success": False,
                "error": f"Bandit failed: {e.stderr if e.stderr else str(e)}",
                "vulnerabilities": []
            }

    def _scan_with_dependency_check(self) -> Dict[str, Any]:
        """Run OWASP Dependency Check."""
        try:
            cmd = [
                "dependency-check",
                "--project", "TurboSnail",
                "--scan", str(self.project_dir),
                "--format", "JSON",
                "--out", "dependency-check-results.json"
            ]

            subprocess.run(cmd, check=True, capture_output=True)

            # Parse results
            with open("dependency-check-results.json", "r") as f:
                dep_results = json.load(f)

            vulnerabilities = self._parse_dependency_check_results(dep_results)

            return {
                "success": True,
                "vulnerabilities": vulnerabilities,
                "report_file": "dependency-check-results.json"
            }

        except subprocess.CalledProcessError as e:
            return {
                "success": False,
                "error": f"Dependency check failed: {e.stderr if e.stderr else str(e)}",
                "vulnerabilities": []
            }

    def _scan_with_trivy(self) -> Dict[str, Any]:
        """Run Trivy vulnerability scanner."""
        try:
            # Scan file system
            cmd = [
                "trivy",
                "fs",
                "--format", "json",
                "--output", "trivy-results.json",
                str(self.project_dir)
            ]

            subprocess.run(cmd, check=True, capture_output=True)

            # Parse results
            with open("trivy-results.json", "r") as f:
                trivy_results = json.load(f)

            vulnerabilities = self._parse_trivy_results(trivy_results)

            return {
                "success": True,
                "vulnerabilities": vulnerabilities,
                "report_file": "trivy-results.json"
            }

        except subprocess.CalledProcessError as e:
            return {
                "success": False,
                "error": f"Trivy failed: {e.stderr if e.stderr else str(e)}",
                "vulnerabilities": []
            }

    def _scan_with_semgrep(self) -> Dict[str, Any]:
        """Run Semgrep security scan."""
        try:
            cmd = [
                "semgrep",
                "--config", "auto",
                "--json",
                "--output", "semgrep-results.json",
                str(self.project_dir)
            ]

            subprocess.run(cmd, check=True, capture_output=True)

            # Parse results
            with open("semgrep-results.json", "r") as f:
                semgrep_results = json.load(f)

            vulnerabilities = self._parse_semgrep_results(semgrep_results)

            return {
                "success": True,
                "vulnerabilities": vulnerabilities,
                "report_file": "semgrep-results.json"
            }

        except subprocess.CalledProcessError as e:
            return {
                "success": False,
                "error": f"Semgrep failed: {e.stderr if e.stderr else str(e)}",
                "vulnerabilities": []
            }

    def _parse_sarif_report(self, report_path: Path) -> List[Dict[str, Any]]:
        """Parse SARIF format security report."""
        vulnerabilities = []

        try:
            with open(report_path, "r") as f:
                sarif_data = json.load(f)

            for run in sarif_data.get("runs", []):
                for result in run.get("results", []):
                    rule = result.get("rule", {})
                    severity = self._map_sarif_severity(rule.get("properties", {}).get("severity", "warning"))

                    vulnerability = {
                        "tool": "codeql",
                        "severity": severity,
                        "category": rule.get("fullId", "unknown"),
                        "title": rule.get("name", "Unknown vulnerability"),
                        "description": rule.get("shortDescription", {}).get("text", "No description"),
                        "file": result.get("locations", [{}])[0].get("physicalLocation", {}).get("artifactLocation", {}).get("uri", "unknown"),
                        "line": result.get("locations", [{}])[0].get("physicalLocation", {}).get("region", {}).get("startLine", 0),
                        "cwe": rule.get("properties", {}).get("cwe", []),
                        "remediation": rule.get("help", {}).get("text", "")
                    }

                    vulnerabilities.append(vulnerability)

        except Exception as e:
            print(f"Error parsing SARIF report: {e}")

        return vulnerabilities

    def _parse_cppcheck_xml(self, xml_content: str) -> List[Dict[str, Any]]:
        """Parse Cppcheck XML output."""
        vulnerabilities = []

        try:
            root = ET.fromstring(xml_content)

            for error in root.findall("errors/error"):
                severity = self._map_cppcheck_severity(error.get("severity", "style"))

                vulnerability = {
                    "tool": "cppcheck",
                    "severity": severity,
                    "category": error.get("id", "unknown"),
                    "title": error.get("msg", "Unknown issue"),
                    "description": error.get("verbose", "No description"),
                    "file": error.get("file", "unknown"),
                    "line": int(error.get("line", 0)),
                    "remediation": f"Review Cppcheck documentation for {error.get('id', 'unknown')}"
                }

                vulnerabilities.append(vulnerability)

        except Exception as e:
            print(f"Error parsing Cppcheck XML: {e}")

        return vulnerabilities

    def _parse_bandit_results(self, results: Dict[str, Any]) -> List[Dict[str, Any]]:
        """Parse Bandit security results."""
        vulnerabilities = []

        try:
            for result in results.get("results", []):
                vulnerability = {
                    "tool": "bandit",
                    "severity": self._map_bandit_severity(result.get("issue_severity", "LOW")),
                    "category": result.get("test_id", "unknown"),
                    "title": result.get("test_name", "Unknown issue"),
                    "description": result.get("issue_text", "No description"),
                    "file": result.get("filename", "unknown"),
                    "line": result.get("line_number", 0),
                    "cwe": result.get("cwe", {}).get("link", "").split("/")[-1] if result.get("cwe") else None,
                    "remediation": result.get("issue_confidence", "unknown")
                }

                vulnerabilities.append(vulnerability)

        except Exception as e:
            print(f"Error parsing Bandit results: {e}")

        return vulnerabilities

    def _parse_dependency_check_results(self, results: Dict[str, Any]) -> List[Dict[str, Any]]:
        """Parse OWASP Dependency Check results."""
        vulnerabilities = []

        try:
            for dependency in results.get("dependencies", []):
                for vulnerability in dependency.get("vulnerabilities", []):
                    severity = self._map_cvss_severity(vulnerability.get("cvssv3", {}).get("baseSeverity", "LOW"))

                    vuln = {
                        "tool": "dependency-check",
                        "severity": severity,
                        "category": "dependency",
                        "title": vulnerability.get("name", "Unknown vulnerability"),
                        "description": vulnerability.get("description", "No description"),
                        "file": dependency.get("fileName", "unknown"),
                        "cve": vulnerability.get("name", ""),
                        "cvss_score": vulnerability.get("cvssv3", {}).get("baseScore", 0.0),
                        "remediation": vulnerability.get("remediation", "")
                    }

                    vulnerabilities.append(vuln)

        except Exception as e:
            print(f"Error parsing Dependency Check results: {e}")

        return vulnerabilities

    def _parse_trivy_results(self, results: Dict[str, Any]) -> List[Dict[str, Any]]:
        """Parse Trivy vulnerability scanner results."""
        vulnerabilities = []

        try:
            for result in results.get("Results", []):
                for vulnerability in result.get("Vulnerabilities", []):
                    severity = self._map_trivy_severity(vulnerability.get("Severity", "LOW"))

                    vuln = {
                        "tool": "trivy",
                        "severity": severity,
                        "category": "container/vulnerability",
                        "title": vulnerability.get("Title", "Unknown vulnerability"),
                        "description": vulnerability.get("Description", "No description"),
                        "file": result.get("Target", "unknown"),
                        "cve": vulnerability.get("VulnerabilityID", ""),
                        "cvss_score": vulnerability.get("CVSS", {}).get("nvd", {}).get("V3Score", 0.0),
                        "remediation": vulnerability.get("FixedVersion", "")
                    }

                    vulnerabilities.append(vuln)

        except Exception as e:
            print(f"Error parsing Trivy results: {e}")

        return vulnerabilities

    def _parse_semgrep_results(self, results: Dict[str, Any]) -> List[Dict[str, Any]]:
        """Parse Semgrep results."""
        vulnerabilities = []

        try:
            for result in results.get("results", []):
                severity = self._map_semgrep_severity(result.get("extra", {}).get("severity", "INFO"))

                vuln = {
                    "tool": "semgrep",
                    "severity": severity,
                    "category": result.get("check_id", "unknown"),
                    "title": result.get("message", "Unknown issue"),
                    "description": result.get("extra", {}).get("message", "No description"),
                    "file": result.get("path", "unknown"),
                    "line": result.get("start", {}).get("line", 0),
                    "remediation": result.get("fix", "")
                }

                vulnerabilities.append(vuln)

        except Exception as e:
            print(f"Error parsing Semgrep results: {e}")

        return vulnerabilities

    def _map_sarif_severity(self, sarif_severity: str) -> str:
        """Map SARIF severity to standard levels."""
        mapping = {
            "error": "HIGH",
            "warning": "MEDIUM",
            "note": "LOW",
            "none": "INFO"
        }
        return mapping.get(sarif_severity.lower(), "MEDIUM")

    def _map_cppcheck_severity(self, cppcheck_severity: str) -> str:
        """Map Cppcheck severity to standard levels."""
        mapping = {
            "error": "HIGH",
            "warning": "MEDIUM",
            "style": "LOW",
            "performance": "LOW",
            "portability": "LOW"
        }
        return mapping.get(cppcheck_severity.lower(), "MEDIUM")

    def _map_bandit_severity(self, bandit_severity: str) -> str:
        """Map Bandit severity to standard levels."""
        mapping = {
            "HIGH": "HIGH",
            "MEDIUM": "MEDIUM",
            "LOW": "LOW"
        }
        return mapping.get(bandit_severity.upper(), "MEDIUM")

    def _map_cvss_severity(self, cvss_severity: str) -> str:
        """Map CVSS severity to standard levels."""
        mapping = {
            "CRITICAL": "CRITICAL",
            "HIGH": "HIGH",
            "MEDIUM": "MEDIUM",
            "LOW": "LOW"
        }
        return mapping.get(cvss_severity.upper(), "MEDIUM")

    def _map_trivy_severity(self, trivy_severity: str) -> str:
        """Map Trivy severity to standard levels."""
        mapping = {
            "CRITICAL": "CRITICAL",
            "HIGH": "HIGH",
            "MEDIUM": "MEDIUM",
            "LOW": "LOW",
            "UNKNOWN": "INFO"
        }
        return mapping.get(trivy_severity.upper(), "MEDIUM")

    def _map_semgrep_severity(self, semgrep_severity: str) -> str:
        """Map Semgrep severity to standard levels."""
        mapping = {
            "ERROR": "HIGH",
            "WARNING": "MEDIUM",
            "INFO": "LOW"
        }
        return mapping.get(semgrep_severity.upper(), "MEDIUM")

    def _generate_summary(self, results: Dict[str, Any]) -> Dict[str, Any]:
        """Generate summary of security scan results."""
        summary = {
            "timestamp": datetime.now().isoformat(),
            "total_vulnerabilities": 0,
            "severity_counts": {
                "CRITICAL": 0,
                "HIGH": 0,
                "MEDIUM": 0,
                "LOW": 0,
                "INFO": 0
            },
            "tools_run": list(results.keys()),
            "tools_successful": [],
            "tools_failed": []
        }

        for tool_name, tool_result in results.items():
            if tool_result.get("success", False):
                summary["tools_successful"].append(tool_name)
                vulnerabilities = tool_result.get("vulnerabilities", [])
                summary["total_vulnerabilities"] += len(vulnerabilities)

                for vuln in vulnerabilities:
                    severity = vuln.get("severity", "INFO")
                    if severity in summary["severity_counts"]:
                        summary["severity_counts"][severity] += 1
            else:
                summary["tools_failed"].append(tool_name)

        return summary

    def generate_security_report(self, summary: Dict[str, Any], results: Dict[str, Any]) -> str:
        """Generate human-readable security report."""
        report = f"""
# Security Scan Report
**Date**: {summary['timestamp']}
**Total Vulnerabilities**: {summary['total_vulnerabilities']}

## Severity Distribution
- **CRITICAL**: {summary['severity_counts']['CRITICAL']}
- **HIGH**: {summary['severity_counts']['HIGH']}
- **MEDIUM**: {summary['severity_counts']['MEDIUM']}
- **LOW**: {summary['severity_counts']['LOW']}
- **INFO**: {summary['severity_counts']['INFO']}

## Tools Summary
**Successful**: {', '.join(summary['tools_successful'])}
**Failed**: {', '.join(summary['tools_failed'])}

## Critical and High Vulnerabilities
"""

        # List critical and high vulnerabilities
        for tool_name, tool_result in results.items():
            if tool_result.get("success", False):
                vulnerabilities = tool_result.get("vulnerabilities", [])
                critical_high = [v for v in vulnerabilities if v.get("severity") in ["CRITICAL", "HIGH"]]

                if critical_high:
                    report += f"\n### {tool_name.upper()}\n"
                    for vuln in critical_high[:5]:  # Limit to top 5
                        report += f"- **{vuln.get('title', 'Unknown')}** ({vuln.get('severity')})\n"
                        report += f"  - File: {vuln.get('file', 'unknown')}:{vuln.get('line', 0)}\n"
                        report += f"  - Description: {vuln.get('description', 'No description')[:100]}...\n"

        return report

def main():
    """Main entry point."""
    import argparse

    parser = argparse.ArgumentParser(description="Run security scan for TurboSnail")
    parser.add_argument("--project-dir", default=".", help="Project directory")
    parser.add_argument("--tools", nargs="+", help="Security tools to run")
    parser.add_argument("--output", help="Output file for report")

    args = parser.parse_args()

    scanner = SecurityScanner(args.project_dir)

    try:
        results = scanner.scan_all(args.tools)
        summary = scanner._generate_summary(results)

        # Generate human-readable report
        human_report = scanner.generate_security_report(summary, results)

        if args.output:
            with open(args.output, "w") as f:
                f.write(human_report)
            print(f"Report saved to: {args.output}")
        else:
            print(human_report)

        # Exit with error code if critical or high vulnerabilities found
        if summary["severity_counts"]["CRITICAL"] > 0 or summary["severity_counts"]["HIGH"] > 0:
            print("Security scan failed: Critical or high vulnerabilities detected")
            return 1

        return 0

    except Exception as e:
        print(f"Security scan failed: {e}", file=sys.stderr)
        return 1

if __name__ == "__main__":
    sys.exit(main())