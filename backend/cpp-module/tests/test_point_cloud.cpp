/**
 * @file test_point_cloud.cpp
 * @brief Unit tests for core PointCloud operations.
 */
#include <gtest/gtest.h>
#include "point_cloud.h"

using namespace pcl;

class PointCloudTest : public ::testing::Test {
protected:
    PointCloud cloud;

    void SetUp() override {
        // Create a simple test cloud with 100 points in a cube
        for (int i = 0; i < 100; ++i) {
            Point p;
            p.x = static_cast<double>(i % 10);
            p.y = static_cast<double>((i / 10) % 10);
            p.z = static_cast<double>(i) * 0.1;
            p.r = static_cast<uint8_t>(i * 2);
            p.g = static_cast<uint8_t>(255 - i * 2);
            p.b = 128;
            p.intensity = static_cast<float>(i) / 100.0f;
            cloud.add_point(p);
        }
    }
};

TEST_F(PointCloudTest, AddAndAccessPoints) {
    EXPECT_EQ(cloud.size(), 100);
    EXPECT_FALSE(cloud.empty());
    
    const Point& p = cloud.at(0);
    EXPECT_DOUBLE_EQ(p.x, 0.0);
    EXPECT_DOUBLE_EQ(p.y, 0.0);
}

TEST_F(PointCloudTest, ComputeBounds) {
    auto bounds = cloud.compute_bounds();
    EXPECT_DOUBLE_EQ(bounds.min_x, 0.0);
    EXPECT_DOUBLE_EQ(bounds.max_x, 9.0);
    EXPECT_NEAR(bounds.max_z, 9.9, 0.01);
}

TEST_F(PointCloudTest, ComputeDensity) {
    double density = cloud.compute_density();
    EXPECT_GT(density, 0.0);
}

TEST_F(PointCloudTest, Translate) {
    cloud.translate(1.0, 2.0, 3.0);
    EXPECT_DOUBLE_EQ(cloud.at(0).x, 1.0);
    EXPECT_DOUBLE_EQ(cloud.at(0).y, 2.0);
    EXPECT_DOUBLE_EQ(cloud.at(0).z, 3.0);
}

TEST_F(PointCloudTest, Scale) {
    cloud.scale(2.0, 2.0, 2.0);
    EXPECT_DOUBLE_EQ(cloud.at(1).x, 2.0);
}

TEST_F(PointCloudTest, CenterAtOrigin) {
    cloud.center_at_origin();
    auto bounds = cloud.compute_bounds();
    double cx = (bounds.min_x + bounds.max_x) / 2.0;
    double cy = (bounds.min_y + bounds.max_y) / 2.0;
    EXPECT_NEAR(cx, 0.0, 0.001);
    EXPECT_NEAR(cy, 0.0, 0.001);
}

TEST_F(PointCloudTest, Decimate) {
    auto decimated = cloud.decimate(5);
    EXPECT_EQ(decimated.size(), 20); // 100 / 5
}

TEST_F(PointCloudTest, RandomSample) {
    auto sampled = cloud.random_sample(10);
    EXPECT_EQ(sampled.size(), 10);
}

TEST_F(PointCloudTest, Merge) {
    PointCloud other;
    Point p; p.x = 100; p.y = 200; p.z = 300;
    other.add_point(p);
    
    cloud.merge(other);
    EXPECT_EQ(cloud.size(), 101);
}

TEST_F(PointCloudTest, ColorByElevation) {
    cloud.color_by_elevation();
    // Lowest point should be blue-ish, highest should be red-ish
    EXPECT_GT(cloud.at(0).b, cloud.at(0).r); // Low elevation = blue
}

TEST_F(PointCloudTest, GetMetadata) {
    auto meta = cloud.get_metadata();
    EXPECT_EQ(meta.point_count, 100);
    EXPECT_GT(meta.density, 0.0);
}

TEST(PointTest, DistanceTo) {
    Point a, b;
    a.x = 0; a.y = 0; a.z = 0;
    b.x = 3; b.y = 4; b.z = 0;
    EXPECT_DOUBLE_EQ(a.distance_to(b), 5.0);
}

TEST(PointTest, DistanceSq) {
    Point a, b;
    a.x = 0; a.y = 0; a.z = 0;
    b.x = 1; b.y = 1; b.z = 1;
    EXPECT_DOUBLE_EQ(a.distance_sq(b), 3.0);
}
