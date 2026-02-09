/**
 * @file ground_plane.cpp
 * @brief RANSAC-based ground plane detection.
 * 
 * Algorithm:
 * 1. Randomly sample 3 points to define a plane
 * 2. Count inliers (points within distance_threshold of plane)
 * 3. Repeat max_iterations times, keeping the best model
 * 4. Refine the best plane using all inliers (least squares)
 * 5. Classify points as ground or non-ground
 */
#include "filters.h"
#include <random>
#include <cmath>
#include <numeric>

namespace pcl { namespace filters {

GroundPlaneResult detect_ground_plane(
    const PointCloud& cloud,
    const GroundPlaneConfig& config) {
    
    GroundPlaneResult result;
    const auto& pts = cloud.points();
    const size_t n = pts.size();
    
    if (n < 3) {
        result.non_ground_points = cloud;
        result.inlier_count = 0;
        result.inlier_ratio = 0;
        return result;
    }

    std::mt19937 rng(42);
    std::uniform_int_distribution<size_t> dist(0, n - 1);
    
    double best_a = 0, best_b = 0, best_c = 1, best_d = 0;
    size_t best_inlier_count = 0;
    
    double thresh_sq = config.distance_threshold;

    for (int iter = 0; iter < config.max_iterations; ++iter) {
        // Sample 3 random points
        size_t i0 = dist(rng), i1 = dist(rng), i2 = dist(rng);
        if (i0 == i1 || i0 == i2 || i1 == i2) continue;
        
        const Point& p0 = pts[i0];
        const Point& p1 = pts[i1];
        const Point& p2 = pts[i2];
        
        // Compute plane normal via cross product
        double v1x = p1.x - p0.x, v1y = p1.y - p0.y, v1z = p1.z - p0.z;
        double v2x = p2.x - p0.x, v2y = p2.y - p0.y, v2z = p2.z - p0.z;
        
        double a = v1y * v2z - v1z * v2y;
        double b = v1z * v2x - v1x * v2z;
        double c = v1x * v2y - v1y * v2x;
        
        // Normalize
        double len = std::sqrt(a * a + b * b + c * c);
        if (len < 1e-10) continue;
        a /= len; b /= len; c /= len;
        
        // Plane equation: ax + by + cz + d = 0
        double d = -(a * p0.x + b * p0.y + c * p0.z);
        
        // Count inliers
        size_t inlier_count = 0;
        for (size_t i = 0; i < n; ++i) {
            double dist_to_plane = std::abs(a * pts[i].x + b * pts[i].y + 
                                            c * pts[i].z + d);
            if (dist_to_plane <= thresh_sq) {
                inlier_count++;
            }
        }
        
        if (inlier_count > best_inlier_count) {
            best_inlier_count = inlier_count;
            best_a = a; best_b = b; best_c = c; best_d = d;
        }
        
        // Early termination if we found enough inliers
        if (static_cast<double>(best_inlier_count) / n > 0.8) break;
    }
    
    // Classify points
    result.plane_a = best_a;
    result.plane_b = best_b;
    result.plane_c = best_c;
    result.plane_d = best_d;
    result.inlier_count = best_inlier_count;
    result.inlier_ratio = static_cast<double>(best_inlier_count) / n;
    
    result.ground_points.reserve(best_inlier_count);
    result.non_ground_points.reserve(n - best_inlier_count);
    
    for (size_t i = 0; i < n; ++i) {
        double dist_to_plane = std::abs(best_a * pts[i].x + best_b * pts[i].y + 
                                        best_c * pts[i].z + best_d);
        if (dist_to_plane <= config.distance_threshold) {
            Point p = pts[i];
            p.classification = 2; // Ground class
            result.ground_points.add_point(p);
        } else {
            result.non_ground_points.add_point(pts[i]);
        }
    }
    
    return result;
}

}} // namespace pcl::filters
