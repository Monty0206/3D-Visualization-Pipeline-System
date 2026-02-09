/**
 * @file test_io.cpp
 * @brief Unit tests for file I/O operations.
 */
#include <gtest/gtest.h>
#include "io.h"
#include <filesystem>
#include <fstream>

using namespace pcl;

class IOTest : public ::testing::Test {
protected:
    std::string test_dir = "test_output";
    
    void SetUp() override {
        std::filesystem::create_directories(test_dir);
    }
    
    void TearDown() override {
        std::filesystem::remove_all(test_dir);
    }
    
    PointCloud create_test_cloud() {
        PointCloud cloud;
        for (int i = 0; i < 50; ++i) {
            Point p;
            p.x = i * 0.5; p.y = i * 0.3; p.z = i * 0.1;
            p.r = 100; p.g = 150; p.b = 200;
            p.intensity = 0.5f;
            cloud.add_point(p);
        }
        return cloud;
    }
};

TEST_F(IOTest, WriteThenReadPLY) {
    auto cloud = create_test_cloud();
    std::string path = test_dir + "/test.ply";
    
    EXPECT_TRUE(io::write_ply(cloud, path));
    
    auto loaded = io::read_ply(path);
    EXPECT_EQ(loaded.size(), cloud.size());
    
    EXPECT_NEAR(loaded.at(0).x, cloud.at(0).x, 0.001);
    EXPECT_NEAR(loaded.at(0).y, cloud.at(0).y, 0.001);
    EXPECT_NEAR(loaded.at(0).z, cloud.at(0).z, 0.001);
}

TEST_F(IOTest, WriteThenReadXYZ) {
    auto cloud = create_test_cloud();
    std::string path = test_dir + "/test.xyz";
    
    EXPECT_TRUE(io::write_xyz(cloud, path));
    
    auto loaded = io::read_xyz(path);
    EXPECT_EQ(loaded.size(), cloud.size());
    
    EXPECT_NEAR(loaded.at(0).x, cloud.at(0).x, 0.001);
}

TEST_F(IOTest, ReadAutoDetectsFormat) {
    auto cloud = create_test_cloud();
    std::string ply_path = test_dir + "/auto.ply";
    std::string xyz_path = test_dir + "/auto.xyz";
    
    io::write_ply(cloud, ply_path);
    io::write_xyz(cloud, xyz_path);
    
    auto ply_loaded = io::read_auto(ply_path);
    auto xyz_loaded = io::read_auto(xyz_path);
    
    EXPECT_EQ(ply_loaded.size(), cloud.size());
    EXPECT_EQ(xyz_loaded.size(), cloud.size());
}

TEST_F(IOTest, ReadNonexistentFile) {
    EXPECT_THROW(io::read_ply("nonexistent.ply"), std::runtime_error);
    EXPECT_THROW(io::read_xyz("nonexistent.xyz"), std::runtime_error);
}

TEST_F(IOTest, UnsupportedFormat) {
    EXPECT_THROW(io::read_auto("file.unsupported"), std::runtime_error);
}
