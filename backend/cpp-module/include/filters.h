/**
 * @file filters.h
 * @brief Signal processing filters for point cloud data.
 * 
 * Implements various filtering algorithms for noise reduction,
 * downsampling, and feature extraction in 3D point clouds.
 * All filters support multi-threaded execution.
 */
#pragma once

#include "point_cloud.h"
#include "kdtree.h"
#include <optional>

namespace pcl { namespace filters {

/**
 * @brief Configuration for Statistical Outlier Removal (SOR) filter.
 * 
 * Removes points whose mean distance to k neighbors exceeds
 * a threshold defined by the global mean + stddev_multiplier * stddev.
 */
struct SORConfig {
    int mean_k = 50;                  ///< Number of neighbors to analyze
    double stddev_multiplier = 1.0;   ///< Standard deviation threshold
};

/**
 * @brief Statistical Outlier Removal filter.
 * 
 * For each point, computes mean distance to k nearest neighbors.
 * Points with mean distance outside [mean - n*σ, mean + n*σ] are removed.
 * Effective for removing sparse noise from LiDAR scans.
 * 
 * @param cloud Input point cloud
 * @param config Filter configuration
 * @param removed Optional output of removed point indices
 * @return Filtered point cloud
 */
PointCloud statistical_outlier_removal(
    const PointCloud& cloud,
    const SORConfig& config = {},
    std::vector<size_t>* removed = nullptr);

/**
 * @brief Configuration for Voxel Grid downsampling.
 */
struct VoxelGridConfig {
    double voxel_size_x = 0.05;  ///< Voxel size along X (meters)
    double voxel_size_y = 0.05;  ///< Voxel size along Y (meters)
    double voxel_size_z = 0.05;  ///< Voxel size along Z (meters)
};

/**
 * @brief Voxel Grid downsampling filter.
 * 
 * Divides space into a 3D grid of voxels and replaces all points
 * in each voxel with their centroid. Reduces point count while
 * preserving overall structure.
 * 
 * @param cloud Input point cloud
 * @param config Voxel dimensions
 * @return Downsampled point cloud
 */
PointCloud voxel_grid_downsample(
    const PointCloud& cloud,
    const VoxelGridConfig& config = {});

/**
 * @brief Configuration for Pass-Through filter.
 */
struct PassThroughConfig {
    std::optional<double> min_x, max_x;
    std::optional<double> min_y, max_y;
    std::optional<double> min_z, max_z;
    bool keep_inside = true;   ///< True=keep inside bounds, false=remove inside
};

/**
 * @brief Pass-Through filter (crop by axis bounds).
 * 
 * Removes points outside (or inside) specified bounds along each axis.
 * Useful for extracting regions of interest from a scan.
 * 
 * @param cloud Input point cloud
 * @param config Bounding limits
 * @return Filtered point cloud
 */
PointCloud pass_through_filter(
    const PointCloud& cloud,
    const PassThroughConfig& config);

/**
 * @brief Configuration for Moving Average filter.
 */
struct MovingAverageConfig {
    int window_size = 5;              ///< Number of nearest neighbors for averaging
    bool preserve_edges = true;       ///< Preserve sharp elevation changes
    double edge_threshold = 0.5;      ///< Threshold for edge detection (meters)
};

/**
 * @brief Moving Average smoothing filter.
 * 
 * Smooths point positions by averaging with k nearest neighbors.
 * Primarily smooths elevation (Z) while preserving XY positions.
 * Optional edge preservation prevents blurring of sharp features.
 * 
 * @param cloud Input point cloud
 * @param config Filter configuration
 * @return Smoothed point cloud
 */
PointCloud moving_average_filter(
    const PointCloud& cloud,
    const MovingAverageConfig& config = {});

/**
 * @brief Configuration for Gaussian smoothing filter.
 */
struct GaussianConfig {
    double sigma = 0.1;         ///< Gaussian standard deviation (meters)
    int neighbor_count = 20;    ///< Number of neighbors to consider
};

/**
 * @brief Gaussian smoothing filter for noise reduction.
 * 
 * Applies Gaussian-weighted averaging to point positions.
 * Points closer to the center point receive higher weights.
 * Effective at reducing sensor noise while preserving features.
 * 
 * @param cloud Input point cloud
 * @param config Filter parameters
 * @return Smoothed point cloud
 */
PointCloud gaussian_filter(
    const PointCloud& cloud,
    const GaussianConfig& config = {});

/**
 * @brief Configuration for RANSAC ground plane detection.
 */
struct GroundPlaneConfig {
    double distance_threshold = 0.3;  ///< Max distance to plane (meters)
    int max_iterations = 1000;        ///< RANSAC iteration limit
    double min_inlier_ratio = 0.3;    ///< Minimum fraction of inliers
};

/**
 * @brief Result of ground plane detection.
 */
struct GroundPlaneResult {
    PointCloud ground_points;         ///< Points on the ground plane
    PointCloud non_ground_points;     ///< Points above ground
    double plane_a, plane_b, plane_c, plane_d;  ///< Plane equation ax+by+cz+d=0
    size_t inlier_count;
    double inlier_ratio;
};

/**
 * @brief RANSAC-based ground plane detection.
 * 
 * Fits a plane model to the point cloud using RANSAC.
 * Separates ground points from above-ground objects.
 * Critical for construction site and mining analysis.
 * 
 * @param cloud Input point cloud
 * @param config RANSAC parameters
 * @return Ground plane detection result
 */
GroundPlaneResult detect_ground_plane(
    const PointCloud& cloud,
    const GroundPlaneConfig& config = {});

}} // namespace pcl::filters
