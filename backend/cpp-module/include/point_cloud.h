/**
 * @file point_cloud.h
 * @brief Core Point Cloud data structures and operations.
 * 
 * High-performance point cloud processing library for LiDAR and 3D sensor data.
 * Designed for construction and mining applications with multi-threaded support.
 * 
 * @author 3D PointCloud Viz Team
 * @version 1.0.0
 */
#pragma once

#include <vector>
#include <array>
#include <string>
#include <cstdint>
#include <memory>
#include <functional>
#include <limits>
#include <cmath>
#include <algorithm>
#include <mutex>

namespace pcl {

/**
 * @brief Represents a single 3D point with associated attributes.
 * 
 * Stores XYZ coordinates, RGB color, intensity, classification,
 * and normal vector. Aligned for SIMD-friendly memory access.
 */
struct alignas(64) Point {
    // Position (meters)
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    // Color (0-255)
    uint8_t r = 255;
    uint8_t g = 255;
    uint8_t b = 255;
    uint8_t a = 255;

    // LiDAR attributes
    float intensity = 0.0f;        ///< Return intensity [0, 1]
    uint8_t classification = 0;     ///< LAS classification code
    uint8_t return_number = 0;      ///< Return number
    uint8_t number_of_returns = 0;  ///< Total returns for this pulse

    // Normal vector (computed)
    float nx = 0.0f;
    float ny = 0.0f;
    float nz = 0.0f;

    /// Euclidean distance to another point
    [[nodiscard]] double distance_to(const Point& other) const {
        double dx = x - other.x;
        double dy = y - other.y;
        double dz = z - other.z;
        return std::sqrt(dx * dx + dy * dy + dz * dz);
    }

    /// Squared distance (faster, avoids sqrt)
    [[nodiscard]] double distance_sq(const Point& other) const {
        double dx = x - other.x;
        double dy = y - other.y;
        double dz = z - other.z;
        return dx * dx + dy * dy + dz * dz;
    }
};

/**
 * @brief Axis-aligned bounding box for a set of 3D points.
 */
struct BoundingBox {
    double min_x = std::numeric_limits<double>::max();
    double min_y = std::numeric_limits<double>::max();
    double min_z = std::numeric_limits<double>::max();
    double max_x = std::numeric_limits<double>::lowest();
    double max_y = std::numeric_limits<double>::lowest();
    double max_z = std::numeric_limits<double>::lowest();

    /// Expand bounds to include a point
    void expand(const Point& p) {
        min_x = std::min(min_x, p.x);
        min_y = std::min(min_y, p.y);
        min_z = std::min(min_z, p.z);
        max_x = std::max(max_x, p.x);
        max_y = std::max(max_y, p.y);
        max_z = std::max(max_z, p.z);
    }

    [[nodiscard]] double width()  const { return max_x - min_x; }
    [[nodiscard]] double height() const { return max_y - min_y; }
    [[nodiscard]] double depth()  const { return max_z - min_z; }
    [[nodiscard]] double volume() const { return width() * height() * depth(); }

    [[nodiscard]] bool contains(const Point& p) const {
        return p.x >= min_x && p.x <= max_x &&
               p.y >= min_y && p.y <= max_y &&
               p.z >= min_z && p.z <= max_z;
    }
};

/**
 * @brief Dataset metadata for point cloud files.
 */
struct DatasetMetadata {
    std::string name;
    std::string format;                ///< "PLY", "XYZ", "LAS"
    size_t point_count = 0;
    size_t file_size_bytes = 0;
    BoundingBox bounds;
    double density = 0.0;              ///< Points per cubic meter
    bool has_color = false;
    bool has_normals = false;
    bool has_intensity = false;
    bool has_classification = false;
};

/**
 * @brief Progress callback for long-running operations.
 */
using ProgressCallback = std::function<void(float percentage, const std::string& message)>;

/**
 * @brief Main point cloud container and processor.
 * 
 * Manages a collection of 3D points with efficient memory layout.
 * Supports streaming ingestion for large datasets (>1GB).
 * Thread-safe for read operations when processing is complete.
 */
class PointCloud {
public:
    PointCloud() = default;
    explicit PointCloud(size_t reserve_count);
    PointCloud(const PointCloud&) = default;
    PointCloud(PointCloud&&) noexcept = default;
    PointCloud& operator=(const PointCloud&) = default;
    PointCloud& operator=(PointCloud&&) noexcept = default;
    ~PointCloud() = default;

    // --- Data Access ---
    
    /// Add a single point
    void add_point(const Point& point);
    
    /// Add multiple points at once (batch insert)
    void add_points(const std::vector<Point>& points);
    
    /// Reserve memory for expected point count
    void reserve(size_t count);
    
    /// Clear all points
    void clear();

    /// Access point by index  
    [[nodiscard]] const Point& at(size_t index) const;
    Point& at(size_t index);
    
    /// Direct access to underlying data
    [[nodiscard]] const std::vector<Point>& points() const { return points_; }
    std::vector<Point>& points() { return points_; }
    
    /// Number of points
    [[nodiscard]] size_t size() const { return points_.size(); }
    [[nodiscard]] bool empty() const { return points_.empty(); }

    // --- Spatial Operations ---
    
    /// Compute and cache bounding box
    [[nodiscard]] BoundingBox compute_bounds() const;
    
    /// Compute point density (points per cubic unit)
    [[nodiscard]] double compute_density() const;
    
    /// Get dataset metadata
    [[nodiscard]] DatasetMetadata get_metadata() const;

    // --- Transformations ---
    
    /// Translate all points by offset
    void translate(double dx, double dy, double dz);
    
    /// Scale all points from origin
    void scale(double sx, double sy, double sz);
    
    /// Center the point cloud at origin
    void center_at_origin();

    // --- Color Mapping ---
    
    /// Assign colors based on elevation (Z) using a colormap
    void color_by_elevation();
    
    /// Assign colors based on intensity
    void color_by_intensity();
    
    /// Assign colors based on classification code
    void color_by_classification();

    // --- Utilities ---
    
    /// Create a decimated copy (every nth point)
    [[nodiscard]] PointCloud decimate(size_t factor) const;
    
    /// Create a random subsample
    [[nodiscard]] PointCloud random_sample(size_t count) const;
    
    /// Merge another point cloud into this one
    void merge(const PointCloud& other);

    /// Set progress callback for long operations
    void set_progress_callback(ProgressCallback callback);

    /// Set metadata
    void set_metadata(const DatasetMetadata& meta) { metadata_ = meta; }

private:
    std::vector<Point> points_;
    DatasetMetadata metadata_;
    ProgressCallback progress_callback_;
    mutable std::mutex mutex_;
};

} // namespace pcl
