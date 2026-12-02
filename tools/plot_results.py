"""Draws the benchmark graph from results/results.csv.

Usage:  python3 tools/plot_results.py [results/results.csv] [results/benchmark.png]
Needs:  pip install matplotlib
"""
import csv
import sys
from collections import defaultdict

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

csv_path = sys.argv[1] if len(sys.argv) > 1 else "results/results.csv"
png_path = sys.argv[2] if len(sys.argv) > 2 else "results/benchmark.png"

runs = defaultdict(list)
target_fps = 30.0
with open(csv_path) as f:
    for row in csv.DictReader(f):
        runs[row["architecture"]].append(row)
        target_fps = float(row["target_fps"])

fig, (ax_fps, ax_lat) = plt.subplots(1, 2, figsize=(12, 4.5))

for name, rows in runs.items():
    cams = [int(r["cameras"]) for r in rows]
    ax_fps.plot(cams, [float(r["avg_fps"]) for r in rows], marker="o", label=name)
    ax_lat.plot(cams, [float(r["avg_latency_ms"]) for r in rows], marker="o", label=name)

ax_fps.axhline(target_fps, color="gray", linestyle="--", linewidth=1)
ax_fps.text(1, target_fps + 0.4, f"target {target_fps:g} fps", color="gray", fontsize=9)
ax_fps.set_title("Frames per second, per camera")
ax_fps.set_xlabel("Cameras")
ax_fps.set_ylabel("FPS")
ax_fps.set_ylim(bottom=0)
ax_fps.legend()

ax_lat.set_title("Average latency (capture to processed)")
ax_lat.set_xlabel("Cameras")
ax_lat.set_ylabel("ms")
ax_lat.set_ylim(bottom=0)
ax_lat.legend()

for ax in (ax_fps, ax_lat):
    ax.grid(alpha=0.3)
    ax.spines[["top", "right"]].set_visible(False)

fig.tight_layout()
fig.savefig(png_path, dpi=120)
print(f"Graph saved to {png_path}")
