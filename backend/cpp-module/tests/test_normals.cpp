/**
 * @file test_normals.cpp
 * @brief Unit tests for normal estimation.
 */
#include <gtest/gtest.h>
#include "normal_estimation.h"
#include <cmath>

using namespace pcl;

TEST(NormalEstimationTest, FlatPlane) {
    // Create a flat XY plane (z=0)
    PointCloud cloud;
    for (int x = 0; x < 10; ++x) {
        for (int y = 0; y < 10; ++y) {
            Point p;
            p.x = static_cast<double>(x);
            p.y = static_cast<double>(y);
            p.z = 0.0;
            cloud.add_point(p);
        }
    }
    
    NormalEstimationConfig config;
    config.k_neighbors = 10;
    config.orient_normals = true;
    
    estimate_normals(cloud, config);
    
    // Normals should be approximately (0, 0, 1) for flat XY plane
    for (const auto& p : cloud.points()) {
        EXPECT_NEAR(std::abs(p.nz), 1.0, 0.2);
    }
}

TEST(NormalEstimationTest, TiltedPlane) {
    // Create plane: z = x (45-degree tilt)
    PointCloud cloud;
    for (int x = 0; x < 10; ++x) {
        for (int y = 0; y < 10; ++y) {
            Point p;
            p.x = static_cast<double>(x);
            p.y = static_cast<double>(y);
            p.z = static_cast<double>(x);
            cloud.add_point(p);
        }
    }
    
    NormalEstimationConfig config;
    config.k_neighbors = 10;
    
    estimate_normals(cloud, config);
    
    // Normal should be roughly (-1/√2, 0, 1/√2)
    // Check that nx and nz have significant magnitude
    const auto& p = cloud.at(50); // Center-ish point
    EXPECT_GT(std::abs(p.nx), 0.3);
    EXPECT_GT(std::abs(p.nz), 0.3);
}

TEST(NormalEstimationTest, TooFewPoints) {
    PointCloud cloud;
    Point p; p.x = 1; p.y = 2; p.z = 3;
    cloud.add_point(p);
    
    // Should not crash with too few points
    NormalEstimationConfig config;
    estimate_normals(cloud, config);
}
