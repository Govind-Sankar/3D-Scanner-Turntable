import math
import re
import csv
from pathlib import Path

# -------------------------------------------------------
# SETTINGS
# -------------------------------------------------------
BASE_DIR = Path(__file__).resolve().parent

INPUT_FILE = BASE_DIR / "scan.txt"
OUTPUT_CSV = BASE_DIR / "scan_xyz.csv"
OUTPUT_PLY = BASE_DIR / "cloud.ply"

ANGLE_POINTS = 360

MAX_DISTANCE_MM = 150

# Calibrate this!
# Example: if one vertical index corresponds to 2.5 mm:
VERTICAL_MM_PER_INDEX = 1.25

# Height of the first scan plane.
Z0_MM = 0.0

# Rotate the resulting point cloud around Z if necessary.
ANGLE_OFFSET_DEG = 0.0

SENSOR_TO_CENTER_MM = 110.0

# -------------------------------------------------------
# READ ARDUINO DATA
# -------------------------------------------------------

points = []

pattern = re.compile(
    r"^\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*$"
)

with open(INPUT_FILE, "r", encoding="utf-8") as f:
    for line in f:

        match = pattern.match(line)

        if not match:
            continue

        z_index = int(match.group(1))
        angle_index = int(match.group(2))
        distance_mm = int(match.group(3))

        # Ignore VL53L0X invalid/out-of-range measurements.
        if distance_mm <= 0 or distance_mm >= MAX_DISTANCE_MM:
            continue

        # ---------------------------------------------------
        # Convert angle index to degrees
        # ---------------------------------------------------

        angle_deg = (
            angle_index * 360.0 / ANGLE_POINTS
            + ANGLE_OFFSET_DEG
        )

        theta = math.radians(angle_deg)

        # ---------------------------------------------------
        # Convert polar coordinates to Cartesian
        # ---------------------------------------------------

        measured_distance = float(distance_mm)
        
        # Calculate true radius from the center of rotation
        r = SENSOR_TO_CENTER_MM - measured_distance

        x = r * math.cos(theta)
        y = r * math.sin(theta)

        z = (
            Z0_MM
            + z_index * VERTICAL_MM_PER_INDEX
        )

        points.append((x, y, z))

print("Points:", len(points))

# -------------------------------------------------------
# WRITE CSV
# -------------------------------------------------------

with open(OUTPUT_CSV, "w", newline="", encoding="utf-8") as f:

    writer = csv.writer(f)

    writer.writerow(["X_mm", "Y_mm", "Z_mm"])

    for x, y, z in points:
        writer.writerow([
            f"{x:.3f}",
            f"{y:.3f}",
            f"{z:.3f}"
        ])

print("Created:", OUTPUT_CSV)

# -------------------------------------------------------
# WRITE ASCII PLY
# -------------------------------------------------------

with open(OUTPUT_PLY, "w", encoding="utf-8") as f:

    f.write("ply\n")
    f.write("format ascii 1.0\n")
    f.write(f"element vertex {len(points)}\n")
    f.write("property float x\n")
    f.write("property float y\n")
    f.write("property float z\n")
    f.write("end_header\n")

    for x, y, z in points:
        f.write(
            f"{x:.3f} {y:.3f} {z:.3f}\n"
        )

print("Created:", OUTPUT_PLY)