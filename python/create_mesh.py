import math
import re
from pathlib import Path

# -------------------------------------------------------
# SETTINGS
# -------------------------------------------------------

BASE_DIR = Path(__file__).resolve().parent

INPUT_FILE = BASE_DIR / "scan.txt"
OUTPUT_PLY = BASE_DIR / "mesh.ply"

# Number of angular samples in one complete revolution
ANGLE_POINTS = 360

# Reject invalid / out-of-range sensor readings
MAX_DISTANCE_MM = 150

# Vertical spacing between scan levels
VERTICAL_MM_PER_INDEX = 1.25

# Height of first scan plane
Z0_MM = 0.0

# Rotate point cloud around Z axis if required
ANGLE_OFFSET_DEG = 0.0

SENSOR_TO_CENTER_MM = 110.0

# -------------------------------------------------------
# READ SCAN DATA
# -------------------------------------------------------

pattern = re.compile(
    r"^\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(-?\d+)\s*$"
)

# Store points by:
#   (z_index, angle_index) -> (x, y, z)
#
# This preserves the scanner's grid structure.
points = {}

with open(INPUT_FILE, "r", encoding="utf-8") as f:

    for line in f:

        match = pattern.match(line)

        if not match:
            continue

        z_index = int(match.group(1))
        angle_index = int(match.group(2))
        distance_mm = int(match.group(3))

        # ---------------------------------------------------
        # Validate measurement
        # ---------------------------------------------------

        if distance_mm <= 0:
            continue

        if distance_mm >= MAX_DISTANCE_MM:
            continue

        # Ignore invalid angle indices
        if angle_index < 0 or angle_index >= ANGLE_POINTS:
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
        # Polar -> Cartesian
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

        points[(z_index, angle_index)] = (x, y, z)


print("Valid points:", len(points))

# -------------------------------------------------------
# CREATE VERTEX LIST
# -------------------------------------------------------

vertices = []
vertex_index = {}

for key, point in points.items():

    vertex_index[key] = len(vertices)
    vertices.append(point)

print("Vertices:", len(vertices))

# -------------------------------------------------------
# CREATE TRIANGULAR FACES
# -------------------------------------------------------
#
# For every pair of adjacent vertical scan levels:
#
#       A -------- B
#       |        / |
#       |      /   |
#       |    /     |
#       C -------- D
#
# Create:
#
#       A-B-C
#       B-D-C
#
# Also wrap angle 359 -> 0 so each scan ring closes.
# -------------------------------------------------------

faces = []

z_levels = sorted(
    set(z_index for z_index, _ in points.keys())
)

for i in range(len(z_levels) - 1):

    z1 = z_levels[i]
    z2 = z_levels[i + 1]

    for angle in range(ANGLE_POINTS):

        # Wrap around:
        # 359 -> 0
        next_angle = (angle + 1) % ANGLE_POINTS

        # Four corners of the grid cell
        p1 = (z1, angle)
        p2 = (z1, next_angle)
        p3 = (z2, angle)
        p4 = (z2, next_angle)

        # Only create triangles when all four points exist.
        if (
            p1 not in vertex_index
            or p2 not in vertex_index
            or p3 not in vertex_index
            or p4 not in vertex_index
        ):
            continue

        a = vertex_index[p1]
        b = vertex_index[p2]
        c = vertex_index[p3]
        d = vertex_index[p4]

        # First triangle
        faces.append((a, b, c))

        # Second triangle
        faces.append((b, d, c))

print("Triangles:", len(faces))

# -------------------------------------------------------
# WRITE ASCII PLY
# -------------------------------------------------------

with open(OUTPUT_PLY, "w", encoding="utf-8") as f:

    f.write("ply\n")
    f.write("format ascii 1.0\n")

    # Vertex count
    f.write(f"element vertex {len(vertices)}\n")
    f.write("property float x\n")
    f.write("property float y\n")
    f.write("property float z\n")

    # Face count
    f.write(f"element face {len(faces)}\n")
    f.write("property list uchar int vertex_indices\n")

    f.write("end_header\n")

    # ---------------------------------------------------
    # Vertices
    # ---------------------------------------------------

    for x, y, z in vertices:

        f.write(
            f"{x:.3f} {y:.3f} {z:.3f}\n"
        )

    # ---------------------------------------------------
    # Faces
    # ---------------------------------------------------

    for a, b, c in faces:

        f.write(
            f"3 {a} {b} {c}\n"
        )

print("Created:", OUTPUT_PLY)