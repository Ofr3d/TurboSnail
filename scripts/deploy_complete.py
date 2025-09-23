#!/usr/bin/env python3
"""
TurboSnail Complete Deployment Script
Orchestrates the entire deployment process from build to release
"""

import os
import sys
import json
import argparse
import subprocess
import shutil
import time
import platform
import hashlib
from pathlib import Path
from typing import List, Dict, Any, Optional
from dataclasses import dataclass, asdict
from datetime import datetime

@dataclass
class DeploymentConfig:
    version_bump: str = "build"
    build_type: str = "release"
    create_installer: bool = True
    create_portable: bool = True
    run_tests: bool = True
    skip_validation: bool = False
    sign_package: bool = False
    upload_to_cdn: bool = False
    github_release: bool = False
    beta_release: bool = False

@dataclass
class DeploymentResult:
    success: bool
    version: str
    packages: List[str]
    checksums: Dict[str, str]
    size_mb: float
    build_time: float
    test_results: Optional[Dict[str, Any]] = None

class DeploymentManager:
    def __init__(self, config: DeploymentConfig):
        self.config = config
        self.root_dir = Path(__file__).parent.parent
        self.dist_dir = self.root_dir / "dist"
        self.build_dir = self.root_dir / "build" / "dist"
        self.scripts_dir = self.root_dir / "scripts"
        self.start_time = time.time()

        self.version = "1.0.0"
        self.packages = []
        self.checksums = {}
        self.test_results = {}

    def log(self, message: str):
        timestamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
        print(f"[{timestamp}] {message}")

    def log_error(self, message: str):
        timestamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
        print(f"[{timestamp}] ERROR: {message}")

    def run_command(self, cmd: List[str], cwd: Optional[Path] = None,
                   capture_output: bool = True, timeout: int = 300) -> subprocess.CompletedProcess:
        """Run a command and return the result"""
        self.log(f"Running: {' '.join(cmd)}")

        try:
            result = subprocess.run(
                cmd,
                cwd=cwd,
                capture_output=capture_output,
                text=True,
                timeout=timeout,
                shell=platform.system() == "Windows"
            )

            if capture_output and result.returncode != 0:
                self.log_error(f"Command failed with return code {result.returncode}")
                if result.stderr:
                    self.log_error(f"Stderr: {result.stderr}")

            return result

        except subprocess.TimeoutExpired:
            self.log_error(f"Command timed out after {timeout} seconds")
            raise
        except Exception as e:
            self.log_error(f"Command execution failed: {str(e)}")
            raise

    def check_prerequisites(self) -> bool:
        """Check that all required tools are available"""
        self.log("Checking prerequisites...")

        required_tools = {
            "cmake": "cmake --version",
            "python": "python --version",
            "git": "git --version"
        }

        if self.config.create_installer:
            required_tools["nsis"] = "makensis /VERSION"

        missing_tools = []
        for tool, version_cmd in required_tools.items():
            try:
                result = self.run_command(version_cmd.split(), timeout=10)
                if result.returncode != 0:
                    missing_tools.append(tool)
                else:
                    self.log(f"✓ {tool} is available")
            except Exception:
                missing_tools.append(tool)

        if missing_tools:
            self.log_error(f"Missing required tools: {', '.join(missing_tools)}")
            return False

        return True

    def setup_environment(self) -> bool:
        """Setup build environment"""
        self.log("Setting up environment...")

        try:
            # Clean previous builds
            if self.dist_dir.exists():
                shutil.rmtree(self.dist_dir)
            if self.build_dir.exists():
                shutil.rmtree(self.build_dir)

            # Create directories
            self.dist_dir.mkdir(parents=True)
            self.build_dir.mkdir(parents=True)

            # Set environment variables
            os.environ["TURBOSNAIL_BUILD_TYPE"] = self.config.build_type
            os.environ["TURBOSNAIL_DEPLOYMENT"] = "1"

            self.log("✓ Environment setup complete")
            return True

        except Exception as e:
            self.log_error(f"Environment setup failed: {str(e)}")
            return False

    def bump_version(self) -> bool:
        """Bump version using version manager"""
        self.log("Bumping version...")

        try:
            version_script = self.scripts_dir / "version_manager.py"

            # Bump version
            result = self.run_command([
                "python", str(version_script),
                "--bump", self.config.version_bump
            ])

            if result.returncode != 0:
                self.log_error("Version bump failed")
                return False

            # Generate version files
            result = self.run_command([
                "python", str(version_script),
                "--gen-header", str(self.root_dir / "cmake" / "version.h")
            ])

            if result.returncode != 0:
                self.log_error("Version header generation failed")
                return False

            result = self.run_command([
                "python", str(version_script),
                "--gen-cmake", str(self.root_dir / "cmake" / "version.cmake")
            ])

            if result.returncode != 0:
                self.log_error("CMake version generation failed")
                return False

            # Get new version
            result = self.run_command([
                "python", str(version_script), "--show"
            ])

            if result.returncode == 0:
                self.version = result.stdout.split("\n")[0].split(": ")[1]
                self.log(f"✓ Version bumped to {self.version}")

            return True

        except Exception as e:
            self.log_error(f"Version bump failed: {str(e)}")
            return False

    def build_application(self) -> bool:
        """Build the application using CMake"""
        self.log("Building application...")

        try:
            # Configure CMake
            cmake_cmd = [
                "cmake", "-G", "Visual Studio 17 2022", "-A", "x64",
                f"-DCMAKE_BUILD_TYPE={self.config.build_type}",
                f"-DCMAKE_TOOLCHAIN_FILE={self.root_dir / 'vcpkg' / 'scripts' / 'buildsystems' / 'vcpkg.cmake'}",
                "-DVCPKG_TARGET_TRIPLET=x64-windows-static",
                f"-P", str(self.root_dir / "CMakeLists_dist.txt")
            ]

            result = self.run_command(cmake_cmd, cwd=self.build_dir, timeout=120)
            if result.returncode != 0:
                self.log_error("CMake configuration failed")
                return False

            # Build
            result = self.run_command([
                "cmake", "--build", ".",
                "--config", self.config.build_type,
                "--parallel", "4"
            ], cwd=self.build_dir, timeout=600)

            if result.returncode != 0:
                self.log_error("Build failed")
                return False

            self.log("✓ Application built successfully")
            return True

        except Exception as e:
            self.log_error(f"Build failed: {str(e)}")
            return False

    def run_tests(self) -> bool:
        """Run tests if configured"""
        if not self.config.run_tests:
            self.log("Skipping tests (disabled)")
            return True

        self.log("Running tests...")

        try:
            # Run CTest
            result = self.run_command([
                "ctest", "--config", self.config.build_type,
                "--output-on-failure"
            ], cwd=self.build_dir, timeout=300)

            if result.returncode != 0:
                self.log_error("Tests failed")
                return False

            # Run deployment tests
            test_script = self.scripts_dir / "test_deployment.py"
            if test_script.exists():
                result = self.run_command([
                    "python", str(test_script), str(self.dist_dir),
                    "--report", str(self.dist_dir / "test_report.txt")
                ], timeout=180)

                if result.returncode != 0:
                    self.log_error("Deployment tests failed")
                    return False

                self.log("✓ All tests passed")
                return True
            else:
                self.log("✓ Basic tests passed (deployment tests not available)")
                return True

        except Exception as e:
            self.log_error(f"Test execution failed: {str(e)}")
            return False

    def create_packages(self) -> bool:
        """Create deployment packages"""
        self.log("Creating deployment packages...")

        try:
            # Copy build artifacts
            bin_dir = self.dist_dir / "bin"
            bin_dir.mkdir(exist_ok=True)

            shutil.copy2(self.build_dir / "TurboSnail.exe", bin_dir)

            # Copy DLLs
            for dll_file in self.build_dir.glob("*.dll"):
                shutil.copy2(dll_file, bin_dir)

            # Copy configuration
            config_src = self.root_dir / "config"
            if config_src.exists():
                config_dst = self.dist_dir / "config"
                shutil.copytree(config_src, config_dst, ignore=shutil.ignore_patterns('*.tmp'))

            # Copy documentation
            docs_dir = self.dist_dir / "docs"
            docs_dir.mkdir(exist_ok=True)

            for doc_file in ["README.md", "TURBOSNAIL_DOCUMENTATION.md", "CLAUDE.md"]:
                doc_src = self.root_dir / doc_file
                if doc_src.exists():
                    shutil.copy2(doc_src, docs_dir)

            # Copy examples
            examples_src = self.root_dir / "examples"
            if examples_src.exists():
                examples_dst = self.dist_dir / "examples"
                shutil.copytree(examples_src, examples_dst)

            self.log("✓ Base package structure created")
            return True

        except Exception as e:
            self.log_error(f"Package creation failed: {str(e)}")
            return False

    def create_installer(self) -> bool:
        """Create NSIS installer"""
        if not self.config.create_installer:
            self.log("Skipping installer creation (disabled)")
            return True

        self.log("Creating installer...")

        try:
            installer_script = self.root_dir / "installer" / "TurboSnail_Installer_Pro.nsi"
            if not installer_script.exists():
                self.log_error("Installer script not found")
                return False

            # Run NSIS
            result = self.run_command([
                "makensis", str(installer_script)
            ], cwd=self.root_dir, timeout=120)

            if result.returncode != 0:
                self.log_error("Installer creation failed")
                return False

            # Find and copy installer
            installer_files = list(self.root_dir.glob("TurboSnail_*.exe"))
            if not installer_files:
                self.log_error("Installer file not found")
                return False

            for installer in installer_files:
                shutil.move(str(installer), self.dist_dir)
                self.packages.append(installer.name)
                self.log(f"✓ Created installer: {installer.name}")

            return True

        except Exception as e:
            self.log_error(f"Installer creation failed: {str(e)}")
            return False

    def create_portable(self) -> bool:
        """Create portable version"""
        if not self.config.create_portable:
            self.log("Skipping portable version creation (disabled)")
            return True

        self.log("Creating portable version...")

        try:
            portable_script = self.scripts_dir / "create_portable.bat"
            if not portable_script.exists():
                self.log_error("Portable script not found")
                return False

            # Run portable creation script
            result = self.run_command([str(portable_script)], timeout=180)

            if result.returncode != 0:
                self.log_error("Portable version creation failed")
                return False

            # Find and copy portable package
            portable_files = list((self.root_dir / "dist" / "portable").glob("*.zip"))
            if not portable_files:
                self.log_error("Portable package not found")
                return False

            for portable in portable_files:
                shutil.move(str(portable), self.dist_dir)
                self.packages.append(portable.name)
                self.log(f"✓ Created portable package: {portable.name}")

            return True

        except Exception as e:
            self.log_error(f"Portable version creation failed: {str(e)}")
            return False

    def generate_checksums(self) -> bool:
        """Generate checksums for all packages"""
        self.log("Generating checksums...")

        try:
            for package in self.packages:
                package_path = self.dist_dir / package
                if package_path.exists():
                    checksum = self.calculate_sha256(package_path)
                    self.checksums[package] = checksum

                    # Write checksum file
                    checksum_file = self.dist_dir / f"{package}.sha256"
                    with open(checksum_file, 'w') as f:
                        f.write(f"{checksum}  {package}")

                    self.log(f"✓ Generated checksum for {package}")

            return True

        except Exception as e:
            self.log_error(f"Checksum generation failed: {str(e)}")
            return False

    def calculate_sha256(self, file_path: Path) -> str:
        """Calculate SHA256 checksum of a file"""
        sha256_hash = hashlib.sha256()
        with open(file_path, "rb") as f:
            for chunk in iter(lambda: f.read(4096), b""):
                sha256_hash.update(chunk)
        return sha256_hash.hexdigest()

    def create_release_notes(self) -> bool:
        """Create release notes"""
        self.log("Creating release notes...")

        try:
            release_notes = f"""# TurboSnail Release {self.version}

## Release Information
- **Version**: {self.version}
- **Release Date**: {datetime.now().strftime('%Y-%m-%d')}
- **Platform**: Windows x64
- **Build Type**: {self.config.build_type}

## What's New

### Features
- Professional 3D printing slicer with advanced AI features
- Multi-format support: STL, OBJ, 3MF, PLY, STEP
- Advanced slicing algorithms with GPU acceleration
- AI-powered orientation optimization
- Comprehensive material and printer profiles

### Improvements
- Enhanced performance and stability
- Improved user interface with OrcaSlicer-inspired design
- Better error handling and diagnostics
- Optimized memory usage and file processing

### Bug Fixes
- Fixed various stability issues
- Improved mesh processing accuracy
- Enhanced G-code generation

## Installation Options

### Standard Installer
- Download and run TurboSnail_{self.version}_Setup.exe
- Follow the installation wizard
- Requires administrative privileges

### Portable Version
- Download TurboSnail_Portable_{self.version}.zip
- Extract to desired location
- Run Start_TurboSnail.bat to launch

## System Requirements
- Windows 10 or later (64-bit)
- .NET Framework 4.8 or later
- Visual C++ Redistributable 2022
- 4GB RAM minimum (8GB recommended)
- 500MB disk space for installation

## Package Contents
"""

            for package in self.packages:
                package_path = self.dist_dir / package
                if package_path.exists():
                    size_mb = package_path.stat().st_size / (1024 * 1024)
                    release_notes += f"- {package} ({size_mb:.1f} MB)\n"

            release_notes += f"""
## Checksums
"""

            for package, checksum in self.checksums.items():
                release_notes += f"- {package}: {checksum[:16]}...\n"

            release_notes += f"""
## Support
- Documentation: Available in docs/ directory
- Issues: Report bugs on GitHub
- Community: Join our Discord server

---

Built with care by the TurboSnail team
"""

            with open(self.dist_dir / "RELEASE_NOTES.txt", 'w') as f:
                f.write(release_notes)

            self.log("✓ Release notes created")
            return True

        except Exception as e:
            self.log_error(f"Release notes creation failed: {str(e)}")
            return False

    def finalize_deployment(self) -> bool:
        """Finalize deployment and create summary"""
        self.log("Finalizing deployment...")

        try:
            # Calculate total size
            total_size = 0
            for package in self.packages:
                package_path = self.dist_dir / package
                if package_path.exists():
                    total_size += package_path.stat().st_size

            total_size_mb = total_size / (1024 * 1024)
            build_time = time.time() - self.start_time

            # Create deployment summary
            summary = {
                "version": self.version,
                "build_date": datetime.now().isoformat(),
                "build_time": build_time,
                "total_size_mb": total_size_mb,
                "packages": self.packages,
                "checksums": self.checksums,
                "config": asdict(self.config),
                "test_results": self.test_results
            }

            with open(self.dist_dir / "deployment_summary.json", 'w') as f:
                json.dump(summary, f, indent=2)

            # Print summary
            self.log(f"\n🎉 Deployment Complete!")
            self.log(f"Version: {self.version}")
            self.log(f"Build Time: {build_time:.1f} seconds")
            self.log(f"Total Size: {total_size_mb:.1f} MB")
            self.log(f"Packages Created: {len(self.packages)}")

            for package in self.packages:
                self.log(f"  - {package}")

            return True

        except Exception as e:
            self.log_error(f"Deployment finalization failed: {str(e)}")
            return False

    def deploy(self) -> DeploymentResult:
        """Main deployment orchestration"""
        self.log(f"Starting TurboSnail deployment...")
        self.log(f"Configuration: {asdict(self.config)}")

        # Check prerequisites
        if not self.check_prerequisites():
            return DeploymentResult(False, "", [], {}, 0, 0)

        # Setup environment
        if not self.setup_environment():
            return DeploymentResult(False, "", [], {}, 0, 0)

        # Bump version
        if not self.bump_version():
            return DeploymentResult(False, "", [], {}, 0, 0)

        # Build application
        if not self.build_application():
            return DeploymentResult(False, "", [], {}, 0, 0)

        # Run tests
        if not self.run_tests():
            return DeploymentResult(False, "", [], {}, 0, 0)

        # Create packages
        if not self.create_packages():
            return DeploymentResult(False, "", [], {}, 0, 0)

        # Create installer
        if not self.create_installer():
            return DeploymentResult(False, "", [], {}, 0, 0)

        # Create portable
        if not self.create_portable():
            return DeploymentResult(False, "", [], {}, 0, 0)

        # Generate checksums
        if not self.generate_checksums():
            return DeploymentResult(False, "", [], {}, 0, 0)

        # Create release notes
        if not self.create_release_notes():
            return DeploymentResult(False, "", [], {}, 0, 0)

        # Finalize
        if not self.finalize_deployment():
            return DeploymentResult(False, "", [], {}, 0, 0)

        # Calculate total size
        total_size = 0
        for package in self.packages:
            package_path = self.dist_dir / package
            if package_path.exists():
                total_size += package_path.stat().st_size

        total_size_mb = total_size / (1024 * 1024)
        build_time = time.time() - self.start_time

        return DeploymentResult(
            success=True,
            version=self.version,
            packages=self.packages,
            checksums=self.checksums,
            size_mb=total_size_mb,
            build_time=build_time,
            test_results=self.test_results
        )

def main():
    parser = argparse.ArgumentParser(description="TurboSnail Complete Deployment")
    parser.add_argument("--version-bump", choices=["major", "minor", "patch", "build"],
                       default="build", help="Version bump type")
    parser.add_argument("--build-type", choices=["debug", "release"],
                       default="release", help="Build type")
    parser.add_argument("--no-installer", action="store_true",
                       help="Skip installer creation")
    parser.add_argument("--no-portable", action="store_true",
                       help="Skip portable version creation")
    parser.add_argument("--no-tests", action="store_true",
                       help="Skip running tests")
    parser.add_argument("--skip-validation", action="store_true",
                       help="Skip validation steps")
    parser.add_argument("--sign", action="store_true",
                       help="Sign packages (requires signing certificate)")
    parser.add_argument("--beta", action="store_true",
                       help="Create beta release")
    parser.add_argument("--verbose", "-v", action="store_true",
                       help="Verbose output")

    args = parser.parse_args()

    config = DeploymentConfig(
        version_bump=args.version_bump,
        build_type=args.build_type,
        create_installer=not args.no_installer,
        create_portable=not args.no_portable,
        run_tests=not args.no_tests,
        skip_validation=args.skip_validation,
        sign_package=args.sign,
        beta_release=args.beta
    )

    deployer = DeploymentManager(config)

    try:
        result = deployer.deploy()

        if result.success:
            print(f"\n✅ Deployment successful! Version {result.version} ready for distribution.")
            print(f"📦 Packages: {', '.join(result.packages)}")
            print(f"📏 Total size: {result.size_mb:.1f} MB")
            print(f"⏱️  Build time: {result.build_time:.1f} seconds")
            return 0
        else:
            print(f"\n❌ Deployment failed. Check the logs above for details.")
            return 1

    except KeyboardInterrupt:
        print("\n\n❌ Deployment cancelled by user.")
        return 1
    except Exception as e:
        print(f"\n\n❌ Deployment failed with unexpected error: {str(e)}")
        return 1

if __name__ == "__main__":
    sys.exit(main())