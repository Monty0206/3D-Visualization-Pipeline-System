/**
 * @file io.h
 * @brief Point cloud file I/O (PLY, XYZ formats).
 */
#pragma once

#include "point_cloud.h"
#include <string>
#include <fstream>

namespace pcl { namespace io {

/**
 * @brief Read a PLY file into a PointCloud.
 * Supports both ASCII and binary PLY formats.
 */
PointCloud read_ply(const std::string& filepath);

/**
 * @brief Read an XYZ file into a PointCloud.
 * Format: x y z [r g b] [intensity] per line
 */
PointCloud read_xyz(const std::string& filepath);

/**
 * @brief Write a PointCloud to PLY format (ASCII).
 */
bool write_ply(const PointCloud& cloud, const std::string& filepath, bool binary = false);

/**
 * @brief Write a PointCloud to XYZ format.
 */
bool write_xyz(const PointCloud& cloud, const std::string& filepath, bool include_color = true);

/**
 * @brief Auto-detect format and read a point cloud file.
 */
PointCloud read_auto(const std::string& filepath);

/**
 * @brief Streaming reader for large files (>1GB).
 * Processes chunks without loading entire file into memory.
 */
class StreamingReader {
public:
    explicit StreamingReader(const std::string& filepath, size_t chunk_size = 100000);
    
    /// Read next chunk, returns false when done
    bool read_chunk(PointCloud& chunk);
    
    /// Total points read so far
    [[nodiscard]] size_t total_read() const { return total_read_; }
    
    /// Whether reading is complete
    [[nodiscard]] bool is_done() const { return done_; }

private:
    std::ifstream file_;
    std::string filepath_;
    size_t chunk_size_;
    size_t total_read_ = 0;
    bool done_ = false;
    bool header_parsed_ = false;
    std::string format_;
};

}} // namespace pcl::io
