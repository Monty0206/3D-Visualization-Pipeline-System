/**
 * @file c_api.cpp
 * @brief C-style API implementation for cross-language interop.
 * 
 * Wraps C++ classes in opaque handles with C-compatible functions.
 * Used by .NET P/Invoke in the ASP.NET Core backend.
 */
#include "c_api.h"
#include "point_cloud.h"
#include "kdtree.h"
#include "filters.h"
#include "io.h"
#include "normal_estimation.h"
#include "benchmark.h"

#include <string>
#include <cstring>

// Thread-local error message storage
static thread_local std::string g_last_error;
static thread_local std::string g_json_cache;

#define WRAP_EXCEPTION(expr) \
    try { expr; return PCL_OK; } \
    catch (const std::exception& e) { g_last_error = e.what(); return PCL_ERROR_UNKNOWN; } \
    catch (...) { g_last_error = "Unknown error"; return PCL_ERROR_UNKNOWN; }

// Cast helpers
static pcl::PointCloud* to_cloud(PCL_PointCloud handle) {
    return reinterpret_cast<pcl::PointCloud*>(handle);
}

static PCL_PointCloud from_cloud(pcl::PointCloud* cloud) {
    return reinterpret_cast<PCL_PointCloud>(cloud);
}

// --- Lifecycle ---

PCL_API PCL_PointCloud pcl_create() {
    return from_cloud(new pcl::PointCloud());
}

PCL_API void pcl_destroy(PCL_PointCloud cloud) {
    delete to_cloud(cloud);
}

PCL_API PCL_ErrorCode pcl_load_file(PCL_PointCloud cloud, const char* filepath) {
    if (!cloud || !filepath) return PCL_ERROR_NULL_POINTER;
    WRAP_EXCEPTION({
        auto loaded = pcl::io::read_auto(filepath);
        *to_cloud(cloud) = std::move(loaded);
    })
}

PCL_API PCL_ErrorCode pcl_save_ply(PCL_PointCloud cloud, const char* filepath) {
    if (!cloud || !filepath) return PCL_ERROR_NULL_POINTER;
    WRAP_EXCEPTION({
        if (!pcl::io::write_ply(*to_cloud(cloud), filepath))
            throw std::runtime_error("Failed to write PLY file");
    })
}

PCL_API PCL_ErrorCode pcl_save_xyz(PCL_PointCloud cloud, const char* filepath) {
    if (!cloud || !filepath) return PCL_ERROR_NULL_POINTER;
    WRAP_EXCEPTION({
        if (!pcl::io::write_xyz(*to_cloud(cloud), filepath))
            throw std::runtime_error("Failed to write XYZ file");
    })
}

// --- Point access ---

PCL_API size_t pcl_get_point_count(PCL_PointCloud cloud) {
    if (!cloud) return 0;
    return to_cloud(cloud)->size();
}

PCL_API PCL_ErrorCode pcl_get_point(PCL_PointCloud cloud, size_t index, PCL_Point* point) {
    if (!cloud || !point) return PCL_ERROR_NULL_POINTER;
    WRAP_EXCEPTION({
        const auto& p = to_cloud(cloud)->at(index);
        point->x = p.x; point->y = p.y; point->z = p.z;
        point->r = p.r; point->g = p.g; point->b = p.b; point->a = p.a;
        point->intensity = p.intensity;
        point->classification = p.classification;
        point->nx = p.nx; point->ny = p.ny; point->nz = p.nz;
    })
}

PCL_API PCL_ErrorCode pcl_add_point(PCL_PointCloud cloud, const PCL_Point* point) {
    if (!cloud || !point) return PCL_ERROR_NULL_POINTER;
    pcl::Point p;
    p.x = point->x; p.y = point->y; p.z = point->z;
    p.r = point->r; p.g = point->g; p.b = point->b; p.a = point->a;
    p.intensity = point->intensity;
    p.classification = point->classification;
    p.nx = point->nx; p.ny = point->ny; p.nz = point->nz;
    to_cloud(cloud)->add_point(p);
    return PCL_OK;
}

PCL_API PCL_ErrorCode pcl_get_bounds(PCL_PointCloud cloud, PCL_BoundingBox* bounds) {
    if (!cloud || !bounds) return PCL_ERROR_NULL_POINTER;
    auto b = to_cloud(cloud)->compute_bounds();
    bounds->min_x = b.min_x; bounds->min_y = b.min_y; bounds->min_z = b.min_z;
    bounds->max_x = b.max_x; bounds->max_y = b.max_y; bounds->max_z = b.max_z;
    return PCL_OK;
}

PCL_API PCL_ErrorCode pcl_get_positions(PCL_PointCloud cloud, double* buffer, size_t max_points) {
    if (!cloud || !buffer) return PCL_ERROR_NULL_POINTER;
    auto* c = to_cloud(cloud);
    size_t count = std::min(max_points, c->size());
    for (size_t i = 0; i < count; ++i) {
        buffer[i * 3 + 0] = c->points()[i].x;
        buffer[i * 3 + 1] = c->points()[i].y;
        buffer[i * 3 + 2] = c->points()[i].z;
    }
    return PCL_OK;
}

PCL_API PCL_ErrorCode pcl_get_colors(PCL_PointCloud cloud, uint8_t* buffer, size_t max_points) {
    if (!cloud || !buffer) return PCL_ERROR_NULL_POINTER;
    auto* c = to_cloud(cloud);
    size_t count = std::min(max_points, c->size());
    for (size_t i = 0; i < count; ++i) {
        buffer[i * 4 + 0] = c->points()[i].r;
        buffer[i * 4 + 1] = c->points()[i].g;
        buffer[i * 4 + 2] = c->points()[i].b;
        buffer[i * 4 + 3] = c->points()[i].a;
    }
    return PCL_OK;
}

// --- Filters ---

PCL_API PCL_PointCloud pcl_filter_sor(PCL_PointCloud cloud, int mean_k, double std_mul) {
    if (!cloud) return nullptr;
    try {
        pcl::filters::SORConfig config;
        config.mean_k = mean_k;
        config.stddev_multiplier = std_mul;
        auto result = new pcl::PointCloud(
            pcl::filters::statistical_outlier_removal(*to_cloud(cloud), config));
        return from_cloud(result);
    } catch (...) {
        return nullptr;
    }
}

PCL_API PCL_PointCloud pcl_filter_voxel_grid(PCL_PointCloud cloud,
    double voxel_x, double voxel_y, double voxel_z) {
    if (!cloud) return nullptr;
    try {
        pcl::filters::VoxelGridConfig config;
        config.voxel_size_x = voxel_x;
        config.voxel_size_y = voxel_y;
        config.voxel_size_z = voxel_z;
        auto result = new pcl::PointCloud(
            pcl::filters::voxel_grid_downsample(*to_cloud(cloud), config));
        return from_cloud(result);
    } catch (...) {
        return nullptr;
    }
}

PCL_API PCL_PointCloud pcl_filter_pass_through(PCL_PointCloud cloud,
    double min_x, double max_x,
    double min_y, double max_y,
    double min_z, double max_z, int keep_inside) {
    if (!cloud) return nullptr;
    try {
        pcl::filters::PassThroughConfig config;
        config.min_x = min_x; config.max_x = max_x;
        config.min_y = min_y; config.max_y = max_y;
        config.min_z = min_z; config.max_z = max_z;
        config.keep_inside = (keep_inside != 0);
        auto result = new pcl::PointCloud(
            pcl::filters::pass_through_filter(*to_cloud(cloud), config));
        return from_cloud(result);
    } catch (...) {
        return nullptr;
    }
}

PCL_API PCL_PointCloud pcl_filter_moving_average(PCL_PointCloud cloud,
    int window_size, int preserve_edges, double edge_threshold) {
    if (!cloud) return nullptr;
    try {
        pcl::filters::MovingAverageConfig config;
        config.window_size = window_size;
        config.preserve_edges = (preserve_edges != 0);
        config.edge_threshold = edge_threshold;
        auto result = new pcl::PointCloud(
            pcl::filters::moving_average_filter(*to_cloud(cloud), config));
        return from_cloud(result);
    } catch (...) {
        return nullptr;
    }
}

PCL_API PCL_PointCloud pcl_filter_gaussian(PCL_PointCloud cloud,
    double sigma, int neighbor_count) {
    if (!cloud) return nullptr;
    try {
        pcl::filters::GaussianConfig config;
        config.sigma = sigma;
        config.neighbor_count = neighbor_count;
        auto result = new pcl::PointCloud(
            pcl::filters::gaussian_filter(*to_cloud(cloud), config));
        return from_cloud(result);
    } catch (...) {
        return nullptr;
    }
}

// --- Ground plane ---

PCL_API PCL_ErrorCode pcl_detect_ground(PCL_PointCloud cloud,
    double distance_threshold, int max_iterations,
    PCL_PointCloud* ground, PCL_PointCloud* non_ground,
    double* plane_coefficients) {
    if (!cloud || !ground || !non_ground || !plane_coefficients)
        return PCL_ERROR_NULL_POINTER;
    
    WRAP_EXCEPTION({
        pcl::filters::GroundPlaneConfig config;
        config.distance_threshold = distance_threshold;
        config.max_iterations = max_iterations;
        
        auto result = pcl::filters::detect_ground_plane(*to_cloud(cloud), config);
        
        *ground = from_cloud(new pcl::PointCloud(std::move(result.ground_points)));
        *non_ground = from_cloud(new pcl::PointCloud(std::move(result.non_ground_points)));
        plane_coefficients[0] = result.plane_a;
        plane_coefficients[1] = result.plane_b;
        plane_coefficients[2] = result.plane_c;
        plane_coefficients[3] = result.plane_d;
    })
}

// --- Normal estimation ---

PCL_API PCL_ErrorCode pcl_estimate_normals(PCL_PointCloud cloud, int k_neighbors) {
    if (!cloud) return PCL_ERROR_NULL_POINTER;
    WRAP_EXCEPTION({
        pcl::NormalEstimationConfig config;
        config.k_neighbors = k_neighbors;
        pcl::estimate_normals(*to_cloud(cloud), config);
    })
}

// --- Color mapping ---

PCL_API PCL_ErrorCode pcl_color_by_elevation(PCL_PointCloud cloud) {
    if (!cloud) return PCL_ERROR_NULL_POINTER;
    to_cloud(cloud)->color_by_elevation();
    return PCL_OK;
}

PCL_API PCL_ErrorCode pcl_color_by_intensity(PCL_PointCloud cloud) {
    if (!cloud) return PCL_ERROR_NULL_POINTER;
    to_cloud(cloud)->color_by_intensity();
    return PCL_OK;
}

PCL_API PCL_ErrorCode pcl_color_by_classification(PCL_PointCloud cloud) {
    if (!cloud) return PCL_ERROR_NULL_POINTER;
    to_cloud(cloud)->color_by_classification();
    return PCL_OK;
}

// --- Decimation ---

PCL_API PCL_PointCloud pcl_decimate(PCL_PointCloud cloud, size_t factor) {
    if (!cloud) return nullptr;
    try {
        auto result = new pcl::PointCloud(to_cloud(cloud)->decimate(factor));
        return from_cloud(result);
    } catch (...) {
        return nullptr;
    }
}

// --- Benchmarking ---

PCL_API PCL_ErrorCode pcl_benchmark_filters(PCL_PointCloud cloud,
    PCL_BenchmarkResult* results, size_t* result_count, size_t max_results) {
    if (!cloud || !results || !result_count) return PCL_ERROR_NULL_POINTER;
    
    WRAP_EXCEPTION({
        pcl::Benchmark bench;
        auto* c = to_cloud(cloud);
        size_t n = c->size();
        size_t idx = 0;
        
        // Benchmark SOR
        if (idx < max_results) {
            double t = bench.run("statistical_outlier_removal", n, [c](){
                pcl::filters::SORConfig cfg;
                cfg.mean_k = 20;
                pcl::filters::statistical_outlier_removal(*c, cfg);
            });
            std::strncpy(results[idx].operation, "statistical_outlier_removal", 127);
            results[idx].point_count = n;
            results[idx].time_ms = t;
            results[idx].memory_mb = pcl::Benchmark::get_memory_usage_mb();
            idx++;
        }
        
        // Benchmark Voxel Grid
        if (idx < max_results) {
            double t = bench.run("voxel_grid_downsample", n, [c](){
                pcl::filters::voxel_grid_downsample(*c);
            });
            std::strncpy(results[idx].operation, "voxel_grid_downsample", 127);
            results[idx].point_count = n;
            results[idx].time_ms = t;
            results[idx].memory_mb = pcl::Benchmark::get_memory_usage_mb();
            idx++;
        }
        
        // Benchmark Gaussian
        if (idx < max_results) {
            double t = bench.run("gaussian_filter", n, [c](){
                pcl::filters::GaussianConfig cfg;
                cfg.neighbor_count = 10;
                pcl::filters::gaussian_filter(*c, cfg);
            });
            std::strncpy(results[idx].operation, "gaussian_filter", 127);
            results[idx].point_count = n;
            results[idx].time_ms = t;
            results[idx].memory_mb = pcl::Benchmark::get_memory_usage_mb();
            idx++;
        }
        
        *result_count = idx;
    })
}

PCL_API const char* pcl_benchmark_json(PCL_PointCloud cloud) {
    if (!cloud) return "{}";
    try {
        pcl::Benchmark bench;
        auto* c = to_cloud(cloud);
        size_t n = c->size();
        
        bench.run("statistical_outlier_removal", n, [c](){
            pcl::filters::SORConfig cfg; cfg.mean_k = 20;
            pcl::filters::statistical_outlier_removal(*c, cfg);
        });
        bench.run("voxel_grid_downsample", n, [c](){
            pcl::filters::voxel_grid_downsample(*c);
        });
        bench.run("gaussian_filter", n, [c](){
            pcl::filters::GaussianConfig cfg; cfg.neighbor_count = 10;
            pcl::filters::gaussian_filter(*c, cfg);
        });
        
        g_json_cache = bench.to_json();
        return g_json_cache.c_str();
    } catch (...) {
        return "{}";
    }
}

// --- Info ---

PCL_API const char* pcl_version() {
    return "1.0.0";
}

PCL_API const char* pcl_last_error() {
    return g_last_error.c_str();
}
