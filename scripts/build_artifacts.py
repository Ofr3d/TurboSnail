#!/usr/bin/env python3
"""
Build artifacts generation script for TurboSnail CI/CD pipeline.
Handles cross-platform build artifact generation and validation.
"""

import os
import sys
import json
import shutil
import hashlib
import platform
import subprocess
import zipfile
import tarfile
from datetime import datetime
from pathlib import Path
from typing import Dict, List, Optional, Tuple

class ArtifactBuilder:
    """Handles build artifact generation and packaging."""

    def __init__(self, build_dir: str = "build"):
        self.build_dir = Path(build_dir)
        self.artifacts_dir = Path("artifacts")
        self.artifacts_dir.mkdir(exist_ok=True)

        # Platform detection
        self.system = platform.system().lower()
        self.machine = platform.machine().lower()

        # Version info
        self.version = self._get_version()
        self.timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")

    def _get_version(self) -> str:
        """Get version from CMakeLists.txt or git."""
        try:
            with open("CMakeLists.txt", "r") as f:
                for line in f:
                    if "VERSION" in line and "project(" in line:
                        version_part = line.split("VERSION")[1].split("LANGUAGES")[0].strip()
                        return version_part
        except:
            pass

        # Fallback to git tag
        try:
            result = subprocess.run(["git", "describe", "--tags", "--abbrev=0"],
                                   capture_output=True, text=True, check=True)
            return result.stdout.strip().lstrip("v")
        except:
            return "1.0.0"

    def generate_checksums(self, file_path: Path) -> Dict[str, str]:
        """Generate checksums for a file."""
        checksums = {}

        # SHA256
        sha256_hash = hashlib.sha256()
        with open(file_path, "rb") as f:
            for chunk in iter(lambda: f.read(4096), b""):
                sha256_hash.update(chunk)
        checksums["sha256"] = sha256_hash.hexdigest()

        # SHA512
        sha512_hash = hashlib.sha512()
        with open(file_path, "rb") as f:
            for chunk in iter(lambda: f.read(4096), b""):
                sha512_hash.update(chunk)
        checksums["sha512"] = sha512_hash.hexdigest()

        # MD5
        md5_hash = hashlib.md5()
        with open(file_path, "rb") as f:
            for chunk in iter(lambda: f.read(4096), b""):
                md5_hash.update(chunk)
        checksums["md5"] = md5_hash.hexdigest()

        return checksums

    def create_portable_package(self, source_dir: Path, package_name: str) -> Path:
        """Create a portable package for the given platform."""
        output_path = self.artifacts_dir / f"{package_name}.zip"

        with zipfile.ZipFile(output_path, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as zipf:
            for root, dirs, files in os.walk(source_dir):
                for file in files:
                    file_path = Path(root) / file
                    arcname = file_path.relative_to(source_dir)
                    zipf.write(file_path, arcname)

        return output_path

    def create_installer_package(self, binary_path: Path, package_name: str) -> Path:
        """Create an installer package using NSIS (Windows) or other tools."""
        if self.system == "windows":
            return self._create_nsis_installer(binary_path, package_name)
        else:
            # For Linux/macOS, create a tar.gz package
            return self._create_tar_package(binary_path, package_name)

    def _create_nsis_installer(self, binary_path: Path, package_name: str) -> Path:
        """Create NSIS installer for Windows."""
        nsis_script = f"""
OutFile "{self.artifacts_dir / f'{package_name}.exe'}"
Name "TurboSnail {self.version}"
InstallDir "$PROGRAMFILES64\\TurboSnail"
RequestExecutionLevel admin

Page directory
Page instfiles

Section "Install"
    SetOutPath "$INSTDIR"
    File "{binary_path}"

    # Create shortcuts
    CreateDirectory "$SMPROGRAMS\\TurboSnail"
    CreateShortCut "$SMPROGRAMS\\TurboSnail\\TurboSnail.lnk" "$INSTDIR\\{binary_path.name}"

    WriteUninstaller "$INSTDIR\\uninstall.exe"
SectionEnd

Section "Uninstall"
    Delete "$INSTDIR\\{binary_path.name}"
    Delete "$INSTDIR\\uninstall.exe"
    Delete "$SMPROGRAMS\\TurboSnail\\TurboSnail.lnk"
    RMDir "$SMPROGRAMS\\TurboSnail"
    RMDir "$INSTDIR"
SectionEnd
"""

        nsis_script_path = self.artifacts_dir / "installer.nsi"
        with open(nsis_script_path, "w") as f:
            f.write(nsis_script)

        # Run NSIS
        subprocess.run(["makensis", str(nsis_script_path)], check=True)

        return self.artifacts_dir / f"{package_name}.exe"

    def _create_tar_package(self, binary_path: Path, package_name: str) -> Path:
        """Create tar.gz package for Linux/macOS."""
        output_path = self.artifacts_dir / f"{package_name}.tar.gz"

        with tarfile.open(output_path, "w:gz") as tar:
            tar.add(binary_path, arcname=binary_path.name)

        return output_path

    def create_development_package(self, build_dir: Path, package_name: str) -> Path:
        """Create a development package with debug symbols and headers."""
        output_path = self.artifacts_dir / f"{package_name}.zip"

        with zipfile.ZipFile(output_path, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as zipf:
            # Add binaries with debug symbols
            for root, dirs, files in os.walk(build_dir / "bin"):
                for file in files:
                    if file.endswith((".exe", ".dll", ".so", ".dylib")):
                        file_path = Path(root) / file
                        arcname = Path("bin") / file
                        zipf.write(file_path, arcname)

            # Add headers
            for root, dirs, files in os.walk("include"):
                for file in files:
                    if file.endswith((".h", ".hpp", ".hxx")):
                        file_path = Path(root) / file
                        arcname = file_path.relative_to("include")
                        zipf.write(file_path, arcname)

            # Add CMake config files
            for root, dirs, files in os.walk(build_dir):
                for file in files:
                    if file.endswith((".cmake", ".pc")):
                        file_path = Path(root) / file
                        arcname = file_path.relative_to(build_dir)
                        zipf.write(file_path, arcname)

        return output_path

    def generate_artifact_manifest(self) -> Dict:
        """Generate a manifest of all artifacts."""
        manifest = {
            "version": self.version,
            "timestamp": self.timestamp,
            "platform": f"{self.system}-{self.machine}",
            "artifacts": []
        }

        for artifact_file in self.artifacts_dir.glob("*"):
            if artifact_file.is_file():
                checksums = self.generate_checksums(artifact_file)
                artifact_info = {
                    "filename": artifact_file.name,
                    "size": artifact_file.stat().st_size,
                    "checksums": checksums,
                    "type": self._get_artifact_type(artifact_file),
                    "platform": self.system
                }
                manifest["artifacts"].append(artifact_info)

        return manifest

    def _get_artifact_type(self, file_path: Path) -> str:
        """Determine artifact type from file extension."""
        if file_path.suffix == ".exe":
            return "installer"
        elif file_path.suffix == ".zip":
            return "portable"
        elif file_path.suffix == ".tar.gz":
            return "package"
        elif file_path.suffix == ".json":
            return "manifest"
        else:
            return "unknown"

    def build_all_artifacts(self) -> Dict:
        """Build all distribution artifacts."""
        print(f"Building artifacts for {self.system}-{self.machine}")

        # Platform-specific binary names
        if self.system == "windows":
            binary_name = "turbo_snail_gui.exe"
            portable_name = f"turbo-snail-{self.version}-{self.system}-portable"
            installer_name = f"turbo-snail-{self.version}-{self.system}-installer"
            dev_name = f"turbo-snail-{self.version}-{self.system}-dev"
        else:
            binary_name = "turbo_snail_gui"
            portable_name = f"turbo-snail-{self.version}-{self.system}-{self.machine}-portable"
            installer_name = f"turbo-snail-{self.version}-{self.system}-{self.machine}-installer"
            dev_name = f"turbo-snail-{self.version}-{self.system}-{self.machine}-dev"

        # Find build artifacts
        binary_path = self.build_dir / "bin" / binary_name
        if not binary_path.exists():
            raise FileNotFoundError(f"Binary not found: {binary_path}")

        # Create packages
        portable_package = self.create_portable_package(binary_path.parent, portable_name)
        installer_package = self.create_installer_package(binary_path, installer_name)
        dev_package = self.create_development_package(self.build_dir, dev_name)

        # Generate manifest
        manifest = self.generate_artifact_manifest()

        # Save manifest
        manifest_path = self.artifacts_dir / f"artifacts-{self.timestamp}.json"
        with open(manifest_path, "w") as f:
            json.dump(manifest, f, indent=2)

        print(f"Artifacts built successfully:")
        print(f"  - Portable: {portable_package}")
        print(f"  - Installer: {installer_package}")
        print(f"  - Development: {dev_package}")
        print(f"  - Manifest: {manifest_path}")

        return manifest

def main():
    """Main entry point."""
    if len(sys.argv) > 1:
        build_dir = sys.argv[1]
    else:
        build_dir = "build"

    builder = ArtifactBuilder(build_dir)

    try:
        manifest = builder.build_all_artifacts()
        print(f"\nBuild completed successfully!")
        print(f"Version: {manifest['version']}")
        print(f"Platform: {manifest['platform']}")
        print(f"Artifacts: {len(manifest['artifacts'])}")

        return 0
    except Exception as e:
        print(f"Error building artifacts: {e}", file=sys.stderr)
        return 1

if __name__ == "__main__":
    sys.exit(main())