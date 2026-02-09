/**
 * @file kdtree.h
 * @brief KD-Tree spatial index for fast nearest-neighbor searches.
 * 
 * 3D KD-Tree implementation optimized for point cloud data.
 * Supports k-nearest-neighbor (kNN) and radius searches.
 * Balanced tree construction using median-of-three partitioning.
 */
#pragma once

#include "point_cloud.h"
#include <vector>
#include <memory>
#include <queue>
#include <functional>

namespace pcl {

/**
 * @brief Result of a nearest-neighbor search.
 */
struct NearestNeighborResult {
    size_t index;       ///< Index of the point in the original cloud
    double distance;    ///< Distance to the query point

    bool operator>(const NearestNeighborResult& other) const {
        return distance > other.distance;
    }
    bool operator<(const NearestNeighborResult& other) const {
        return distance < other.distance;
    }
};

/**
 * @brief 3D KD-Tree for spatial indexing of point clouds.
 * 
 * Provides O(log n) average-case nearest neighbor queries.
 * Construction is O(n log n) using balanced partitioning.
 * Thread-safe for concurrent read queries after construction.
 */
class KDTree {
public:
    KDTree() = default;
    ~KDTree() = default;
    
    // Non-copyable, movable
    KDTree(const KDTree&) = delete;
    KDTree& operator=(const KDTree&) = delete;
    KDTree(KDTree&&) noexcept = default;
    KDTree& operator=(KDTree&&) noexcept = default;

    /**
     * @brief Build the KD-Tree from a point cloud.
     * @param cloud The point cloud to index
     * 
     * Constructs a balanced tree. O(n log n) time complexity.
     */
    void build(const PointCloud& cloud);

    /**
     * @brief Find the k nearest neighbors to a query point.
     * @param query The query point
     * @param k Number of neighbors to find
     * @return Vector of (index, distance) pairs, sorted by distance
     */
    [[nodiscard]] std::vector<NearestNeighborResult> knn_search(
        const Point& query, size_t k) const;

    /**
     * @brief Find all points within a radius of a query point.
     * @param query The query point
     * @param radius Search radius
     * @return Vector of (index, distance) pairs within radius
     */
    [[nodiscard]] std::vector<NearestNeighborResult> radius_search(
        const Point& query, double radius) const;

    /**
     * @brief Find the single nearest neighbor.
     * @param query The query point
     * @return Nearest neighbor result
     */
    [[nodiscard]] NearestNeighborResult nearest(const Point& query) const;

    /// Number of points indexed
    [[nodiscard]] size_t size() const { return points_.size(); }

    /// Whether the tree has been built
    [[nodiscard]] bool is_built() const { return root_ != nullptr; }

private:
    struct Node {
        size_t point_index;     ///< Index into the points array
        int split_axis;         ///< Axis used for splitting (0=x, 1=y, 2=z)
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;
    };

    /// Recursively build the tree
    std::unique_ptr<Node> build_recursive(
        std::vector<size_t>& indices, int depth);

    /// Recursive kNN search
    void knn_recursive(
        const Node* node,
        const Point& query,
        size_t k,
        std::priority_queue<NearestNeighborResult>& heap) const;

    /// Recursive radius search
    void radius_recursive(
        const Node* node,
        const Point& query,
        double radius_sq,
        std::vector<NearestNeighborResult>& results) const;

    /// Get coordinate value along an axis
    [[nodiscard]] double get_axis_value(const Point& p, int axis) const;

    std::unique_ptr<Node> root_;
    std::vector<Point> points_;  ///< Copy of indexed points
};

} // namespace pcl
