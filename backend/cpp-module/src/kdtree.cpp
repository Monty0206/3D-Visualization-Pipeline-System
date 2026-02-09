/**
 * @file kdtree.cpp
 * @brief KD-Tree implementation for spatial indexing.
 */
#include "kdtree.h"
#include <algorithm>
#include <numeric>
#include <cmath>

namespace pcl {

void KDTree::build(const PointCloud& cloud) {
    points_ = cloud.points();
    if (points_.empty()) return;
    
    std::vector<size_t> indices(points_.size());
    std::iota(indices.begin(), indices.end(), 0);
    
    root_ = build_recursive(indices, 0);
}

std::unique_ptr<KDTree::Node> KDTree::build_recursive(
    std::vector<size_t>& indices, int depth) {
    
    if (indices.empty()) return nullptr;
    
    int axis = depth % 3;
    
    // Sort by the current axis to find median
    std::sort(indices.begin(), indices.end(),
        [this, axis](size_t a, size_t b) {
            return get_axis_value(points_[a], axis) < 
                   get_axis_value(points_[b], axis);
        });
    
    size_t median = indices.size() / 2;
    
    auto node = std::make_unique<Node>();
    node->point_index = indices[median];
    node->split_axis = axis;
    
    // Build left and right subtrees
    std::vector<size_t> left_indices(indices.begin(), indices.begin() + median);
    std::vector<size_t> right_indices(indices.begin() + median + 1, indices.end());
    
    node->left = build_recursive(left_indices, depth + 1);
    node->right = build_recursive(right_indices, depth + 1);
    
    return node;
}

std::vector<NearestNeighborResult> KDTree::knn_search(
    const Point& query, size_t k) const {
    
    // Max-heap: top element is the farthest neighbor found so far
    std::priority_queue<NearestNeighborResult> heap;
    
    knn_recursive(root_.get(), query, k, heap);
    
    // Convert heap to sorted vector
    std::vector<NearestNeighborResult> results;
    results.reserve(heap.size());
    while (!heap.empty()) {
        auto item = heap.top();
        item.distance = std::sqrt(item.distance); // Convert from squared
        results.push_back(item);
        heap.pop();
    }
    std::reverse(results.begin(), results.end());
    return results;
}

void KDTree::knn_recursive(
    const Node* node,
    const Point& query,
    size_t k,
    std::priority_queue<NearestNeighborResult>& heap) const {
    
    if (!node) return;
    
    const Point& point = points_[node->point_index];
    double dist_sq = query.distance_sq(point);
    
    // Add to heap if we have room or this point is closer than the farthest
    if (heap.size() < k) {
        heap.push({node->point_index, dist_sq});
    } else if (dist_sq < heap.top().distance) {
        heap.pop();
        heap.push({node->point_index, dist_sq});
    }
    
    // Determine which subtree to search first
    double query_val = get_axis_value(query, node->split_axis);
    double split_val = get_axis_value(point, node->split_axis);
    double diff = query_val - split_val;
    
    const Node* near = diff < 0 ? node->left.get() : node->right.get();
    const Node* far = diff < 0 ? node->right.get() : node->left.get();
    
    // Search nearer subtree first
    knn_recursive(near, query, k, heap);
    
    // Check if we need to search the farther subtree
    // (if the splitting plane is closer than our farthest neighbor)
    if (heap.size() < k || diff * diff < heap.top().distance) {
        knn_recursive(far, query, k, heap);
    }
}

std::vector<NearestNeighborResult> KDTree::radius_search(
    const Point& query, double radius) const {
    
    std::vector<NearestNeighborResult> results;
    double radius_sq = radius * radius;
    
    radius_recursive(root_.get(), query, radius_sq, results);
    
    // Convert distances from squared
    for (auto& r : results) {
        r.distance = std::sqrt(r.distance);
    }
    
    // Sort by distance
    std::sort(results.begin(), results.end());
    return results;
}

void KDTree::radius_recursive(
    const Node* node,
    const Point& query,
    double radius_sq,
    std::vector<NearestNeighborResult>& results) const {
    
    if (!node) return;
    
    const Point& point = points_[node->point_index];
    double dist_sq = query.distance_sq(point);
    
    if (dist_sq <= radius_sq) {
        results.push_back({node->point_index, dist_sq});
    }
    
    double query_val = get_axis_value(query, node->split_axis);
    double split_val = get_axis_value(point, node->split_axis);
    double diff = query_val - split_val;
    
    const Node* near = diff < 0 ? node->left.get() : node->right.get();
    const Node* far = diff < 0 ? node->right.get() : node->left.get();
    
    radius_recursive(near, query, radius_sq, results);
    
    if (diff * diff <= radius_sq) {
        radius_recursive(far, query, radius_sq, results);
    }
}

NearestNeighborResult KDTree::nearest(const Point& query) const {
    auto results = knn_search(query, 1);
    if (results.empty()) {
        return {0, std::numeric_limits<double>::max()};
    }
    return results[0];
}

double KDTree::get_axis_value(const Point& p, int axis) const {
    switch (axis) {
        case 0: return p.x;
        case 1: return p.y;
        case 2: return p.z;
        default: return p.x;
    }
}

} // namespace pcl
