# 3D-Scanner-Turntable

A low-cost 3D Object Scanner built for an Embedded Systems course using an Arduino Uno, a VL53L0X Time-of-Flight (ToF) laser distance sensor, and two 28BYJ-48 stepper motors (one for the rotating turntable and one for the vertical Z-axis).

The Arduino scans an object layer-by-layer and streams `(z_index, angle_index, distance_mm)` measurements over the Serial Monitor. Python scripts then convert the captured serial log into a CSV coordinate table, an ASCII PLY point cloud, and a triangulated 3D surface mesh ready to view in MeshLab, CloudCompare, or Blender.

---

## Table of Contents

- [Hardware Components](#hardware-components)
- [Circuit & Wiring](#circuit--wiring)
- [Repository Structure](#repository-structure)
- [How It Works](#how-it-works)
- [Getting Started](#getting-started)
  - [1. Arduino Setup & Scanning](#1-arduino-setup--scanning)
  - [2. Python Post-Processing](#2-python-post-processing)
  - [3. Calibration Parameters](#3-calibration-parameters)
- [Sample Outputs](#sample-outputs)
- [Authors & Contributors](#authors--contributors)
- [License](#license)

---

## Hardware Components

| Component | Quantity | Purpose |
| :--- | :---: | :--- |
| **Arduino Uno** | 1 | Main microcontroller & serial interface |
| **VL53L0X ToF Sensor** | 1 | Laser distance measurement (I2C) |
| **28BYJ-48 Stepper Motor (5V)** | 2 | Turntable rotation & vertical Z-axis carriage |
| **ULN2003 Driver Board** | 2 | Stepper motor drivers |
| **5V DC Power Supply** | 1 | External power for stepper motors & Arduino |

---

## Circuit & Wiring

### Wiring Diagram
![Wiring Diagram](assets/circuit/wiring_diagram.jpg)

### EasyEDA Schematic
![EasyEDA Schematic](assets/circuit/schematic.jpg)

### Pin Mapping

The default pin definitions in [`arduino/3d_scanner/3d_scanner.ino`](arduino/3d_scanner/3d_scanner.ino) are:

| Module | Pin | Arduino Uno Pin | Notes |
| :--- | :--- | :--- | :--- |
| **VL53L0X Sensor** | `VIN` | `5V` | Power |
| | `GND` | `GND` | Ground |
| | `SDA` | `A4` | I2C Data |
| | `SCL` | `A5` | I2C Clock |
| **Turntable Motor (ULN2003)** | `IN1` – `IN4` | `D2`, `D3`, `D4`, `D5` | Rotation axis |
| **Vertical Motor (ULN2003)** | `IN1` – `IN4` | `D6`, `D7`, `D8`, `D9` | Vertical Z-axis |

> **Note:** The wiring diagram (`D8–D11` / `D4–D7`) and EasyEDA schematic (`D9–D12` / `D4–D7`) show alternate digital pin assignments. If you wire your board to match one of the diagrams, simply update `ROT_IN1`–`ROT_IN4` and `VERT_IN1`–`VERT_IN4` at the top of `3d_scanner.ino`.

---

## Repository Structure

```text
3D-Scanner-Turntable/
├── arduino/
│   └── 3d_scanner/
│       └── 3d_scanner.ino       # Arduino firmware (stepper control + VL53L0X scan)
├── python/
│   ├── create_cloud.py          # Converts scan.txt -> scan_xyz.csv & cloud.ply (point cloud)
│   ├── create_mesh.py           # Converts scan.txt -> mesh.ply (triangulated mesh)
│   └── scan.txt                 # Sample raw Serial Monitor capture
├── assets/
│   ├── circuit/
│   │   ├── schematic.jpg        # EasyEDA circuit schematic
│   │   └── wiring_diagram.jpg   # Hardware wiring diagram
│   └── outputs/
│       ├── cube_point_cloud.jpg # CloudCompare point cloud screenshot (cube)
│       ├── cube_mesh.jpg        # CloudCompare triangulated mesh screenshot (cube)
│       ├── plate_point_cloud.jpg# CloudCompare point cloud screenshot (plate)
│       └── plate_mesh.jpg       # CloudCompare triangulated mesh screenshot (plate)
├── examples/
│   └── cube/                    # Complete sample scan & generated outputs
│       ├── scan.txt
│       ├── scan_xyz.csv
│       ├── cloud.ply
│       └── mesh.ply
├── .gitignore
├── LICENSE
└── README.md
```

---

## How It Works

1. **Layer-by-Layer Scanning:** For each vertical level (`z_index` from `0` to `VERTICAL_POINTS - 1`), the turntable rotates a full 360° in `ANGLE_POINTS` increments (`360` steps by default, ~1° per sample).
2. **Distance Capture:** At each angle, the Arduino pauses briefly (`SENSOR_SETTLE_TIME_MS = 50 ms`) to let vibrations settle, reads the VL53L0X distance in millimeters, and prints `z_index,angle_index,distance_mm` to Serial (`115200` baud).
3. **Polar-to-Cartesian Conversion (`create_cloud.py`):**
   - Filters out invalid/out-of-range measurements (`distance_mm <= 0` or `distance_mm >= MAX_DISTANCE_MM`).
   - Computes radial distance from the turntable center: $`r = \text{SENSOR\_TO\_CENTER\_MM} - \text{distance\_mm}`$
   - Converts $(r, \theta, z)$ into $(x, y, z)$ and writes `scan_xyz.csv` and `cloud.ply`.
4. **Surface Reconstruction (`create_mesh.py`):**
   - Organizes valid points on the `(z_index, angle_index)` grid.
   - Connects adjacent vertical rings (and wraps angle `359 -> 0`) into triangular faces to produce `mesh.ply`.

---

## Getting Started

### 1. Arduino Setup & Scanning

1. Install the Adafruit_VL53L0X library in the Arduino IDE (*Sketch → Include Library → Manage Libraries...*).
2. Open [`arduino/3d_scanner/3d_scanner.ino`](arduino/3d_scanner/3d_scanner.ino) and upload it to your Arduino Uno.
3. Place your object at the center of the turntable and position the vertical carriage at its starting height.
4. Open the Serial Monitor at 115200 baud.
5. Send one of the following single-character commands:
   - `S` — Start a full 3D scan
   - `M` — Take a single distance measurement
   - `R` — Rotate the turntable 1 full revolution (test)
   - `U` / `D` — Move the vertical axis up or down by one step increment (test)
6. Once `SCAN COMPLETE` appears, copy the Serial Monitor output and save it to [`python/scan.txt`](python/scan.txt).

### 2. Python Post-Processing

Both Python scripts use only the Python standard library (Python 3.8+, no `pip install` required).

From the `python/` directory:

```bash
cd python

# Generate point cloud (cloud.ply) and coordinate table (scan_xyz.csv)
python3 create_cloud.py

# Generate triangulated 3D mesh (mesh.ply)
python3 create_mesh.py
```

Open the generated `cloud.ply` or `mesh.ply` in MeshLab, CloudCompare, or Blender to inspect the 3D model.

### 3. Calibration Parameters

Adjust these constants in `python/create_cloud.py` and `python/create_mesh.py` to match your physical rig:

| Parameter | Default | Description |
| :--- | :---: | :--- |
| `SENSOR_TO_CENTER_MM` | `110.0` | Distance (mm) from the VL53L0X sensor face to the turntable center |
| `VERTICAL_MM_PER_INDEX` | `1.25` | Vertical travel (mm) per `z_index` increment |
| `MAX_DISTANCE_MM` | `150` | Maximum valid distance (mm); readings beyond this are ignored |
| `ANGLE_POINTS` | `360` | Number of angular samples per full revolution |
| `ANGLE_OFFSET_DEG` | `0.0` | Optional rotation offset around the Z-axis |

---

## Sample Outputs

Screenshots of scanned objects rendered in CloudCompare:

### Cube Scan
| Point Cloud (`cloud.ply`) | Triangulated Mesh (`mesh.ply`) |
| :---: | :---: |
| ![Cube Point Cloud](assets/outputs/cube_point_cloud.jpg) | ![Cube Mesh](assets/outputs/cube_mesh.jpg) |

### Plate Scan
| Point Cloud (`cloud.ply`) | Triangulated Mesh (`mesh.ply`) |
| :---: | :---: |
| ![Plate Point Cloud](assets/outputs/plate_point_cloud.jpg) | ![Plate Mesh](assets/outputs/plate_mesh.jpg) |

---

## Authors & Contributors

| Photo | Name | GitHub | Role |
| :---: | :--- | :--- | :--- |
| <img src="https://github.com/Govind-Sankar.png" width="56" alt="Govind-Sankar" /> | Govind Sankar | [@Govind-Sankar](https://github.com/Govind-Sankar) | Author |
| <img src="https://github.com/Noel-Ann-Roy.png" width="56" alt="Noel-Ann-Roy" /> | Noel Ann Roy | [@Noel-Ann-Roy](https://github.com/Noel-Ann-Roy) | Co-author |

---

## License

This project is licensed under the [MIT License](LICENSE).
