#!/usr/bin/env python3
"""
Performance benchmarking automation for TurboSnail CI/CD pipeline.
Implements automated performance testing, regression detection, and reporting.
"""

import os
import sys
import json
import subprocess
import statistics
import sqlite3
import threading
import time
from datetime import datetime, timedelta
from pathlib import Path
from typing import Dict, List, Optional, Any, Tuple
import argparse
import logging
import matplotlib.pyplot as plt
import numpy as np

class PerformanceAutomation:
    """Implements automated performance benchmarking and analysis."""

    def __init__(self, data_dir: str = "performance_data"):
        self.data_dir = Path(data_dir)
        self.data_dir.mkdir(exist_ok=True)

        # Initialize database
        self.db_path = self.data_dir / "performance.db"
        self._init_database()

        # Configure logging
        logging.basicConfig(
            level=logging.INFO,
            format='%(asctime)s - %(name)s - %(levelname)s - %(message)s',
            handlers=[
                logging.FileHandler(self.data_dir / "performance.log"),
                logging.StreamHandler()
            ]
        )
        self.logger = logging.getLogger("PerformanceAutomation")

        # Performance thresholds
        self.thresholds = {
            "max_regression_percent": 5.0,
            "min_improvement_percent": 2.0,
            "max_execution_time": 300.0,  # 5 minutes
            "memory_limit_mb": 4096,  # 4GB
            "cpu_limit_percent": 80.0
        }

    def _init_database(self):
        """Initialize the performance database."""
        with sqlite3.connect(self.db_path) as conn:
            conn.execute('''
                CREATE TABLE IF NOT EXISTS benchmarks (
                    id INTEGER PRIMARY KEY AUTOINCREMENT,
                    timestamp TEXT NOT NULL,
                    build_id TEXT NOT NULL,
                    branch TEXT NOT NULL,
                    commit_hash TEXT NOT NULL,
                    benchmark_name TEXT NOT NULL,
                    execution_time REAL,
                    memory_usage_mb REAL,
                    cpu_usage_percent REAL,
                    iterations INTEGER,
                    status TEXT NOT NULL,
                    metadata TEXT
                )
            ''')

            conn.execute('''
                CREATE TABLE IF NOT EXISTS baselines (
                    id INTEGER PRIMARY KEY AUTOINCREMENT,
                    benchmark_name TEXT NOT NULL,
                    baseline_time REAL NOT NULL,
                    baseline_memory REAL NOT NULL,
                    baseline_cpu REAL NOT NULL,
                    build_id TEXT NOT NULL,
                    timestamp TEXT NOT NULL,
                    is_active BOOLEAN DEFAULT TRUE
                )
            ''')

            conn.execute('''
                CREATE TABLE IF NOT EXISTS regressions (
                    id INTEGER PRIMARY KEY AUTOINCREMENT,
                    timestamp TEXT NOT NULL,
                    benchmark_name TEXT NOT NULL,
                    current_build_id TEXT NOT NULL,
                    baseline_build_id TEXT NOT NULL,
                    regression_percent REAL NOT NULL,
                    severity TEXT NOT NULL,
                    description TEXT,
                    status TEXT DEFAULT 'active',
                    metadata TEXT
                )
            ''')

            conn.execute('''
                CREATE TABLE IF NOT EXISTS trends (
                    id INTEGER PRIMARY KEY AUTOINCREMENT,
                    timestamp TEXT NOT NULL,
                    benchmark_name TEXT NOT NULL,
                    metric_name TEXT NOT NULL,
                    metric_value REAL NOT NULL,
                    period_days INTEGER NOT NULL,
                    trend_type TEXT NOT NULL
                )
            ''')

    def run_benchmark(self, benchmark_name: str, executable_path: str,
                    args: List[str] = None, iterations: int = 5) -> Dict[str, Any]:
        """Run a single benchmark and record results."""
        self.logger.info(f"Running benchmark: {benchmark_name}")

        if args is None:
            args = []

        results = {
            "executions": [],
            "summary": {},
            "status": "success"
        }

        try:
            for i in range(iterations):
                self.logger.info(f"Execution {i+1}/{iterations}")

                # Run the benchmark
                cmd = [executable_path] + args + ["--benchmark_format=json"]
                result = subprocess.run(
                    cmd,
                    capture_output=True,
                    text=True,
                    timeout=self.thresholds["max_execution_time"]
                )

                if result.returncode != 0:
                    raise Exception(f"Benchmark failed: {result.stderr}")

                # Parse results
                execution_data = self._parse_benchmark_result(result.stdout)
                results["executions"].append(execution_data)

            # Calculate summary statistics
            results["summary"] = self._calculate_summary(results["executions"])

            # Record in database
            self._record_benchmark_result(benchmark_name, results, iterations)

        except Exception as e:
            self.logger.error(f"Benchmark {benchmark_name} failed: {e}")
            results["status"] = "failed"
            results["error"] = str(e)

        return results

    def _parse_benchmark_result(self, output: str) -> Dict[str, Any]:
        """Parse benchmark JSON output."""
        try:
            data = json.loads(output)

            # Extract timing information
            real_time = data.get("real_time", 0) or data.get("cpu_time", 0)
            memory_usage = data.get("memory_usage", 0)
            cpu_usage = data.get("cpu_usage", 0)

            return {
                "real_time": real_time,
                "cpu_time": data.get("cpu_time", real_time),
                "memory_usage_mb": memory_usage / (1024 * 1024) if memory_usage else 0,
                "cpu_usage_percent": cpu_usage,
                "timestamp": datetime.now().isoformat()
            }
        except Exception as e:
            self.logger.error(f"Error parsing benchmark result: {e}")
            return {
                "real_time": 0,
                "cpu_time": 0,
                "memory_usage_mb": 0,
                "cpu_usage_percent": 0,
                "timestamp": datetime.now().isoformat()
            }

    def _calculate_summary(self, executions: List[Dict[str, Any]]) -> Dict[str, Any]:
        """Calculate summary statistics for benchmark executions."""
        if not executions:
            return {}

        real_times = [ex["real_time"] for ex in executions if ex["real_time"] > 0]
        memory_usage = [ex["memory_usage_mb"] for ex in executions if ex["memory_usage_mb"] > 0]
        cpu_usage = [ex["cpu_usage_percent"] for ex in executions if ex["cpu_usage_percent"] > 0]

        summary = {
            "executions": len(executions),
            "real_time": {
                "mean": statistics.mean(real_times) if real_times else 0,
                "median": statistics.median(real_times) if real_times else 0,
                "std_dev": statistics.stdev(real_times) if len(real_times) > 1 else 0,
                "min": min(real_times) if real_times else 0,
                "max": max(real_times) if real_times else 0
            },
            "memory_usage_mb": {
                "mean": statistics.mean(memory_usage) if memory_usage else 0,
                "median": statistics.median(memory_usage) if memory_usage else 0,
                "std_dev": statistics.stdev(memory_usage) if len(memory_usage) > 1 else 0,
                "min": min(memory_usage) if memory_usage else 0,
                "max": max(memory_usage) if memory_usage else 0
            },
            "cpu_usage_percent": {
                "mean": statistics.mean(cpu_usage) if cpu_usage else 0,
                "median": statistics.median(cpu_usage) if cpu_usage else 0,
                "std_dev": statistics.stdev(cpu_usage) if len(cpu_usage) > 1 else 0,
                "min": min(cpu_usage) if cpu_usage else 0,
                "max": max(cpu_usage) if cpu_usage else 0
            }
        }

        return summary

    def _record_benchmark_result(self, benchmark_name: str, results: Dict[str, Any], iterations: int):
        """Record benchmark result in database."""
        try:
            summary = results["summary"]
            build_id = self._get_current_build_id()
            branch = self._get_current_branch()
            commit_hash = self._get_current_commit()

            with sqlite3.connect(self.db_path) as conn:
                conn.execute('''
                    INSERT INTO benchmarks (
                        timestamp, build_id, branch, commit_hash, benchmark_name,
                        execution_time, memory_usage_mb, cpu_usage_percent,
                        iterations, status, metadata
                    ) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
                ''', (
                    datetime.now().isoformat(),
                    build_id,
                    branch,
                    commit_hash,
                    benchmark_name,
                    summary["real_time"]["mean"],
                    summary["memory_usage_mb"]["mean"],
                    summary["cpu_usage_percent"]["mean"],
                    iterations,
                    results["status"],
                    json.dumps(results)
                ))

            # Check for regressions
            self._check_regressions(benchmark_name, summary["real_time"]["mean"])

        except Exception as e:
            self.logger.error(f"Error recording benchmark result: {e}")

    def _get_current_build_id(self) -> str:
        """Get current build ID."""
        # This would typically come from CI/CD environment variables
        return os.getenv("BUILD_ID", "manual")

    def _get_current_branch(self) -> str:
        """Get current git branch."""
        try:
            result = subprocess.run(["git", "rev-parse", "--abbrev-ref", "HEAD"],
                                   capture_output=True, text=True, check=True)
            return result.stdout.strip()
        except:
            return "unknown"

    def _get_current_commit(self) -> str:
        """Get current git commit hash."""
        try:
            result = subprocess.run(["git", "rev-parse", "HEAD"],
                                   capture_output=True, text=True, check=True)
            return result.stdout.strip()
        except:
            return "unknown"

    def _check_regressions(self, benchmark_name: str, current_time: float):
        """Check for performance regressions."""
        try:
            baseline = self._get_baseline(benchmark_name)
            if baseline is None:
                return

            regression_percent = ((current_time - baseline["baseline_time"]) / baseline["baseline_time"]) * 100

            if regression_percent > self.thresholds["max_regression_percent"]:
                severity = "high" if regression_percent > 10.0 else "medium"

                self._record_regression(
                    benchmark_name,
                    current_time,
                    baseline,
                    regression_percent,
                    severity
                )

                self.logger.warning(f"Performance regression detected in {benchmark_name}: {regression_percent:.2f}%")

        except Exception as e:
            self.logger.error(f"Error checking regressions: {e}")

    def _get_baseline(self, benchmark_name: str) -> Optional[Dict[str, Any]]:
        """Get baseline performance data for a benchmark."""
        try:
            with sqlite3.connect(self.db_path) as conn:
                conn.row_factory = sqlite3.Row
                cursor = conn.cursor()

                cursor.execute('''
                    SELECT * FROM baselines
                    WHERE benchmark_name = ? AND is_active = TRUE
                    ORDER BY timestamp DESC
                    LIMIT 1
                ''', (benchmark_name,))

                row = cursor.fetchone()
                if row:
                    return dict(row)
                return None

        except Exception as e:
            self.logger.error(f"Error getting baseline: {e}")
            return None

    def _record_regression(self, benchmark_name: str, current_time: float,
                          baseline: Dict[str, Any], regression_percent: float, severity: str):
        """Record a performance regression."""
        try:
            build_id = self._get_current_build_id()

            with sqlite3.connect(self.db_path) as conn:
                conn.execute('''
                    INSERT INTO regressions (
                        timestamp, benchmark_name, current_build_id,
                        baseline_build_id, regression_percent, severity,
                        description, metadata
                    ) VALUES (?, ?, ?, ?, ?, ?, ?, ?)
                ''', (
                    datetime.now().isoformat(),
                    benchmark_name,
                    build_id,
                    baseline["build_id"],
                    regression_percent,
                    severity,
                    f"Performance regression of {regression_percent:.2f}% detected",
                    json.dumps({
                        "current_time": current_time,
                        "baseline_time": baseline["baseline_time"],
                        "threshold": self.thresholds["max_regression_percent"]
                    })
                ))

        except Exception as e:
            self.logger.error(f"Error recording regression: {e}")

    def set_baseline(self, benchmark_name: str, build_id: str = None):
        """Set the current performance as baseline."""
        try:
            if build_id is None:
                build_id = self._get_current_build_id()

            # Get latest benchmark result
            with sqlite3.connect(self.db_path) as conn:
                conn.row_factory = sqlite3.Row
                cursor = conn.cursor()

                cursor.execute('''
                    SELECT * FROM benchmarks
                    WHERE benchmark_name = ? AND build_id = ?
                    ORDER BY timestamp DESC
                    LIMIT 1
                ''', (benchmark_name, build_id))

                row = cursor.fetchone()
                if row:
                    # Deactivate existing baselines
                    conn.execute('''
                        UPDATE baselines SET is_active = FALSE
                        WHERE benchmark_name = ?
                    ''', (benchmark_name,))

                    # Set new baseline
                    conn.execute('''
                        INSERT INTO baselines (
                            benchmark_name, baseline_time, baseline_memory,
                            baseline_cpu, build_id, timestamp, is_active
                        ) VALUES (?, ?, ?, ?, ?, ?, TRUE)
                    ''', (
                        benchmark_name,
                        row["execution_time"],
                        row["memory_usage_mb"],
                        row["cpu_usage_percent"],
                        row["build_id"],
                        datetime.now().isoformat()
                    ))

                    self.logger.info(f"Baseline set for {benchmark_name} using build {build_id}")
                else:
                    self.logger.error(f"No benchmark results found for {benchmark_name} and build {build_id}")

        except Exception as e:
            self.logger.error(f"Error setting baseline: {e}")

    def generate_performance_report(self, days: int = 7, output_format: str = "html") -> str:
        """Generate performance report."""
        try:
            since_date = (datetime.now() - timedelta(days=days)).isoformat()

            with sqlite3.connect(self.db_path) as conn:
                conn.row_factory = sqlite3.Row

                # Get benchmark results
                cursor = conn.cursor()
                cursor.execute('''
                    SELECT * FROM benchmarks
                    WHERE timestamp >= ?
                    ORDER BY timestamp DESC
                ''', (since_date,))

                benchmarks = [dict(row) for row in cursor.fetchall()]

                # Get regressions
                cursor.execute('''
                    SELECT * FROM regressions
                    WHERE timestamp >= ?
                    ORDER BY timestamp DESC
                ''', (since_date,))

                regressions = [dict(row) for row in cursor.fetchall()]

                # Get baselines
                cursor.execute('''
                    SELECT * FROM baselines
                    WHERE is_active = TRUE
                    ORDER BY timestamp DESC
                ''')

                baselines = [dict(row) for row in cursor.fetchall()]

            if output_format == "html":
                return self._generate_html_report(benchmarks, regressions, baselines, days)
            elif output_format == "json":
                return json.dumps({
                    "period_days": days,
                    "generated_at": datetime.now().isoformat(),
                    "benchmarks": benchmarks,
                    "regressions": regressions,
                    "baselines": baselines
                }, indent=2)
            else:
                raise ValueError(f"Unsupported output format: {output_format}")

        except Exception as e:
            self.logger.error(f"Error generating performance report: {e}")
            return f"Error generating report: {e}"

    def _generate_html_report(self, benchmarks: List[Dict], regressions: List[Dict],
                             baselines: List[Dict], days: int) -> str:
        """Generate HTML performance report."""
        html = f"""
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>TurboSnail Performance Report</title>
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
            background: linear-gradient(135deg, #28a745 0%, #20c997 100%);
            color: white;
            padding: 30px;
            border-radius: 10px;
            margin-bottom: 30px;
            text-align: center;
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
        .benchmark-item {{
            padding: 15px;
            border-bottom: 1px solid #eee;
        }}
        .benchmark-item:last-child {{
            border-bottom: none;
        }}
        .benchmark-header {{
            display: flex;
            justify-content: space-between;
            align-items: center;
            margin-bottom: 10px;
        }}
        .benchmark-name {{
            font-weight: bold;
            color: #333;
        }}
        .benchmark-stats {{
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(200px, 1fr));
            gap: 10px;
            margin-top: 10px;
        }}
        .stat {{
            background: #f8f9fa;
            padding: 10px;
            border-radius: 5px;
            text-align: center;
        }}
        .stat-label {{
            font-size: 0.9em;
            color: #666;
        }}
        .stat-value {{
            font-size: 1.2em;
            font-weight: bold;
            color: #28a745;
        }}
        .regression-item {{
            padding: 15px;
            border-left: 4px solid #dc3545;
            margin-bottom: 10px;
            background-color: #f8d7da;
        }}
        .baseline-item {{
            padding: 15px;
            border-left: 4px solid #28a745;
            margin-bottom: 10px;
            background-color: #d4edda;
        }}
        .severity-high {{ color: #dc3545; font-weight: bold; }}
        .severity-medium {{ color: #fd7e14; font-weight: bold; }}
        .severity-low {{ color: #ffc107; font-weight: bold; }}
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <h1>📊 Performance Report</h1>
            <p>Last {days} days • Generated on {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}</p>
        </div>

        <div class="section">
            <h2>🚨 Performance Regressions</h2>
"""

        if regressions:
            for regression in regressions:
                severity_class = f"severity-{regression['severity']}"
                html += f"""
            <div class="regression-item">
                <div>
                    <strong>{regression['benchmark_name']}</strong>
                    <span class="{severity_class}">{regression['severity'].upper()}</span>
                </div>
                <div>Regression: {regression['regression_percent']:.2f}%</div>
                <div>Build: {regression['current_build_id']} vs {regression['baseline_build_id']}</div>
                <div><small>{datetime.fromisoformat(regression['timestamp']).strftime('%Y-%m-%d %H:%M')}</small></div>
            </div>
"""
        else:
            html += "<p>No performance regressions detected 🎉</p>"

        html += """
        </div>

        <div class="section">
            <h2>🎯 Current Baselines</h2>
"""

        for baseline in baselines:
            html += f"""
            <div class="baseline-item">
                <div>
                    <strong>{baseline['benchmark_name']}</strong>
                </div>
                <div>Execution Time: {baseline['baseline_time']:.2f}ms</div>
                <div>Memory: {baseline['baseline_memory']:.2f}MB</div>
                <div>CPU: {baseline['baseline_cpu']:.2f}%</div>
                <div>Build: {baseline['build_id']}</div>
                <div><small>{datetime.fromisoformat(baseline['timestamp']).strftime('%Y-%m-%d %H:%M')}</small></div>
            </div>
"""

        html += """
        </div>

        <div class="section">
            <h2>📈 Recent Benchmarks</h2>
"""

        # Group benchmarks by name
        benchmark_groups = {}
        for benchmark in benchmarks:
            name = benchmark['benchmark_name']
            if name not in benchmark_groups:
                benchmark_groups[name] = []
            benchmark_groups[name].append(benchmark)

        for name, group in benchmark_groups.items():
            latest = group[0]  # Most recent
            html += f"""
            <div class="benchmark-item">
                <div class="benchmark-header">
                    <span class="benchmark-name">{name}</span>
                    <span>{datetime.fromisoformat(latest['timestamp']).strftime('%Y-%m-%d %H:%M')}</span>
                </div>
                <div class="benchmark-stats">
                    <div class="stat">
                        <div class="stat-label">Execution Time</div>
                        <div class="stat-value">{latest['execution_time']:.2f}ms</div>
                    </div>
                    <div class="stat">
                        <div class="stat-label">Memory Usage</div>
                        <div class="stat-value">{latest['memory_usage_mb']:.2f}MB</div>
                    </div>
                    <div class="stat">
                        <div class="stat-label">CPU Usage</div>
                        <div class="stat-value">{latest['cpu_usage_percent']:.2f}%</div>
                    </div>
                    <div class="stat">
                        <div class="stat-label">Status</div>
                        <div class="stat-value">{latest['status']}</div>
                    </div>
                </div>
            </div>
"""

        html += """
        </div>
    </div>
</body>
</html>
"""
        return html

    def generate_performance_charts(self, benchmark_name: str, days: int = 30) -> str:
        """Generate performance trend charts."""
        try:
            since_date = (datetime.now() - timedelta(days=days)).isoformat()

            with sqlite3.connect(self.db_path) as conn:
                conn.row_factory = sqlite3.Row
                cursor = conn.cursor()

                cursor.execute('''
                    SELECT timestamp, execution_time, memory_usage_mb, cpu_usage_percent
                    FROM benchmarks
                    WHERE benchmark_name = ? AND timestamp >= ?
                    ORDER BY timestamp ASC
                ''', (benchmark_name, since_date))

                data = [dict(row) for row in cursor.fetchall()]

            if not data:
                self.logger.warning(f"No data found for benchmark: {benchmark_name}")
                return ""

            # Create charts
            fig, ((ax1, ax2), (ax3, ax4)) = plt.subplots(2, 2, figsize=(15, 10))
            fig.suptitle(f'Performance Trends: {benchmark_name}', fontsize=16)

            timestamps = [datetime.fromisoformat(d['timestamp']) for d in data]

            # Execution Time
            ax1.plot(timestamps, [d['execution_time'] for d in data], 'b-', linewidth=2)
            ax1.set_title('Execution Time (ms)')
            ax1.set_xlabel('Time')
            ax1.set_ylabel('ms')
            ax1.grid(True, alpha=0.3)

            # Memory Usage
            ax2.plot(timestamps, [d['memory_usage_mb'] for d in data], 'r-', linewidth=2)
            ax2.set_title('Memory Usage (MB)')
            ax2.set_xlabel('Time')
            ax2.set_ylabel('MB')
            ax2.grid(True, alpha=0.3)

            # CPU Usage
            ax3.plot(timestamps, [d['cpu_usage_percent'] for d in data], 'g-', linewidth=2)
            ax3.set_title('CPU Usage (%)')
            ax3.set_xlabel('Time')
            ax3.set_ylabel('%')
            ax3.grid(True, alpha=0.3)

            # Performance Score (combined metric)
            performance_scores = []
            for d in data:
                # Simple scoring: lower is better
                time_score = 1000 / max(d['execution_time'], 1)
                memory_score = 1000 / max(d['memory_usage_mb'], 1)
                cpu_score = 100 / max(d['cpu_usage_percent'], 1)
                performance_scores.append((time_score + memory_score + cpu_score) / 3)

            ax4.plot(timestamps, performance_scores, 'purple', linewidth=2)
            ax4.set_title('Performance Score')
            ax4.set_xlabel('Time')
            ax4.set_ylabel('Score')
            ax4.grid(True, alpha=0.3)

            # Format x-axis
            for ax in [ax1, ax2, ax3, ax4]:
                ax.tick_params(axis='x', rotation=45)

            plt.tight_layout()

            # Save chart
            chart_path = self.data_dir / f"{benchmark_name}_trends.png"
            plt.savefig(chart_path, dpi=300, bbox_inches='tight')
            plt.close()

            self.logger.info(f"Performance chart saved to {chart_path}")
            return str(chart_path)

        except Exception as e:
            self.logger.error(f"Error generating performance charts: {e}")
            return ""

def main():
    """Main entry point."""
    parser = argparse.ArgumentParser(description="TurboSnail Performance Automation")
    parser.add_argument("--data-dir", default="performance_data", help="Performance data directory")
    parser.add_argument("--benchmark", help="Run specific benchmark")
    parser.add_argument("--executable", help="Benchmark executable path")
    parser.add_argument("--args", nargs="+", help="Benchmark arguments")
    parser.add_argument("--iterations", type=int, default=5, help="Number of iterations")
    parser.add_argument("--set-baseline", action="store_true", help="Set current performance as baseline")
    parser.add_argument("--report", action="store_true", help="Generate performance report")
    parser.add_argument("--report-days", type=int, default=7, help="Report period in days")
    parser.add_argument("--report-format", choices=["html", "json"], default="html", help="Report format")
    parser.add_argument("--charts", help="Generate performance charts for benchmark")
    parser.add_argument("--chart-days", type=int, default=30, help="Chart period in days")

    args = parser.parse_args()

    automation = PerformanceAutomation(args.data_dir)

    try:
        if args.benchmark and args.executable:
            # Run benchmark
            results = automation.run_benchmark(
                args.benchmark,
                args.executable,
                args.args,
                args.iterations
            )

            if results["status"] == "success":
                print(f"Benchmark completed successfully")
                print(f"Average execution time: {results['summary']['real_time']['mean']:.2f}ms")
                print(f"Average memory usage: {results['summary']['memory_usage_mb']['mean']:.2f}MB")

                if args.set_baseline:
                    automation.set_baseline(args.benchmark)
                    print(f"Baseline set for {args.benchmark}")
            else:
                print(f"Benchmark failed: {results.get('error', 'Unknown error')}")
                return 1

        elif args.report:
            # Generate report
            report = automation.generate_performance_report(
                args.report_days,
                args.report_format
            )

            if args.report_format == "html":
                report_path = Path(args.data_dir) / f"performance_report_{datetime.now().strftime('%Y%m%d_%H%M%S')}.html"
                with open(report_path, "w") as f:
                    f.write(report)
                print(f"Performance report saved to {report_path}")
            else:
                print(report)

        elif args.charts:
            # Generate charts
            chart_path = automation.generate_performance_charts(args.charts, args.chart_days)
            if chart_path:
                print(f"Performance chart saved to {chart_path}")
            else:
                print("Failed to generate chart")
                return 1

        else:
            print("No action specified. Use --help for usage information.")
            return 1

        return 0

    except Exception as e:
        print(f"Performance automation failed: {e}", file=sys.stderr)
        return 1

if __name__ == "__main__":
    sys.exit(main())