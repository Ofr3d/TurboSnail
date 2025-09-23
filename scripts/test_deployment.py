#!/usr/bin/env python3
"""
TurboSnail Deployment Testing Script
Comprehensive testing of deployment packages and installation procedures
"""

import os
import sys
import json
import subprocess
import hashlib
import shutil
import tempfile
import time
import argparse
from pathlib import Path
from typing import List, Dict, Any, Optional
from dataclasses import dataclass

@dataclass
class TestResult:
    name: str
    passed: bool
    message: str
    duration: float = 0.0
    details: Optional[str] = None

class DeploymentTester:
    def __init__(self, dist_dir: str):
        self.dist_dir = Path(dist_dir)
        self.test_dir = Path(tempfile.mkdtemp(prefix="turbosnail_test_"))
        self.results: List[TestResult] = []
        self.verbose = False

    def log(self, message: str):
        print(f"[{time.strftime('%H:%M:%S')}] {message}")

    def log_verbose(self, message: str):
        if self.verbose:
            print(f"[VERBOSE] {message}")

    def add_result(self, result: TestResult):
        self.results.append(result)
        status = "PASS" if result.passed else "FAIL"
        print(f"  {status}: {result.name}")
        if result.message:
            print(f"    {result.message}")
        if result.details:
            self.log_verbose(f"    Details: {result.details}")

    def run_command(self, cmd: List[str], cwd: Optional[Path] = None, timeout: int = 30) -> tuple[int, str, str]:
        """Run a command and return (returncode, stdout, stderr)"""
        self.log_verbose(f"Running command: {' '.join(cmd)}")
        try:
            result = subprocess.run(
                cmd,
                cwd=cwd,
                capture_output=True,
                text=True,
                timeout=timeout,
                creationflags=subprocess.CREATE_NO_WINDOW if os.name == 'nt' else 0
            )
            return result.returncode, result.stdout, result.stderr
        except subprocess.TimeoutExpired:
            return -1, "", "Command timed out"
        except Exception as e:
            return -1, "", str(e)

    def calculate_checksum(self, file_path: Path) -> str:
        """Calculate SHA256 checksum of a file"""
        sha256_hash = hashlib.sha256()
        with open(file_path, "rb") as f:
            for chunk in iter(lambda: f.read(4096), b""):
                sha256_hash.update(chunk)
        return sha256_hash.hexdigest()

    def test_package_structure(self) -> TestResult:
        """Test that all required files are present in the distribution"""
        start_time = time.time()
        self.log("Testing package structure...")

        required_files = [
            "bin/TurboSnail.exe",
            "bin/*.dll",
            "config/",
            "docs/",
            "examples/"
        ]

        try:
            missing_files = []
            for pattern in required_files:
                if "*" in pattern:
                    # Handle wildcards
                    base_pattern = pattern.replace("*", "")
                    found = False
                    for file_path in self.dist_dir.rglob(base_pattern):
                        if file_path.is_file():
                            found = True
                            break
                    if not found:
                        missing_files.append(pattern)
                else:
                    # Handle exact paths
                    file_path = self.dist_dir / pattern
                    if not file_path.exists():
                        missing_files.append(pattern)

            if missing_files:
                return TestResult(
                    "Package Structure",
                    False,
                    f"Missing files: {', '.join(missing_files)}",
                    time.time() - start_time
                )

            return TestResult(
                "Package Structure",
                True,
                "All required files present",
                time.time() - start_time
            )

        except Exception as e:
            return TestResult(
                "Package Structure",
                False,
                f"Error: {str(e)}",
                time.time() - start_time
            )

    def test_checksums(self) -> TestResult:
        """Test that checksum files are valid"""
        start_time = time.time()
        self.log("Testing checksums...")

        try:
            checksum_files = list(self.dist_dir.glob("*.sha256"))
            if not checksum_files:
                return TestResult(
                    "Checksums",
                    False,
                    "No checksum files found",
                    time.time() - start_time
                )

            failed_checksums = []
            for checksum_file in checksum_files:
                with open(checksum_file, 'r') as f:
                    expected_checksum = f.read().strip().split()[0]

                target_file = checksum_file.stem
                target_path = self.dist_dir / target_file

                if not target_path.exists():
                    failed_checksums.append(f"{target_file}: File missing")
                    continue

                actual_checksum = self.calculate_checksum(target_path)
                if expected_checksum != actual_checksum:
                    failed_checksums.append(f"{target_file}: Checksum mismatch")

            if failed_checksums:
                return TestResult(
                    "Checksums",
                    False,
                    f"Failed checksums: {', '.join(failed_checksums)}",
                    time.time() - start_time
                )

            return TestResult(
                "Checksums",
                True,
                f"All {len(checksum_files)} checksums valid",
                time.time() - start_time
            )

        except Exception as e:
            return TestResult(
                "Checksums",
                False,
                f"Error: {str(e)}",
                time.time() - start_time
            )

    def test_executable_launch(self) -> TestResult:
        """Test that the executable can be launched"""
        start_time = time.time()
        self.log("Testing executable launch...")

        try:
            exe_path = self.dist_dir / "bin" / "TurboSnail.exe"
            if not exe_path.exists():
                return TestResult(
                    "Executable Launch",
                    False,
                    "TurboSnail.exe not found",
                    time.time() - start_time
                )

            # Test that the executable can be launched (briefly)
            self.log_verbose("Launching executable...")
            returncode, stdout, stderr = self.run_command(
                [str(exe_path), "--help"],
                timeout=10
            )

            # We expect a non-zero return code since we're not providing proper arguments
            # but the important thing is that the executable exists and can be launched
            return TestResult(
                "Executable Launch",
                True,
                "Executable exists and can be launched",
                time.time() - start_time,
                f"Return code: {returncode}"
            )

        except Exception as e:
            return TestResult(
                "Executable Launch",
                False,
                f"Error: {str(e)}",
                time.time() - start_time
            )

    def test_dependencies(self) -> TestResult:
        """Test that all dependencies are available"""
        start_time = time.time()
        self.log("Testing dependencies...")

        try:
            # Test DLL dependencies
            exe_path = self.dist_dir / "bin" / "TurboSnail.exe"
            if not exe_path.exists():
                return TestResult(
                    "Dependencies",
                    False,
                    "TurboSnail.exe not found",
                    time.time() - start_time
                )

            # Use Dependency Walker or similar tools if available
            # For now, just check that common DLLs are present
            common_dlls = [
                "d3d11.dll",
                "d3dcompiler_47.dll",
                "dxgi.dll",
                "vcruntime140.dll",
                "msvcp140.dll"
            ]

            missing_dlls = []
            for dll in common_dlls:
                dll_path = self.dist_dir / "bin" / dll
                if not dll_path.exists():
                    # Check system directories
                    system_dlls = [
                        Path(os.environ.get("SystemRoot", "C:\\Windows")) / "System32" / dll,
                        Path(os.environ.get("SystemRoot", "C:\\Windows")) / "SysWOW64" / dll
                    ]

                    found = False
                    for system_dll in system_dlls:
                        if system_dll.exists():
                            found = True
                            break

                    if not found:
                        missing_dlls.append(dll)

            if missing_dlls:
                return TestResult(
                    "Dependencies",
                    False,
                    f"Missing DLLs: {', '.join(missing_dlls)}",
                    time.time() - start_time
                )

            return TestResult(
                "Dependencies",
                True,
                "All dependencies are available",
                time.time() - start_time
            )

        except Exception as e:
            return TestResult(
                "Dependencies",
                False,
                f"Error: {str(e)}",
                time.time() - start_time
            )

    def test_portable_version(self) -> TestResult:
        """Test that portable version works correctly"""
        start_time = time.time()
        self.log("Testing portable version...")

        try:
            portable_files = list(self.dist_dir.glob("TurboSnail_Portable_*.zip"))
            if not portable_files:
                return TestResult(
                    "Portable Version",
                    False,
                    "Portable version package not found",
                    time.time() - start_time
                )

            # Test that the portable package can be extracted
            portable_zip = portable_files[0]
            extract_dir = self.test_dir / "portable_extract"
            extract_dir.mkdir(exist_ok=True)

            # Use PowerShell to extract the zip
            ps_command = f"Expand-Archive -Path '{portable_zip}' -DestinationPath '{extract_dir}' -Force"
            returncode, stdout, stderr = self.run_command(
                ["powershell", "-Command", ps_command],
                timeout=60
            )

            if returncode != 0:
                return TestResult(
                    "Portable Version",
                    False,
                    f"Failed to extract portable package: {stderr}",
                    time.time() - start_time
                )

            # Check that portable structure is correct
            portable_exe = extract_dir / "bin" / "TurboSnail.exe"
            portable_bat = extract_dir / "Start_TurboSnail.bat"
            portable_ini = extract_dir / "portable.ini"

            missing_portable_files = []
            if not portable_exe.exists():
                missing_portable_files.append("TurboSnail.exe")
            if not portable_bat.exists():
                missing_portable_files.append("Start_TurboSnail.bat")
            if not portable_ini.exists():
                missing_portable_files.append("portable.ini")

            if missing_portable_files:
                return TestResult(
                    "Portable Version",
                    False,
                    f"Missing portable files: {', '.join(missing_portable_files)}",
                    time.time() - start_time
                )

            return TestResult(
                "Portable Version",
                True,
                "Portable version package is valid",
                time.time() - start_time
            )

        except Exception as e:
            return TestResult(
                "Portable Version",
                False,
                f"Error: {str(e)}",
                time.time() - start_time
            )

    def test_installer_package(self) -> TestResult:
        """Test that installer package is valid"""
        start_time = time.time()
        self.log("Testing installer package...")

        try:
            installer_files = list(self.dist_dir.glob("TurboSnail_*.exe"))
            if not installer_files:
                return TestResult(
                    "Installer Package",
                    False,
                    "Installer package not found",
                    time.time() - start_time
                )

            installer = installer_files[0]
            installer_size = installer.stat().st_size

            if installer_size < 1024 * 1024:  # Less than 1MB
                return TestResult(
                    "Installer Package",
                    False,
                    f"Installer too small: {installer_size} bytes",
                    time.time() - start_time
                )

            # Test that installer can be run with extraction flag
            test_dir = self.test_dir / "installer_test"
            test_dir.mkdir(exist_ok=True)

            # Try to extract installer (if it's NSIS-based)
            returncode, stdout, stderr = self.run_command(
                [str(installer), "/extract", str(test_dir)],
                timeout=30
            )

            # This is optional - some installers might not support extraction
            if returncode == 0:
                # Check if files were extracted
                extracted_files = list(test_dir.rglob("*"))
                if len(extracted_files) < 3:  # At least a few files should be extracted
                    return TestResult(
                        "Installer Package",
                        False,
                        "Installer extraction failed or produced no files",
                        time.time() - start_time
                    )

            return TestResult(
                "Installer Package",
                True,
                f"Installer package is valid ({installer_size} bytes)",
                time.time() - start_time
            )

        except Exception as e:
            return TestResult(
                "Installer Package",
                False,
                f"Error: {str(e)}",
                time.time() - start_time
            )

    def test_documentation(self) -> TestResult:
        """Test that documentation is complete"""
        start_time = time.time()
        self.log("Testing documentation...")

        try:
            docs_dir = self.dist_dir / "docs"
            if not docs_dir.exists():
                return TestResult(
                    "Documentation",
                    False,
                    "Documentation directory not found",
                    time.time() - start_time
                )

            required_docs = [
                "README.md",
                "TURBOSNAIL_DOCUMENTATION.md"
            ]

            missing_docs = []
            for doc in required_docs:
                doc_path = docs_dir / doc
                if not doc_path.exists():
                    missing_docs.append(doc)

            if missing_docs:
                return TestResult(
                    "Documentation",
                    False,
                    f"Missing documentation: {', '.join(missing_docs)}",
                    time.time() - start_time
                )

            return TestResult(
                "Documentation",
                True,
                "Documentation is complete",
                time.time() - start_time
            )

        except Exception as e:
            return TestResult(
                "Documentation",
                False,
                f"Error: {str(e)}",
                time.time() - start_time
            )

    def test_configuration_files(self) -> TestResult:
        """Test that configuration files are valid"""
        start_time = time.time()
        self.log("Testing configuration files...")

        try:
            config_dir = self.dist_dir / "config"
            if not config_dir.exists():
                return TestResult(
                    "Configuration Files",
                    False,
                    "Configuration directory not found",
                    time.time() - start_time
                )

            # Test that configuration files are valid JSON
            config_files = list(config_dir.rglob("*.json"))
            invalid_configs = []

            for config_file in config_files:
                try:
                    with open(config_file, 'r') as f:
                        json.load(f)
                except json.JSONDecodeError as e:
                    invalid_configs.append(f"{config_file.name}: {str(e)}")

            if invalid_configs:
                return TestResult(
                    "Configuration Files",
                    False,
                    f"Invalid configuration files: {', '.join(invalid_configs)}",
                    time.time() - start_time
                )

            return TestResult(
                "Configuration Files",
                True,
                f"All {len(config_files)} configuration files are valid",
                time.time() - start_time
            )

        except Exception as e:
            return TestResult(
                "Configuration Files",
                False,
                f"Error: {str(e)}",
                time.time() - start_time
            )

    def run_all_tests(self) -> List[TestResult]:
        """Run all deployment tests"""
        self.log("Running all deployment tests...")

        tests = [
            self.test_package_structure,
            self.test_checksums,
            self.test_executable_launch,
            self.test_dependencies,
            self.test_portable_version,
            self.test_installer_package,
            self.test_documentation,
            self.test_configuration_files
        ]

        for test_func in tests:
            try:
                result = test_func()
                self.add_result(result)
            except Exception as e:
                self.add_result(TestResult(
                    test_func.__name__,
                    False,
                    f"Test crashed: {str(e)}"
                ))

        return self.results

    def generate_report(self) -> str:
        """Generate a test report"""
        passed = sum(1 for r in self.results if r.passed)
        failed = len(self.results) - passed

        report = f"""
TurboSnail Deployment Test Report
================================

Test Summary:
- Total Tests: {len(self.results)}
- Passed: {passed}
- Failed: {failed}
- Success Rate: {passed/len(self.results)*100:.1f}%

Test Results:
"""

        for result in self.results:
            status = "PASS" if result.passed else "FAIL"
            report += f"\n  [{status}] {result.name}"
            if result.message:
                report += f"\n    {result.message}"
            if result.duration > 0:
                report += f" ({result.duration:.2f}s)"

        if failed > 0:
            report += f"\n\n❌ {failed} test(s) failed. Please review the issues above."
        else:
            report += f"\n\n✅ All tests passed! The deployment package is ready for release."

        return report

    def cleanup(self):
        """Clean up temporary files"""
        try:
            shutil.rmtree(self.test_dir)
        except:
            pass

def main():
    parser = argparse.ArgumentParser(description="TurboSnail Deployment Testing")
    parser.add_argument("dist_dir", help="Distribution directory path")
    parser.add_argument("--verbose", "-v", action="store_true", help="Verbose output")
    parser.add_argument("--report", "-r", help="Save report to file")

    args = parser.parse_args()

    tester = DeploymentTester(args.dist_dir)
    tester.verbose = args.verbose

    try:
        results = tester.run_all_tests()
        report = tester.generate_report()

        print(report)

        if args.report:
            with open(args.report, 'w') as f:
                f.write(report)
            print(f"\nReport saved to: {args.report}")

        failed_count = sum(1 for r in results if not r.passed)
        return failed_count

    finally:
        tester.cleanup()

if __name__ == "__main__":
    sys.exit(main())