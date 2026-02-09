/**
 * @file point_cloud.cpp
 * @brief Core PointCloud implementation.
 */
#include "point_cloud.h"
#include <algorithm>
#include <numeric>
#include <random>
#include <cmath>

#ifdef USE_OPENMP
#include <omp.h>
#endif

namespace pcl {

PointCloud::PointCloud(size_t reserve_count) {
    points_.reserve(reserve_count);
}

void PointCloud::add_point(const Point& point) {
    points_.push_back(point);
}

void PointCloud::add_points(const std::vector<Point>& points) {
    points_.insert(points_.end(), points.begin(), points.end());
}

void PointCloud::reserve(size_t count) {
    points_.reserve(count);
}

void PointCloud::clear() {
    points_.clear();
}

const Point& PointCloud::at(size_t index) const {
    return points_.at(index);
}

Point& PointCloud::at(size_t index) {
    return points_.at(index);
}

BoundingBox PointCloud::compute_bounds() const {
    BoundingBox bounds;
    
    #ifdef USE_OPENMP
    #pragma omp parallel
    {
        BoundingBox local_bounds;
        #pragma omp for nowait
        for (size_t i = 0; i < points_.size(); ++i) {
            local_bounds.expand(points_[i]);
        }
        #pragma omp critical
        {
            bounds.min_x = std::min(bounds.min_x, local_bounds.min_x);
            bounds.min_y = std::min(bounds.min_y, local_bounds.min_y);
            bounds.min_z = std::min(bounds.min_z, local_bounds.min_z);
            bounds.max_x = std::max(bounds.max_x, local_bounds.max_x);
            bounds.max_y = std::max(bounds.max_y, local_bounds.max_y);
            bounds.max_z = std::max(bounds.max_z, local_bounds.max_z);
        }
    }
    #else
    for (const auto& p : points_) {
        bounds.expand(p);
    }
    #endif
    
    return bounds;
}

double PointCloud::compute_density() const {
    if (points_.empty()) return 0.0;
    auto bounds = compute_bounds();
    double vol = bounds.volume();
    if (vol <= 0.0) return 0.0;
    return static_cast<double>(points_.size()) / vol;
}

DatasetMetadata PointCloud::get_metadata() const {
    DatasetMetadata meta = metadata_;
    meta.point_count = points_.size();
    meta.bounds = compute_bounds();
    meta.density = compute_density();
    
    // Detect available attributes from first point
    if (!points_.empty()) {
        const auto& p = points_[0];
        meta.has_color = (p.r != 255 || p.g != 255 || p.b != 255);
        meta.has_normals = (p.nx != 0 || p.ny != 0 || p.nz != 0);
        meta.has_intensity = (p.intensity != 0);
        meta.has_classification = (p.classification != 0);
    }
    return meta;
}

void PointCloud::translate(double dx, double dy, double dz) {
    #ifdef USE_OPENMP
    #pragma omp parallel for
    #endif
    for (size_t i = 0; i < points_.size(); ++i) {
        points_[i].x += dx;
        points_[i].y += dy;
        points_[i].z += dz;
    }
}

void PointCloud::scale(double sx, double sy, double sz) {
    #ifdef USE_OPENMP
    #pragma omp parallel for
    #endif
    for (size_t i = 0; i < points_.size(); ++i) {
        points_[i].x *= sx;
        points_[i].y *= sy;
        points_[i].z *= sz;
    }
}

void PointCloud::center_at_origin() {
    auto bounds = compute_bounds();
    double cx = (bounds.min_x + bounds.max_x) / 2.0;
    double cy = (bounds.min_y + bounds.max_y) / 2.0;
    double cz = (bounds.min_z + bounds.max_z) / 2.0;
    translate(-cx, -cy, -cz);
}

// HSV to RGB helper for colormaps
static void hsv_to_rgb(float h, float s, float v, uint8_t& r, uint8_t& g, uint8_t& b) {
    float c = v * s;
    float x = c * (1.0f - std::fabs(std::fmod(h / 60.0f, 2.0f) - 1.0f));
    float m = v - c;
    float rf, gf, bf;
    
    if (h < 60)       { rf = c; gf = x; bf = 0; }
    else if (h < 120) { rf = x; gf = c; bf = 0; }
    else if (h < 180) { rf = 0; gf = c; bf = x; }
    else if (h < 240) { rf = 0; gf = x; bf = c; }
    else if (h < 300) { rf = x; gf = 0; bf = c; }
    else               { rf = c; gf = 0; bf = x; }
    
    r = static_cast<uint8_t>((rf + m) * 255);
    g = static_cast<uint8_t>((gf + m) * 255);
    b = static_cast<uint8_t>((bf + m) * 255);
}

void PointCloud::color_by_elevation() {
    if (points_.empty()) return;
    auto bounds = compute_bounds();
    double range = bounds.max_z - bounds.min_z;
    if (range <= 0.0) range = 1.0;
    
    #ifdef USE_OPENMP
    #pragma omp parallel for
    #endif
    for (size_t i = 0; i < points_.size(); ++i) {
        float t = static_cast<float>((points_[i].z - bounds.min_z) / range);
        // Blue (low) -> Green (mid) -> Red (high) colormap
        float hue = (1.0f - t) * 240.0f; // 240=blue, 120=green, 0=red
        hsv_to_rgb(hue, 1.0f, 1.0f, points_[i].r, points_[i].g, points_[i].b);
    }
}

void PointCloud::color_by_intensity() {
    if (points_.empty()) return;
    
    // Find intensity range
    float min_i = points_[0].intensity;
    float max_i = points_[0].intensity;
    for (const auto& p : points_) {
        min_i = std::min(min_i, p.intensity);
        max_i = std::max(max_i, p.intensity);
    }
    float range = max_i - min_i;
    if (range <= 0.0f) range = 1.0f;
    
    #ifdef USE_OPENMP
    #pragma omp parallel for
    #endif
    for (size_t i = 0; i < points_.size(); ++i) {
        float t = (points_[i].intensity - min_i) / range;
        // Viridis-like colormap
        float hue = (1.0f - t) * 270.0f;
        hsv_to_rgb(hue, 0.8f, 0.3f + t * 0.7f, 
                   points_[i].r, points_[i].g, points_[i].b);
    }
}

void PointCloud::color_by_classification() {
    // LAS classification colors
    static const uint8_t class_colors[][3] = {
        {128, 128, 128},  // 0: Never classified
        {128, 128, 128},  // 1: Unclassified
        {139, 90,  43},   // 2: Ground
        {0,   128, 0},    // 3: Low vegetation
        {0,   200, 0},    // 4: Medium vegetation
        {0,   255, 0},    // 5: High vegetation
        {255, 0,   0},    // 6: Building
        {255, 128, 0},    // 7: Low point (noise)
        {192, 192, 192},  // 8: Reserved
        {0,   0,   255},  // 9: Water
    };
    
    #ifdef USE_OPENMP
    #pragma omp parallel for
    #endif
    for (size_t i = 0; i < points_.size(); ++i) {
        int cls = std::min(static_cast<int>(points_[i].classification), 9);
        points_[i].r = class_colors[cls][0];
        points_[i].g = class_colors[cls][1];
        points_[i].b = class_colors[cls][2];
    }
}

PointCloud PointCloud::decimate(size_t factor) const {
    if (factor == 0) factor = 1;
    PointCloud result(points_.size() / factor + 1);
    for (size_t i = 0; i < points_.size(); i += factor) {
        result.add_point(points_[i]);
    }
    return result;
}

PointCloud PointCloud::random_sample(size_t count) const {
    if (count >= points_.size()) return *this;
    
    std::vector<size_t> indices(points_.size());
    std::iota(indices.begin(), indices.end(), 0);
    
    std::mt19937 rng(42); // Fixed seed for reproducibility
    std::shuffle(indices.begin(), indices.end(), rng);
    
    PointCloud result(count);
    for (size_t i = 0; i < count; ++i) {
        result.add_point(points_[indices[i]]);
    }
    return result;
}

void PointCloud::merge(const PointCloud& other) {
    points_.insert(points_.end(), other.points().begin(), other.points().end());
}

void PointCloud::set_progress_callback(ProgressCallback callback) {
    progress_callback_ = std::move(callback);
}

} // namespace pcl
