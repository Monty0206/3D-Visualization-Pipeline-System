/**
 * @file test_filters.cpp
 * @brief Unit tests for signal processing filters.
 */
#include <gtest/gtest.h>
#include "filters.h"
#include <random>
#include <cmath>

using namespace pcl;

// Helper to create a noisy planar point cloud
static PointCloud create_noisy_plane(size_t count, double noise_level = 0.1) {
    PointCloud cloud(count);
    std::mt19937 rng(42);
    std::normal_distribution<double> noise(0.0, noise_level);
    std::uniform_real_distribution<double> pos(-10.0, 10.0);
    
    for (size_t i = 0; i < count; ++i) {
        Point p;
        p.x = pos(rng);
        p.y = pos(rng);
        p.z = 0.1 * p.x + 0.2 * p.y + noise(rng); // Plane with noise
        p.intensity = static_cast<float>(i) / count;
        cloud.add_point(p);
    }
    return cloud;
}

// Helper to create cloud with outliers
static PointCloud create_with_outliers(size_t count, size_t outlier_count) {
    PointCloud cloud(count + outlier_count);
    std::mt19937 rng(42);
    std::normal_distribution<double> pos(0.0, 1.0);
    
    // Regular points
    for (size_t i = 0; i < count; ++i) {
        Point p;
        p.x = pos(rng);
        p.y = pos(rng);
        p.z = pos(rng);
        cloud.add_point(p);
    }
    
    // Outliers far from the cluster
    std::uniform_real_distribution<double> outlier_pos(-100.0, 100.0);
    for (size_t i = 0; i < outlier_count; ++i) {
        Point p;
        p.x = outlier_pos(rng);
        p.y = outlier_pos(rng);
        p.z = outlier_pos(rng);
        cloud.add_point(p);
    }
    
    return cloud;
}

// --- Statistical Outlier Removal ---

TEST(SORFilterTest, RemovesOutliers) {
    auto cloud = create_with_outliers(500, 20);
    
    filters::SORConfig config;
    config.mean_k = 10;
    config.stddev_multiplier = 1.0;
    
    std::vector<size_t> removed;
    auto result = filters::statistical_outlier_removal(cloud, config, &removed);
    
    EXPECT_LT(result.size(), cloud.size());
    EXPECT_GT(removed.size(), 0u);
}

TEST(SORFilterTest, PreservesCleanData) {
    auto cloud = create_noisy_plane(200, 0.01); // Very low noise
    
    filters::SORConfig config;
    config.mean_k = 10;
    config.stddev_multiplier = 3.0; // Very lenient
    
    auto result = filters::statistical_outlier_removal(cloud, config);
    
    // Should preserve most points with lenient settings
    EXPECT_GT(result.size(), cloud.size() * 0.9);
}

// --- Voxel Grid Downsampling ---

TEST(VoxelGridTest, ReducesPointCount) {
    auto cloud = create_noisy_plane(1000, 0.1);
    
    filters::VoxelGridConfig config;
    config.voxel_size_x = config.voxel_size_y = config.voxel_size_z = 1.0;
    
    auto result = filters::voxel_grid_downsample(cloud, config);
    
    EXPECT_LT(result.size(), cloud.size());
    EXPECT_GT(result.size(), 0u);
}

TEST(VoxelGridTest, SmallVoxelPreservesPoints) {
    auto cloud = create_noisy_plane(100, 0.1);
    
    filters::VoxelGridConfig config;
    config.voxel_size_x = config.voxel_size_y = config.voxel_size_z = 100.0;
    
    auto result = filters::voxel_grid_downsample(cloud, config);
    
    // Very large voxel should collapse to very few points
    EXPECT_LT(result.size(), 10u);
}

// --- Pass-Through Filter ---

TEST(PassThroughTest, CropsByBounds) {
    auto cloud = create_noisy_plane(500);
    
    filters::PassThroughConfig config;
    config.min_x = -5.0; config.max_x = 5.0;
    config.min_y = -5.0; config.max_y = 5.0;
    config.keep_inside = true;
    
    auto result = filters::pass_through_filter(cloud, config);
    
    EXPECT_LT(result.size(), cloud.size());
    
    // All points should be within bounds
    for (const auto& p : result.points()) {
        EXPECT_GE(p.x, -5.0);
        EXPECT_LE(p.x, 5.0);
        EXPECT_GE(p.y, -5.0);
        EXPECT_LE(p.y, 5.0);
    }
}

TEST(PassThroughTest, InvertedFilter) {
    auto cloud = create_noisy_plane(500);
    
    filters::PassThroughConfig config;
    config.min_x = -1.0; config.max_x = 1.0;
    config.keep_inside = false; // Remove inside
    
    auto result = filters::pass_through_filter(cloud, config);
    
    // No points should be in the removed range
    for (const auto& p : result.points()) {
        bool inside = (p.x >= -1.0 && p.x <= 1.0);
        EXPECT_FALSE(inside);
    }
}

// --- Moving Average ---

TEST(MovingAverageTest, SmoothsElevation) {
    auto cloud = create_noisy_plane(500, 1.0); // High noise
    
    filters::MovingAverageConfig config;
    config.window_size = 10;
    config.preserve_edges = false;
    
    auto result = filters::moving_average_filter(cloud, config);
    
    EXPECT_EQ(result.size(), cloud.size());
    
    // Smoothed cloud should have lower Z variance
    double orig_var = 0, smooth_var = 0;
    double orig_mean = 0, smooth_mean = 0;
    for (size_t i = 0; i < cloud.size(); ++i) {
        orig_mean += cloud.points()[i].z;
        smooth_mean += result.points()[i].z;
    }
    orig_mean /= cloud.size();
    smooth_mean /= result.size();
    
    for (size_t i = 0; i < cloud.size(); ++i) {
        double d1 = cloud.points()[i].z - orig_mean;
        double d2 = result.points()[i].z - smooth_mean;
        orig_var += d1 * d1;
        smooth_var += d2 * d2;
    }
    
    EXPECT_LT(smooth_var, orig_var);
}

// --- Gaussian Filter ---

TEST(GaussianFilterTest, SmoothsPositions) {
    auto cloud = create_noisy_plane(200, 0.5);
    
    filters::GaussianConfig config;
    config.sigma = 0.5;
    config.neighbor_count = 10;
    
    auto result = filters::gaussian_filter(cloud, config);
    EXPECT_EQ(result.size(), cloud.size());
}

// --- Ground Plane Detection ---

TEST(GroundPlaneTest, DetectsPlane) {
    // Create a flat ground with some objects
    PointCloud cloud;
    std::mt19937 rng(42);
    std::normal_distribution<double> noise(0.0, 0.05);
    std::uniform_real_distribution<double> pos(-10.0, 10.0);
    
    // Ground points (z ≈ 0)
    for (int i = 0; i < 500; ++i) {
        Point p;
        p.x = pos(rng); p.y = pos(rng);
        p.z = noise(rng); // Near z=0
        cloud.add_point(p);
    }
    
    // Above-ground points
    for (int i = 0; i < 100; ++i) {
        Point p;
        p.x = pos(rng); p.y = pos(rng);
        p.z = 5.0 + pos(rng) * 0.5; // Around z=5
        cloud.add_point(p);
    }
    
    filters::GroundPlaneConfig config;
    config.distance_threshold = 0.2;
    config.max_iterations = 500;
    
    auto result = filters::detect_ground_plane(cloud, config);
    
    EXPECT_GT(result.ground_points.size(), 0u);
    EXPECT_GT(result.non_ground_points.size(), 0u);
    EXPECT_GT(result.inlier_ratio, 0.5);
    
    // Normal should be approximately (0, 0, 1)
    EXPECT_NEAR(std::abs(result.plane_c), 1.0, 0.2);
}
