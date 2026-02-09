/**
 * @file moving_average.cpp
 * @brief Moving Average smoothing filter.
 * 
 * Smooths elevation (Z) values using nearest-neighbor averaging.
 * Optional edge preservation detects sharp transitions and skips them.
 */
#include "filters.h"
#include <cmath>

#ifdef USE_OPENMP
#include <omp.h>
#endif

namespace pcl { namespace filters {

PointCloud moving_average_filter(
    const PointCloud& cloud,
    const MovingAverageConfig& config) {
    
    if (cloud.size() < static_cast<size_t>(config.window_size + 1)) {
        return cloud;
    }

    // Build KD-Tree for neighbor queries
    KDTree tree;
    tree.build(cloud);

    PointCloud result;
    result.reserve(cloud.size());
    const auto& pts = cloud.points();

    #ifdef USE_OPENMP
    // Pre-allocate result points for parallel filling
    std::vector<Point> smoothed(pts.size());
    
    #pragma omp parallel for schedule(dynamic, 256)
    for (size_t i = 0; i < pts.size(); ++i) {
        Point p = pts[i];
        
        auto neighbors = tree.knn_search(p, config.window_size + 1);
        
        if (config.preserve_edges) {
            // Check if this is an edge point (large elevation difference)
            bool is_edge = false;
            for (const auto& nb : neighbors) {
                if (nb.index != i) {
                    double dz = std::abs(pts[nb.index].z - p.z);
                    if (dz > config.edge_threshold) {
                        is_edge = true;
                        break;
                    }
                }
            }
            if (is_edge) {
                smoothed[i] = p; // Preserve edge points
                continue;
            }
        }
        
        // Compute average Z from neighbors
        double sum_z = 0.0;
        int count = 0;
        for (const auto& nb : neighbors) {
            if (nb.index != i) {
                sum_z += pts[nb.index].z;
                count++;
            }
        }
        
        if (count > 0) {
            p.z = sum_z / count;
        }
        smoothed[i] = p;
    }
    
    for (auto& p : smoothed) {
        result.add_point(p);
    }
    #else
    for (size_t i = 0; i < pts.size(); ++i) {
        Point p = pts[i];
        
        auto neighbors = tree.knn_search(p, config.window_size + 1);
        
        if (config.preserve_edges) {
            bool is_edge = false;
            for (const auto& nb : neighbors) {
                if (nb.index != i) {
                    double dz = std::abs(pts[nb.index].z - p.z);
                    if (dz > config.edge_threshold) {
                        is_edge = true;
                        break;
                    }
                }
            }
            if (is_edge) {
                result.add_point(p);
                continue;
            }
        }
        
        double sum_z = 0.0;
        int count = 0;
        for (const auto& nb : neighbors) {
            if (nb.index != i) {
                sum_z += pts[nb.index].z;
                count++;
            }
        }
        if (count > 0) {
            p.z = sum_z / count;
        }
        result.add_point(p);
    }
    #endif

    return result;
}

}} // namespace pcl::filters
