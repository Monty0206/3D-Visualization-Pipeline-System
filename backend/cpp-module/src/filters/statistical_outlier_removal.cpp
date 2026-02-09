/**
 * @file statistical_outlier_removal.cpp
 * @brief Statistical Outlier Removal (SOR) filter implementation.
 * 
 * Algorithm:
 * 1. For each point, find K nearest neighbors using KD-Tree
 * 2. Compute mean distance to those neighbors
 * 3. Compute global mean and standard deviation of all mean distances
 * 4. Remove points where mean_dist > global_mean + n * global_stddev
 */
#include "filters.h"
#include <numeric>
#include <cmath>

#ifdef USE_OPENMP
#include <omp.h>
#endif

namespace pcl { namespace filters {

PointCloud statistical_outlier_removal(
    const PointCloud& cloud,
    const SORConfig& config,
    std::vector<size_t>* removed) {
    
    if (cloud.size() < static_cast<size_t>(config.mean_k + 1)) {
        return cloud; // Not enough points for the algorithm
    }

    // Step 1: Build KD-Tree for efficient neighbor queries
    KDTree tree;
    tree.build(cloud);

    const size_t n = cloud.size();
    std::vector<double> mean_distances(n, 0.0);

    // Step 2: Compute mean distance to K neighbors for each point
    #ifdef USE_OPENMP
    #pragma omp parallel for schedule(dynamic, 100)
    #endif
    for (size_t i = 0; i < n; ++i) {
        auto neighbors = tree.knn_search(cloud.points()[i], config.mean_k + 1);
        
        double sum = 0.0;
        int count = 0;
        for (const auto& nb : neighbors) {
            if (nb.index != i) { // Exclude self
                sum += nb.distance;
                count++;
            }
        }
        mean_distances[i] = (count > 0) ? sum / count : 0.0;
    }

    // Step 3: Compute global statistics
    double global_mean = std::accumulate(mean_distances.begin(), 
                                          mean_distances.end(), 0.0) / n;
    
    double variance = 0.0;
    for (double d : mean_distances) {
        double diff = d - global_mean;
        variance += diff * diff;
    }
    double global_stddev = std::sqrt(variance / n);

    // Step 4: Threshold and filter
    double threshold = global_mean + config.stddev_multiplier * global_stddev;

    PointCloud result;
    result.reserve(n);

    for (size_t i = 0; i < n; ++i) {
        if (mean_distances[i] <= threshold) {
            result.add_point(cloud.points()[i]);
        } else if (removed) {
            removed->push_back(i);
        }
    }

    return result;
}

}} // namespace pcl::filters
