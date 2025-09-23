#!/usr/bin/env python3
"""
Monitoring and reporting dashboard for TurboSnail CI/CD pipeline.
Provides real-time monitoring and comprehensive reporting capabilities.
"""

import os
import sys
import json
import sqlite3
import subprocess
import threading
import time
from datetime import datetime, timedelta
from pathlib import Path
from typing import Dict, List, Optional, Any, Tuple
import argparse
import logging
from http.server import HTTPServer, SimpleHTTPRequestHandler
import socketserver
import webbrowser

class MonitoringDashboard:
    """Implements a comprehensive monitoring and reporting dashboard."""

    def __init__(self, data_dir: str = "dashboard_data"):
        self.data_dir = Path(data_dir)
        self.data_dir.mkdir(exist_ok=True)

        # Initialize database
        self.db_path = self.data_dir / "dashboard.db"
        self._init_database()

        # Configure logging
        logging.basicConfig(
            level=logging.INFO,
            format='%(asctime)s - %(name)s - %(levelname)s - %(message)s',
            handlers=[
                logging.FileHandler(self.data_dir / "dashboard.log"),
                logging.StreamHandler()
            ]
        )
        self.logger = logging.getLogger("Dashboard")

        # Dashboard configuration
        self.refresh_interval = 30  # seconds
        self.max_history_days = 30

    def _init_database(self):
        """Initialize the dashboard database."""
        with sqlite3.connect(self.db_path) as conn:
            conn.execute('''
                CREATE TABLE IF NOT EXISTS builds (
                    id INTEGER PRIMARY KEY AUTOINCREMENT,
                    timestamp TEXT NOT NULL,
                    build_id TEXT NOT NULL,
                    branch TEXT NOT NULL,
                    commit_hash TEXT NOT NULL,
                    status TEXT NOT NULL,
                    duration INTEGER,
                    platform TEXT,
                    build_type TEXT,
                    test_results TEXT,
                    coverage_percent REAL,
                    security_score REAL,
                    performance_score REAL
                )
            ''')

            conn.execute('''
                CREATE TABLE IF NOT EXISTS metrics (
                    id INTEGER PRIMARY KEY AUTOINCREMENT,
                    timestamp TEXT NOT NULL,
                    metric_name TEXT NOT NULL,
                    metric_value REAL NOT NULL,
                    build_id TEXT,
                    tags TEXT
                )
            ''')

            conn.execute('''
                CREATE TABLE IF NOT EXISTS alerts (
                    id INTEGER PRIMARY KEY AUTOINCREMENT,
                    timestamp TEXT NOT NULL,
                    alert_type TEXT NOT NULL,
                    severity TEXT NOT NULL,
                    message TEXT NOT NULL,
                    build_id TEXT,
                    resolved BOOLEAN DEFAULT FALSE,
                    resolved_timestamp TEXT
                )
            ''')

            conn.execute('''
                CREATE TABLE IF NOT EXISTS deployments (
                    id INTEGER PRIMARY KEY AUTOINCREMENT,
                    timestamp TEXT NOT NULL,
                    version TEXT NOT NULL,
                    environment TEXT NOT NULL,
                    status TEXT NOT NULL,
                    artifacts TEXT,
                    deployment_time INTEGER,
                    rollback BOOLEAN DEFAULT FALSE
                )
            ''')

    def record_build(self, build_data: Dict[str, Any]) -> int:
        """Record a build in the database."""
        try:
            with sqlite3.connect(self.db_path) as conn:
                cursor = conn.cursor()
                cursor.execute('''
                    INSERT INTO builds (
                        timestamp, build_id, branch, commit_hash, status,
                        duration, platform, build_type, test_results,
                        coverage_percent, security_score, performance_score
                    ) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
                ''', (
                    build_data.get("timestamp", datetime.now().isoformat()),
                    build_data.get("build_id", ""),
                    build_data.get("branch", ""),
                    build_data.get("commit_hash", ""),
                    build_data.get("status", "unknown"),
                    build_data.get("duration", 0),
                    build_data.get("platform", ""),
                    build_data.get("build_type", ""),
                    json.dumps(build_data.get("test_results", {})),
                    build_data.get("coverage_percent", 0.0),
                    build_data.get("security_score", 0.0),
                    build_data.get("performance_score", 0.0)
                ))
                return cursor.lastrowid
        except Exception as e:
            self.logger.error(f"Error recording build: {e}")
            return -1

    def record_metric(self, metric_name: str, metric_value: float, build_id: str = None, tags: Dict[str, str] = None):
        """Record a metric value."""
        try:
            with sqlite3.connect(self.db_path) as conn:
                conn.execute('''
                    INSERT INTO metrics (timestamp, metric_name, metric_value, build_id, tags)
                    VALUES (?, ?, ?, ?, ?)
                ''', (
                    datetime.now().isoformat(),
                    metric_name,
                    metric_value,
                    build_id,
                    json.dumps(tags or {})
                ))
        except Exception as e:
            self.logger.error(f"Error recording metric {metric_name}: {e}")

    def record_alert(self, alert_type: str, severity: str, message: str, build_id: str = None) -> int:
        """Record an alert."""
        try:
            with sqlite3.connect(self.db_path) as conn:
                cursor = conn.cursor()
                cursor.execute('''
                    INSERT INTO alerts (timestamp, alert_type, severity, message, build_id)
                    VALUES (?, ?, ?, ?, ?)
                ''', (
                    datetime.now().isoformat(),
                    alert_type,
                    severity,
                    message,
                    build_id
                ))
                return cursor.lastrowid
        except Exception as e:
            self.logger.error(f"Error recording alert: {e}")
            return -1

    def record_deployment(self, deployment_data: Dict[str, Any]) -> int:
        """Record a deployment."""
        try:
            with sqlite3.connect(self.db_path) as conn:
                cursor = conn.cursor()
                cursor.execute('''
                    INSERT INTO deployments (
                        timestamp, version, environment, status,
                        artifacts, deployment_time, rollback
                    ) VALUES (?, ?, ?, ?, ?, ?, ?)
                ''', (
                    deployment_data.get("timestamp", datetime.now().isoformat()),
                    deployment_data.get("version", ""),
                    deployment_data.get("environment", ""),
                    deployment_data.get("status", "unknown"),
                    json.dumps(deployment_data.get("artifacts", [])),
                    deployment_data.get("deployment_time", 0),
                    deployment_data.get("rollback", False)
                ))
                return cursor.lastrowid
        except Exception as e:
            self.logger.error(f"Error recording deployment: {e}")
            return -1

    def get_build_history(self, days: int = 7) -> List[Dict[str, Any]]:
        """Get build history for the specified number of days."""
        try:
            with sqlite3.connect(self.db_path) as conn:
                conn.row_factory = sqlite3.Row
                cursor = conn.cursor()

                since_date = (datetime.now() - timedelta(days=days)).isoformat()
                cursor.execute('''
                    SELECT * FROM builds
                    WHERE timestamp >= ?
                    ORDER BY timestamp DESC
                    LIMIT 100
                ''', (since_date,))

                return [dict(row) for row in cursor.fetchall()]
        except Exception as e:
            self.logger.error(f"Error getting build history: {e}")
            return []

    def get_metrics_summary(self, metric_name: str, hours: int = 24) -> Dict[str, Any]:
        """Get summary statistics for a metric."""
        try:
            with sqlite3.connect(self.db_path) as conn:
                cursor = conn.cursor()

                since_date = (datetime.now() - timedelta(hours=hours)).isoformat()
                cursor.execute('''
                    SELECT
                        COUNT(*) as count,
                        AVG(metric_value) as avg_value,
                        MIN(metric_value) as min_value,
                        MAX(metric_value) as max_value
                    FROM metrics
                    WHERE metric_name = ? AND timestamp >= ?
                ''', (metric_name, since_date))

                result = cursor.fetchone()
                return {
                    "count": result[0],
                    "avg_value": result[1] or 0.0,
                    "min_value": result[2] or 0.0,
                    "max_value": result[3] or 0.0
                }
        except Exception as e:
            self.logger.error(f"Error getting metrics summary: {e}")
            return {}

    def get_active_alerts(self) -> List[Dict[str, Any]]:
        """Get active (unresolved) alerts."""
        try:
            with sqlite3.connect(self.db_path) as conn:
                conn.row_factory = sqlite3.Row
                cursor = conn.cursor()

                cursor.execute('''
                    SELECT * FROM alerts
                    WHERE resolved = FALSE
                    ORDER BY timestamp DESC
                    LIMIT 50
                ''')

                return [dict(row) for row in cursor.fetchall()]
        except Exception as e:
            self.logger.error(f"Error getting active alerts: {e}")
            return []

    def get_deployment_history(self, days: int = 30) -> List[Dict[str, Any]]:
        """Get deployment history."""
        try:
            with sqlite3.connect(self.db_path) as conn:
                conn.row_factory = sqlite3.Row
                cursor = conn.cursor()

                since_date = (datetime.now() - timedelta(days=days)).isoformat()
                cursor.execute('''
                    SELECT * FROM deployments
                    WHERE timestamp >= ?
                    ORDER BY timestamp DESC
                    LIMIT 50
                ''', (since_date,))

                return [dict(row) for row in cursor.fetchall()]
        except Exception as e:
            self.logger.error(f"Error getting deployment history: {e}")
            return []

    def generate_dashboard_html(self) -> str:
        """Generate HTML dashboard."""
        # Get data
        build_history = self.get_build_history()
        active_alerts = self.get_active_alerts()
        deployment_history = self.get_deployment_history()

        # Calculate statistics
        total_builds = len(build_history)
        successful_builds = len([b for b in build_history if b["status"] == "success"])
        success_rate = (successful_builds / total_builds * 100) if total_builds > 0 else 0

        avg_coverage = 0.0
        if build_history:
            coverage_values = [b["coverage_percent"] for b in build_history if b["coverage_percent"] > 0]
            avg_coverage = sum(coverage_values) / len(coverage_values) if coverage_values else 0.0

        # Generate HTML
        html = f"""
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>TurboSnail CI/CD Dashboard</title>
    <style>
        body {{
            font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif;
            margin: 0;
            padding: 20px;
            background-color: #f5f5f5;
        }}
        .container {{
            max-width: 1200px;
            margin: 0 auto;
        }}
        .header {{
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            color: white;
            padding: 30px;
            border-radius: 10px;
            margin-bottom: 30px;
            text-align: center;
        }}
        .metrics {{
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(250px, 1fr));
            gap: 20px;
            margin-bottom: 30px;
        }}
        .metric {{
            background: white;
            padding: 20px;
            border-radius: 10px;
            box-shadow: 0 2px 10px rgba(0,0,0,0.1);
            text-align: center;
        }}
        .metric h3 {{
            margin: 0 0 10px 0;
            color: #333;
        }}
        .metric .value {{
            font-size: 2em;
            font-weight: bold;
            color: #667eea;
        }}
        .section {{
            background: white;
            padding: 20px;
            border-radius: 10px;
            box-shadow: 0 2px 10px rgba(0,0,0,0.1);
            margin-bottom: 30px;
        }}
        .section h2 {{
            margin-top: 0;
            color: #333;
        }}
        .build-item {{
            padding: 10px;
            border-bottom: 1px solid #eee;
            display: flex;
            justify-content: space-between;
            align-items: center;
        }}
        .build-status {{
            padding: 4px 8px;
            border-radius: 4px;
            font-size: 0.8em;
            font-weight: bold;
        }}
        .status-success {{ background-color: #d4edda; color: #155724; }}
        .status-failure {{ background-color: #f8d7da; color: #721c24; }}
        .status-running {{ background-color: #fff3cd; color: #856404; }}
        .alert-item {{
            padding: 10px;
            border-left: 4px solid;
            margin-bottom: 10px;
        }}
        .alert-critical {{ border-color: #dc3545; background-color: #f8d7da; }}
        .alert-high {{ border-color: #fd7e14; background-color: #fff3cd; }}
        .alert-medium {{ border-color: #ffc107; background-color: #fff3cd; }}
        .refresh-info {{
            text-align: center;
            color: #666;
            margin-top: 20px;
        }}
    </style>
    <script>
        setTimeout(function() {{
            location.reload();
        }}, {self.refresh_interval * 1000});
    </script>
</head>
<body>
    <div class="container">
        <div class="header">
            <h1>🐌 TurboSnail CI/CD Dashboard</h1>
            <p>Real-time monitoring and reporting</p>
        </div>

        <div class="metrics">
            <div class="metric">
                <h3>Build Success Rate</h3>
                <div class="value">{success_rate:.1f}%</div>
                <div>{successful_builds}/{total_builds} builds</div>
            </div>
            <div class="metric">
                <h3>Average Coverage</h3>
                <div class="value">{avg_coverage:.1f}%</div>
                <div>Last 7 days</div>
            </div>
            <div class="metric">
                <h3>Active Alerts</h3>
                <div class="value">{len(active_alerts)}</div>
                <div>Need attention</div>
            </div>
            <div class="metric">
                <h3>Recent Deployments</h3>
                <div class="value">{len(deployment_history)}</div>
                <div>Last 30 days</div>
            </div>
        </div>

        <div class="section">
            <h2>🔧 Recent Builds</h2>
"""

        for build in build_history[:10]:
            status_class = f"status-{build['status']}"
            timestamp = datetime.fromisoformat(build['timestamp']).strftime("%Y-%m-%d %H:%M")
            html += f"""
            <div class="build-item">
                <div>
                    <strong>{build['build_id']}</strong>
                    <span class="build-status {status_class}">{build['status']}</span>
                </div>
                <div>
                    <small>{build['branch']} • {timestamp}</small>
                </div>
            </div>
"""

        html += """
        </div>

        <div class="section">
            <h2>🚨 Active Alerts</h2>
"""

        if active_alerts:
            for alert in active_alerts:
                alert_class = f"alert-{alert['severity'].lower()}"
                timestamp = datetime.fromisoformat(alert['timestamp']).strftime("%Y-%m-%d %H:%M")
                html += f"""
                <div class="alert-item {alert_class}">
                    <strong>{alert['alert_type']}</strong> - {alert['message']}
                    <br><small>{timestamp}</small>
                </div>
"""
        else:
            html += "<p>No active alerts 🎉</p>"

        html += """
        </div>

        <div class="section">
            <h2>🚀 Recent Deployments</h2>
"""

        for deployment in deployment_history[:5]:
            timestamp = datetime.fromisoformat(deployment['timestamp']).strftime("%Y-%m-%d %H:%M")
            status_class = "status-success" if deployment["status"] == "success" else "status-failure"
            html += f"""
            <div class="build-item">
                <div>
                    <strong>{deployment['version']}</strong>
                    <span class="build-status {status_class}">{deployment['status']}</span>
                </div>
                <div>
                    <small>{deployment['environment']} • {timestamp}</small>
                </div>
            </div>
"""

        html += f"""
        </div>

        <div class="refresh-info">
            <p>Last updated: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')} (Auto-refresh every {self.refresh_interval}s)</p>
        </div>
    </div>
</body>
</html>
"""
        return html

    def start_dashboard_server(self, port: int = 8080, open_browser: bool = True):
        """Start the dashboard web server."""
        class DashboardHandler(SimpleHTTPRequestHandler):
            def __init__(self, *args, dashboard=None, **kwargs):
                self.dashboard = dashboard
                super().__init__(*args, **kwargs)

            def do_GET(self):
                if self.path == '/' or self.path == '/dashboard':
                    html = self.dashboard.generate_dashboard_html()
                    self.send_response(200)
                    self.send_header('Content-type', 'text/html')
                    self.end_headers()
                    self.wfile.write(html.encode())
                else:
                    super().do_GET()

        def handler(*args, **kwargs):
            DashboardHandler(*args, dashboard=self, **kwargs)

        with socketserver.TCPServer(("", port), handler) as httpd:
            url = f"http://localhost:{port}"
            self.logger.info(f"Dashboard started at {url}")

            if open_browser:
                webbrowser.open(url)

            print(f"Dashboard running at {url}")
            print("Press Ctrl+C to stop")

            try:
                httpd.serve_forever()
            except KeyboardInterrupt:
                self.logger.info("Dashboard server stopped")

    def monitor_ci_cd_pipeline(self):
        """Monitor the CI/CD pipeline continuously."""
        self.logger.info("Starting CI/CD pipeline monitoring")

        while True:
            try:
                # Check for new builds
                self._check_for_new_builds()

                # Check for quality gate violations
                self._check_quality_gates()

                # Check for security alerts
                self._check_security_alerts()

                # Sleep for monitoring interval
                time.sleep(self.refresh_interval)

            except Exception as e:
                self.logger.error(f"Error in monitoring loop: {e}")
                time.sleep(60)  # Wait before retrying

    def _check_for_new_builds(self):
        """Check for new builds and record them."""
        # This would typically integrate with your CI/CD system
        # For now, it's a placeholder
        pass

    def _check_quality_gates(self):
        """Check for quality gate violations."""
        # This would check recent build results for quality gate violations
        # For now, it's a placeholder
        pass

    def _check_security_alerts(self):
        """Check for security alerts."""
        # This would check recent security scan results
        # For now, it's a placeholder
        pass

def main():
    """Main entry point."""
    parser = argparse.ArgumentParser(description="TurboSnail CI/CD Dashboard")
    parser.add_argument("--data-dir", default="dashboard_data", help="Dashboard data directory")
    parser.add_argument("--port", type=int, default=8080, help="Dashboard server port")
    parser.add_argument("--no-browser", action="store_true", help="Don't open browser")
    parser.add_argument("--monitor", action="store_true", help="Run in monitoring mode")

    args = parser.parse_args()

    dashboard = MonitoringDashboard(args.data_dir)

    if args.monitor:
        dashboard.monitor_ci_cd_pipeline()
    else:
        dashboard.start_dashboard_server(args.port, not args.no_browser)

if __name__ == "__main__":
    sys.exit(main())