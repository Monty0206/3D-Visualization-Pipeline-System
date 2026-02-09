#!/usr/bin/env python3
"""
generate_sample_data.py

Generates synthetic point cloud datasets for testing the 3D PointCloud Viz system.
Outputs PLY and XYZ files simulating construction site and mining excavation scenarios.

Usage:
    python scripts/generate_sample_data.py [--output-dir ./samples]
"""

import argparse
import math
import os
import random
import struct
import sys


def generate_terrain_height(x: float, y: float, seed: int = 42) -> float:
    """Multi-octave simplex-like noise for terrain height."""
    # Simple procedural terrain using sine combinations
    random.seed(int(x * 100) ^ int(y * 100) ^ seed)
    h = 0.0
    h += 3.0 * math.sin(x * 0.05) * math.cos(y * 0.07)
    h += 1.5 * math.sin(x * 0.13 + 1.7) * math.cos(y * 0.11 + 0.3)
    h += 0.5 * math.sin(x * 0.31) * math.sin(y * 0.29)
    h += random.gauss(0, 0.05)  # Sensor noise
    return h


def color_by_elevation(z: float, min_z: float, max_z: float) -> tuple:
    """Map elevation to RGB color (terrain colormap)."""
    t = max(0.0, min(1.0, (z - min_z) / max(max_z - min_z, 1e-6)))
    
    if t < 0.25:
        # Blue to cyan (water/low)
        s = t / 0.25
        return (0, int(100 * s), int(200 + 55 * s))
    elif t < 0.5:
        # Cyan to green (vegetation)
        s = (t - 0.25) / 0.25
        return (0, int(155 + 100 * s), int(255 - 200 * s))
    elif t < 0.75:
        # Green to brown (mid elevation)
        s = (t - 0.5) / 0.25
        return (int(139 * s), int(255 - 186 * s), int(55 - 19 * s))
    else:
        # Brown to white (high/snow)
        s = (t - 0.75) / 0.25
        return (int(139 + 116 * s), int(69 + 186 * s), int(36 + 219 * s))


def generate_construction_site(num_points: int = 500_000) -> list:
    """Generate a construction site with buildings, excavation, and ground plane."""
    points = []
    
    # Ground plane (60% of points)
    n_ground = int(num_points * 0.6)
    for _ in range(n_ground):
        x = random.uniform(-50, 50)
        y = random.uniform(-50, 50)
        z = generate_terrain_height(x, y) + random.gauss(0, 0.02)
        r, g, b = color_by_elevation(z, -5, 25)
        points.append((x, y, z, r, g, b))
    
    # Building foundations (20% of points)
    buildings = [
        (-20, -15, 8, 8, 12),   # (cx, cy, w, d, h)
        (10, 5, 12, 10, 8),
        (-5, 25, 6, 6, 15),
        (25, -20, 10, 8, 6),
    ]
    n_building = int(num_points * 0.2)
    pts_per_building = n_building // len(buildings)
    for cx, cy, w, d, h in buildings:
        for _ in range(pts_per_building):
            face = random.randint(0, 5)
            if face == 0:  # Front
                x = cx + random.uniform(-w/2, w/2)
                y = cy - d/2
                z = random.uniform(0, h)
            elif face == 1:  # Back
                x = cx + random.uniform(-w/2, w/2)
                y = cy + d/2
                z = random.uniform(0, h)
            elif face == 2:  # Left
                x = cx - w/2
                y = cy + random.uniform(-d/2, d/2)
                z = random.uniform(0, h)
            elif face == 3:  # Right
                x = cx + w/2
                y = cy + random.uniform(-d/2, d/2)
                z = random.uniform(0, h)
            elif face == 4:  # Top
                x = cx + random.uniform(-w/2, w/2)
                y = cy + random.uniform(-d/2, d/2)
                z = h
            else:  # Noise on building surface
                x = cx + random.uniform(-w/2, w/2) + random.gauss(0, 0.05)
                y = cy + random.uniform(-d/2, d/2) + random.gauss(0, 0.05)
                z = random.uniform(0, h) + random.gauss(0, 0.05)
            r, g, b = (180 + random.randint(-20, 20), 
                       170 + random.randint(-20, 20), 
                       160 + random.randint(-20, 20))
            points.append((x, y, z, min(255,max(0,r)), min(255,max(0,g)), min(255,max(0,b))))
    
    # Excavation pit (15% of points)
    n_excavation = int(num_points * 0.15)
    pit_cx, pit_cy = 0, -25
    pit_radius = 15
    pit_depth = 5
    for _ in range(n_excavation):
        angle = random.uniform(0, 2 * math.pi)
        r_dist = random.uniform(0, pit_radius)
        x = pit_cx + r_dist * math.cos(angle)
        y = pit_cy + r_dist * math.sin(angle)
        depth_factor = 1.0 - (r_dist / pit_radius) ** 2
        z = -pit_depth * depth_factor + random.gauss(0, 0.1)
        r, g, b = (int(139 + 40 * depth_factor), 
                    int(90 - 30 * depth_factor), 
                    int(43 - 20 * depth_factor))
        points.append((x, y, z, r, g, b))
    
    # Outlier noise (5% of points)
    n_noise = num_points - len(points)
    for _ in range(n_noise):
        x = random.uniform(-55, 55)
        y = random.uniform(-55, 55)
        z = random.uniform(-8, 30)
        points.append((x, y, z, random.randint(0, 255), random.randint(0, 255), random.randint(0, 255)))
    
    return points


def generate_mining_excavation(num_points: int = 1_000_000) -> list:
    """Generate a mining excavation with terraced pit and surrounding terrain."""
    points = []
    
    # Surrounding terrain (40%)
    n_terrain = int(num_points * 0.4)
    for _ in range(n_terrain):
        x = random.uniform(-200, 200)
        y = random.uniform(-200, 200)
        dist_center = math.sqrt(x*x + y*y)
        if dist_center < 80:
            continue  # Skip pit area
        z = generate_terrain_height(x * 0.3, y * 0.3, seed=123) * 3 + 10
        z += random.gauss(0, 0.1)
        r, g, b = color_by_elevation(z, -80, 40)
        points.append((x, y, z, r, g, b))
    
    # Terraced pit (50%)
    n_pit = int(num_points * 0.5)
    num_terraces = 8
    max_radius = 80
    terrace_depth = 10
    for _ in range(n_pit):
        terrace = random.randint(0, num_terraces - 1)
        radius = max_radius * (1.0 - terrace / num_terraces)
        z_base = -terrace * terrace_depth
        
        angle = random.uniform(0, 2 * math.pi)
        
        # Points on terrace surface (flat step)
        if random.random() < 0.6:
            r_dist = random.uniform(radius * 0.85, radius)
            x = r_dist * math.cos(angle)
            y = r_dist * math.sin(angle)
            z = z_base + random.gauss(0, 0.15)
        else:
            # Points on terrace wall (vertical)
            r_dist = radius
            x = r_dist * math.cos(angle) + random.gauss(0, 0.1)
            y = r_dist * math.sin(angle) + random.gauss(0, 0.1)
            z = z_base + random.uniform(0, terrace_depth)
        
        # Brown/orange mining colors
        depth_ratio = terrace / num_terraces
        r = int(160 + 60 * depth_ratio + random.gauss(0, 10))
        g = int(100 - 40 * depth_ratio + random.gauss(0, 10))
        b = int(50 - 20 * depth_ratio + random.gauss(0, 10))
        points.append((x, y, z, min(255,max(0,r)), min(255,max(0,g)), min(255,max(0,b))))
    
    # Equipment/vehicles (5%)
    n_equipment = int(num_points * 0.05)
    vehicles = [
        (30, -20, -30, 5, 3, 3),
        (-15, 40, -50, 4, 2.5, 2),
        (0, 0, -70, 6, 4, 4),
    ]
    pts_per_vehicle = n_equipment // len(vehicles)
    for vx, vy, vz, vw, vd, vh in vehicles:
        for _ in range(pts_per_vehicle):
            x = vx + random.uniform(-vw/2, vw/2)
            y = vy + random.uniform(-vd/2, vd/2)
            z = vz + random.uniform(0, vh)
            points.append((x, y, z, 
                          220 + random.randint(-20, 20), 
                          180 + random.randint(-20, 20), 
                          30 + random.randint(-10, 10)))
    
    # Outlier noise (5%)
    n_noise = num_points - len(points)
    for _ in range(max(0, n_noise)):
        x = random.uniform(-210, 210)
        y = random.uniform(-210, 210)
        z = random.uniform(-85, 45)
        points.append((x, y, z, random.randint(0, 255), random.randint(0, 255), random.randint(0, 255)))
    
    return points


def generate_test_set(num_points: int = 10_000) -> list:
    """Generate a small test set: sphere + plane for quick testing."""
    points = []
    
    # Sphere (50%)
    n_sphere = num_points // 2
    for _ in range(n_sphere):
        # Random point on unit sphere
        theta = random.uniform(0, 2 * math.pi)
        phi = math.acos(random.uniform(-1, 1))
        r = 2.0 + random.gauss(0, 0.02)
        x = r * math.sin(phi) * math.cos(theta)
        y = r * math.sin(phi) * math.sin(theta)
        z = r * math.cos(phi) + 2.5
        # Color by polar angle
        t = (z - 0.5) / 4.0
        points.append((x, y, z, int(255 * t), int(100), int(255 * (1-t))))
    
    # Ground plane (45%)
    n_plane = int(num_points * 0.45)
    for _ in range(n_plane):
        x = random.uniform(-5, 5)
        y = random.uniform(-5, 5)
        z = random.gauss(0, 0.02)
        points.append((x, y, z, 100, 180, 100))
    
    # Noise (5%)
    n_noise = num_points - len(points)
    for _ in range(n_noise):
        x = random.uniform(-6, 6)
        y = random.uniform(-6, 6)
        z = random.uniform(-1, 6)
        points.append((x, y, z, 255, 0, 0))
    
    return points


def write_ply(filename: str, points: list):
    """Write points to ASCII PLY file."""
    with open(filename, 'w') as f:
        f.write("ply\n")
        f.write("format ascii 1.0\n")
        f.write(f"element vertex {len(points)}\n")
        f.write("property float x\n")
        f.write("property float y\n")
        f.write("property float z\n")
        f.write("property uchar red\n")
        f.write("property uchar green\n")
        f.write("property uchar blue\n")
        f.write("end_header\n")
        for x, y, z, r, g, b in points:
            f.write(f"{x:.6f} {y:.6f} {z:.6f} {int(r)} {int(g)} {int(b)}\n")


def write_xyz(filename: str, points: list):
    """Write points to XYZ file (space-separated, with RGB)."""
    with open(filename, 'w') as f:
        for x, y, z, r, g, b in points:
            f.write(f"{x:.6f} {y:.6f} {z:.6f} {int(r)} {int(g)} {int(b)}\n")


def main():
    parser = argparse.ArgumentParser(description='Generate synthetic point cloud data')
    parser.add_argument('--output-dir', default='./samples', help='Output directory')
    parser.add_argument('--construction-points', type=int, default=500_000)
    parser.add_argument('--mining-points', type=int, default=1_000_000)
    parser.add_argument('--test-points', type=int, default=10_000)
    parser.add_argument('--skip-large', action='store_true', help='Skip large datasets')
    args = parser.parse_args()
    
    os.makedirs(args.output_dir, exist_ok=True)
    
    # Always generate test set
    print(f"Generating test set ({args.test_points:,} points)...")
    test_pts = generate_test_set(args.test_points)
    test_ply = os.path.join(args.output_dir, 'test_small.ply')
    test_xyz = os.path.join(args.output_dir, 'test_small.xyz')
    write_ply(test_ply, test_pts)
    write_xyz(test_xyz, test_pts)
    print(f"  → {test_ply} ({os.path.getsize(test_ply) / 1024:.1f} KB)")
    print(f"  → {test_xyz} ({os.path.getsize(test_xyz) / 1024:.1f} KB)")
    
    if not args.skip_large:
        # Construction site
        print(f"\nGenerating construction site ({args.construction_points:,} points)...")
        construction_pts = generate_construction_site(args.construction_points)
        construction_ply = os.path.join(args.output_dir, 'construction_site_alpha.ply')
        write_ply(construction_ply, construction_pts)
        print(f"  → {construction_ply} ({os.path.getsize(construction_ply) / 1048576:.1f} MB)")
        
        # Mining excavation
        print(f"\nGenerating mining excavation ({args.mining_points:,} points)...")
        mining_pts = generate_mining_excavation(args.mining_points)
        mining_ply = os.path.join(args.output_dir, 'mining_zone_b.ply')
        write_ply(mining_ply, mining_pts)
        print(f"  → {mining_ply} ({os.path.getsize(mining_ply) / 1048576:.1f} MB)")
    
    print("\nDone! Sample data generated successfully.")


if __name__ == '__main__':
    main()
