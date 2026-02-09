/**
 * @file gaussian_filter.cpp
 * @brief Gaussian smoothing filter for noise reduction.
 * 
 * Applies distance-weighted Gaussian averaging to point positions.
 * Closer neighbors receive higher weights following the Gaussian kernel:
 *   w(d) = exp(-d^2 / (2 * sigma^2))
 */
#include "filters.h"
#include <cmath>

#ifdef USE_OPENMP
#include <omp.h>
#endif

namespace pcl { namespace filters {

PointCloud gaussian_filter(
    const PointCloud& cloud,
    const GaussianConfig& config) {
    
    if (cloud.size() < 2) return cloud;

    KDTree tree;
    tree.build(cloud);

    const auto& pts = cloud.points();
    const double sigma_sq_2 = 2.0 * config.sigma * config.sigma;

    PointCloud result;
    result.reserve(cloud.size());

    #ifdef USE_OPENMP
    std::vector<Point> smoothed(pts.size());
    
    #pragma omp parallel for schedule(dynamic, 256)
    for (size_t i = 0; i < pts.size(); ++i) {
        auto neighbors = tree.knn_search(pts[i], config.neighbor_count + 1);
        
        double weighted_x = 0, weighted_y = 0, weighted_z = 0;
        double weight_sum = 0;
        
        for (const auto& nb : neighbors) {
            // Gaussian weight based on distance
            double w = std::exp(-(nb.distance * nb.distance) / sigma_sq_2);
            weighted_x += pts[nb.index].x * w;
            weighted_y += pts[nb.index].y * w;
            weighted_z += pts[nb.index].z * w;
            weight_sum += w;
        }
        
        Point p = pts[i];
        if (weight_sum > 0) {
            p.x = weighted_x / weight_sum;
            p.y = weighted_y / weight_sum;
            p.z = weighted_z / weight_sum;
        }
        smoothed[i] = p;
    }
    
    for (auto& p : smoothed) result.add_point(p);
    #else
    for (size_t i = 0; i < pts.size(); ++i) {
        auto neighbors = tree.knn_search(pts[i], config.neighbor_count + 1);
        
        double weighted_x = 0, weighted_y = 0, weighted_z = 0;
        double weight_sum = 0;
        
        for (const auto& nb : neighbors) {
            double w = std::exp(-(nb.distance * nb.distance) / sigma_sq_2);
            weighted_x += pts[nb.index].x * w;
            weighted_y += pts[nb.index].y * w;
            weighted_z += pts[nb.index].z * w;
            weight_sum += w;
        }
        
        Point p = pts[i];
        if (weight_sum > 0) {
            p.x = weighted_x / weight_sum;
            p.y = weighted_y / weight_sum;
            p.z = weighted_z / weight_sum;
        }
        result.add_point(p);
    }
    #endif

    return result;
}

}} // namespace pcl::filters
