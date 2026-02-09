/**
 * @file voxel_grid.cpp
 * @brief Voxel Grid downsampling implementation.
 * 
 * Algorithm:
 * 1. Compute bounding box and voxel grid dimensions
 * 2. Hash each point into a voxel using 3D grid indices
 * 3. For each occupied voxel, compute centroid of all points
 * 4. Output one point per voxel (the centroid)
 * 
 * Uses spatial hashing for O(n) average-case performance.
 */
#include "filters.h"
#include <unordered_map>
#include <cmath>

namespace pcl { namespace filters {

// Hash function for 3D voxel indices
struct VoxelHash {
    size_t operator()(const std::array<int64_t, 3>& key) const {
        // Combine hashes using FNV-1a inspired mixing
        size_t h = 14695981039346656037ULL;
        for (int i = 0; i < 3; ++i) {
            h ^= static_cast<size_t>(key[i]);
            h *= 1099511628211ULL;
        }
        return h;
    }
};

struct VoxelAccumulator {
    double sum_x = 0, sum_y = 0, sum_z = 0;
    double sum_r = 0, sum_g = 0, sum_b = 0;
    float sum_intensity = 0;
    float sum_nx = 0, sum_ny = 0, sum_nz = 0;
    size_t count = 0;
    uint8_t classification = 0; // Most frequent classification
};

PointCloud voxel_grid_downsample(
    const PointCloud& cloud,
    const VoxelGridConfig& config) {
    
    if (cloud.empty()) return PointCloud();
    
    auto bounds = cloud.compute_bounds();
    
    // Voxel grid mapping
    using VoxelKey = std::array<int64_t, 3>;
    std::unordered_map<VoxelKey, VoxelAccumulator, VoxelHash> voxels;
    
    // Reserve approximate capacity
    size_t estimated_voxels = std::min(cloud.size(), 
        static_cast<size_t>(
            (bounds.width() / config.voxel_size_x + 1) *
            (bounds.height() / config.voxel_size_y + 1) *
            (bounds.depth() / config.voxel_size_z + 1)
        ));
    voxels.reserve(estimated_voxels);
    
    // Hash points into voxels
    for (const auto& p : cloud.points()) {
        VoxelKey key = {
            static_cast<int64_t>(std::floor((p.x - bounds.min_x) / config.voxel_size_x)),
            static_cast<int64_t>(std::floor((p.y - bounds.min_y) / config.voxel_size_y)),
            static_cast<int64_t>(std::floor((p.z - bounds.min_z) / config.voxel_size_z))
        };
        
        auto& voxel = voxels[key];
        voxel.sum_x += p.x;
        voxel.sum_y += p.y;
        voxel.sum_z += p.z;
        voxel.sum_r += p.r;
        voxel.sum_g += p.g;
        voxel.sum_b += p.b;
        voxel.sum_intensity += p.intensity;
        voxel.sum_nx += p.nx;
        voxel.sum_ny += p.ny;
        voxel.sum_nz += p.nz;
        voxel.count++;
        voxel.classification = p.classification; // Last classification wins
    }
    
    // Create output with centroids
    PointCloud result(voxels.size());
    
    for (const auto& [key, voxel] : voxels) {
        double inv = 1.0 / voxel.count;
        Point centroid;
        centroid.x = voxel.sum_x * inv;
        centroid.y = voxel.sum_y * inv;
        centroid.z = voxel.sum_z * inv;
        centroid.r = static_cast<uint8_t>(voxel.sum_r * inv);
        centroid.g = static_cast<uint8_t>(voxel.sum_g * inv);
        centroid.b = static_cast<uint8_t>(voxel.sum_b * inv);
        centroid.intensity = static_cast<float>(voxel.sum_intensity * inv);
        centroid.classification = voxel.classification;
        
        // Normalize averaged normal
        float nx = static_cast<float>(voxel.sum_nx * inv);
        float ny = static_cast<float>(voxel.sum_ny * inv);
        float nz = static_cast<float>(voxel.sum_nz * inv);
        float len = std::sqrt(nx * nx + ny * ny + nz * nz);
        if (len > 0.0001f) {
            centroid.nx = nx / len;
            centroid.ny = ny / len;
            centroid.nz = nz / len;
        }
        
        result.add_point(centroid);
    }
    
    return result;
}

}} // namespace pcl::filters
