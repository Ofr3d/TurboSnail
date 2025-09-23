#!/usr/bin/env python3
"""
Artifact deployment script for TurboSnail CI/CD pipeline.
Handles deployment to multiple channels including GitHub Releases, Steam, etc.
"""

import os
import sys
import json
import shutil
import argparse
import subprocess
from pathlib import Path
from typing import Dict, List, Optional, Tuple
import requests
import hashlib
from datetime import datetime

class ArtifactDeployer:
    """Handles deployment of build artifacts to various channels."""

    def __init__(self, artifacts_dir: str = "artifacts"):
        self.artifacts_dir = Path(artifacts_dir)
        self.github_token = os.getenv("GITHUB_TOKEN")
        self.steamworks_sdk = os.getenv("STEAMWORKS_SDK_PATH")
        self.deploy_channels = ["github", "steam", "website"]

    def load_manifest(self, manifest_file: str = None) -> Dict:
        """Load artifact manifest."""
        if manifest_file is None:
            # Find the latest manifest
            manifests = list(self.artifacts_dir.glob("artifacts-*.json"))
            if not manifests:
                raise FileNotFoundError("No artifact manifest found")
            manifest_file = max(manifests, key=lambda p: p.stat().st_mtime)

        with open(manifest_file, "r") as f:
            return json.load(f)

    def deploy_to_github(self, manifest: Dict, tag_name: str = None, prerelease: bool = False) -> bool:
        """Deploy artifacts to GitHub Releases."""
        if not self.github_token:
            print("GitHub token not provided, skipping GitHub deployment")
            return False

        try:
            # Create or get release
            if tag_name is None:
                tag_name = f"v{manifest['version']}"

            release_id = self._create_github_release(tag_name, manifest, prerelease)

            # Upload artifacts
            for artifact in manifest["artifacts"]:
                artifact_path = self.artifacts_dir / artifact["filename"]
                if artifact_path.exists():
                    self._upload_github_asset(release_id, artifact_path, artifact["type"])

            print(f"Successfully deployed to GitHub: {tag_name}")
            return True

        except Exception as e:
            print(f"Error deploying to GitHub: {e}")
            return False

    def _create_github_release(self, tag_name: str, manifest: Dict, prerelease: bool) -> int:
        """Create a GitHub release."""
        repo = os.getenv("GITHUB_REPOSITORY", "your-username/turbo-snail")

        release_data = {
            "tag_name": tag_name,
            "name": f"TurboSnail {manifest['version']}",
            "body": self._generate_release_notes(manifest),
            "draft": False,
            "prerelease": prerelease,
            "generate_release_notes": True
        }

        response = requests.post(
            f"https://api.github.com/repos/{repo}/releases",
            headers={
                "Authorization": f"token {self.github_token}",
                "Accept": "application/vnd.github.v3+json"
            },
            json=release_data
        )

        if response.status_code == 201:
            return response.json()["id"]
        elif response.status_code == 422:
            # Release already exists, get its ID
            existing = requests.get(
                f"https://api.github.com/repos/{repo}/releases/tags/{tag_name}",
                headers={"Authorization": f"token {self.github_token}"}
            )
            if existing.status_code == 200:
                return existing.json()["id"]

        raise Exception(f"Failed to create release: {response.status_code} - {response.text}")

    def _upload_github_asset(self, release_id: int, asset_path: Path, asset_type: str) -> bool:
        """Upload an asset to GitHub release."""
        repo = os.getenv("GITHUB_REPOSITORY", "your-username/turbo-snail")

        with open(asset_path, "rb") as f:
            response = requests.post(
                f"https://uploads.github.com/repos/{repo}/releases/{release_id}/assets",
                headers={
                    "Authorization": f"token {self.github_token}",
                    "Accept": "application/vnd.github.v3+json",
                    "Content-Type": "application/octet-stream"
                },
                params={"name": asset_path.name},
                data=f
            )

        if response.status_code == 201:
            print(f"  Uploaded {asset_path.name} ({asset_type})")
            return True
        else:
            print(f"  Failed to upload {asset_path.name}: {response.status_code}")
            return False

    def _generate_release_notes(self, manifest: Dict) -> str:
        """Generate release notes from manifest."""
        notes = f"""## TurboSnail Release {manifest['version']}

### What's New
- Latest features and improvements
- Performance optimizations
- Bug fixes and stability improvements

### Installation
- Download the installer for your platform
- Extract portable packages to use immediately

### System Requirements
- Windows 10+, macOS 10.14+, or Linux
- 8GB RAM recommended
- 2GB free disk space

### Artifacts
"""

        for artifact in manifest["artifacts"]:
            size_mb = artifact["size"] / (1024 * 1024)
            notes += f"- **{artifact['filename']}** ({size_mb:.1f} MB) - {artifact['type']} for {artifact['platform']}\\n"

        notes += """
### Verification
All artifacts are cryptographically signed. Verify checksums before installation.

### Support
- Documentation: [GitHub Wiki](https://github.com/your-username/turbo-snail/wiki)
- Issues: [GitHub Issues](https://github.com/your-username/turbo-snail/issues)
- Discord: [Community Server](https://discord.gg/turbo-snail)

---

**SHA256 Checksums:**
"""
        for artifact in manifest["artifacts"]:
            notes += f"{artifact['filename']}: {artifact['checksums']['sha256']}\\n"

        return notes

    def deploy_to_steam(self, manifest: Dict) -> bool:
        """Deploy artifacts to Steam."""
        if not self.steamworks_sdk:
            print("Steamworks SDK not provided, skipping Steam deployment")
            return False

        try:
            # This is a placeholder for Steam deployment
            # In a real implementation, this would use the Steamworks SDK
            # to upload builds to Steam

            print("Steam deployment not fully implemented yet")
            return False

        except Exception as e:
            print(f"Error deploying to Steam: {e}")
            return False

    def deploy_to_website(self, manifest: Dict) -> bool:
        """Deploy artifacts to website."""
        try:
            # This is a placeholder for website deployment
            # In a real implementation, this would upload to a CDN
            # and update download links

            print("Website deployment not fully implemented yet")
            return False

        except Exception as e:
            print(f"Error deploying to website: {e}")
            return False

    def generate_deployment_report(self, manifest: Dict, results: Dict) -> Path:
        """Generate a deployment report."""
        report = {
            "deployment": {
                "timestamp": datetime.now().isoformat(),
                "version": manifest["version"],
                "platform": manifest["platform"],
                "results": results
            },
            "artifacts": manifest["artifacts"]
        }

        report_path = self.artifacts_dir / f"deployment-{manifest['timestamp']}.json"
        with open(report_path, "w") as f:
            json.dump(report, f, indent=2)

        return report_path

    def deploy_all(self, channels: List[str] = None, tag_name: str = None, prerelease: bool = False) -> Dict:
        """Deploy artifacts to all specified channels."""
        if channels is None:
            channels = self.deploy_channels

        print(f"Starting deployment for version {tag_name or 'latest'}")

        # Load manifest
        manifest = self.load_manifest()
        print(f"Loaded manifest for {manifest['version']} on {manifest['platform']}")

        # Deploy to each channel
        results = {}
        for channel in channels:
            print(f"\nDeploying to {channel}...")
            if channel == "github":
                results[channel] = self.deploy_to_github(manifest, tag_name, prerelease)
            elif channel == "steam":
                results[channel] = self.deploy_to_steam(manifest)
            elif channel == "website":
                results[channel] = self.deploy_to_website(manifest)
            else:
                print(f"Unknown channel: {channel}")
                results[channel] = False

        # Generate report
        report_path = self.generate_deployment_report(manifest, results)

        # Summary
        print(f"\nDeployment Summary:")
        for channel, success in results.items():
            status = "✓" if success else "✗"
            print(f"  {status} {channel}")

        print(f"\nReport saved to: {report_path}")
        return results

def main():
    """Main entry point."""
    parser = argparse.ArgumentParser(description="Deploy TurboSnail artifacts")
    parser.add_argument("--artifacts-dir", default="artifacts", help="Artifacts directory")
    parser.add_argument("--channels", nargs="+", help="Deployment channels")
    parser.add_argument("--tag-name", help="Release tag name")
    parser.add_argument("--prerelease", action="store_true", help="Mark as prerelease")
    parser.add_argument("--manifest", help="Specific manifest file to use")

    args = parser.parse_args()

    deployer = ArtifactDeployer(args.artifacts_dir)

    try:
        if args.manifest:
            manifest = deployer.load_manifest(args.manifest)
        else:
            manifest = deployer.load_manifest()

        results = deployer.deploy_all(args.channels, args.tag_name, args.prerelease)

        if all(results.values()):
            print("All deployments completed successfully!")
            return 0
        else:
            print("Some deployments failed")
            return 1

    except Exception as e:
        print(f"Deployment failed: {e}", file=sys.stderr)
        return 1

if __name__ == "__main__":
    sys.exit(main())