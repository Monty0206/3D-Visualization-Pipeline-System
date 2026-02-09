/**
 * @file test_kdtree.cpp
 * @brief Unit tests for KD-Tree spatial index.
 */
#include <gtest/gtest.h>
#include "kdtree.h"
#include <cmath>

using namespace pcl;

class KDTreeTest : public ::testing::Test {
protected:
    PointCloud cloud;
    KDTree tree;

    void SetUp() override {
        // Create grid of points
        for (int x = 0; x < 10; ++x) {
            for (int y = 0; y < 10; ++y) {
                for (int z = 0; z < 10; ++z) {
                    Point p;
                    p.x = static_cast<double>(x);
                    p.y = static_cast<double>(y);
                    p.z = static_cast<double>(z);
                    cloud.add_point(p);
                }
            }
        }
        tree.build(cloud);
    }
};

TEST_F(KDTreeTest, BuildTree) {
    EXPECT_TRUE(tree.is_built());
    EXPECT_EQ(tree.size(), 1000);
}

TEST_F(KDTreeTest, NearestNeighbor) {
    Point query;
    query.x = 0.1; query.y = 0.1; query.z = 0.1;
    
    auto result = tree.nearest(query);
    const auto& nearest = cloud.at(result.index);
    
    EXPECT_NEAR(nearest.x, 0.0, 0.001);
    EXPECT_NEAR(nearest.y, 0.0, 0.001);
    EXPECT_NEAR(nearest.z, 0.0, 0.001);
}

TEST_F(KDTreeTest, KNNSearch) {
    Point query;
    query.x = 5.0; query.y = 5.0; query.z = 5.0;
    
    auto results = tree.knn_search(query, 6);
    EXPECT_EQ(results.size(), 6);
    
    // First result should be the exact point
    EXPECT_NEAR(results[0].distance, 0.0, 0.001);
    
    // Results should be sorted by distance
    for (size_t i = 1; i < results.size(); ++i) {
        EXPECT_GE(results[i].distance, results[i-1].distance);
    }
}

TEST_F(KDTreeTest, RadiusSearch) {
    Point query;
    query.x = 5.0; query.y = 5.0; query.z = 5.0;
    
    auto results = tree.radius_search(query, 1.5);
    
    // All results should be within radius
    for (const auto& r : results) {
        EXPECT_LE(r.distance, 1.5);
    }
    
    // Should find at least the point itself and its 6 direct neighbors
    EXPECT_GE(results.size(), 7u);
}

TEST_F(KDTreeTest, EmptyCloud) {
    PointCloud empty;
    KDTree empty_tree;
    empty_tree.build(empty);
    EXPECT_FALSE(empty_tree.is_built());
}
