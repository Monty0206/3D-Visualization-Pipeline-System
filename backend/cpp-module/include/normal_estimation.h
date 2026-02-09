/**
 * @file normal_estimation.h
 * @brief Surface normal estimation for point clouds.
 */
#pragma once

#include "point_cloud.h"
#include "kdtree.h"

namespace pcl {

/**
 * @brief Configuration for normal estimation.
 */
struct NormalEstimationConfig {
    int k_neighbors = 20;          ///< Number of neighbors for PCA
    bool orient_normals = true;    ///< Orient normals consistently
};

/**
 * @brief Estimate surface normals using PCA on local neighborhoods.
 * 
 * For each point, finds k nearest neighbors and fits a plane
 * using Principal Component Analysis. The normal is the
 * eigenvector corresponding to the smallest eigenvalue.
 * 
 * @param cloud Point cloud (normals are written in-place)
 * @param config Estimation parameters
 */
void estimate_normals(PointCloud& cloud, const NormalEstimationConfig& config = {});

} // namespace pcl
