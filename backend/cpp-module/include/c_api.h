/**
 * @file c_api.h
 * @brief C-style API for cross-language interoperability.
 * 
 * This header exposes the C++ point cloud library via a C ABI,
 * enabling integration with .NET (P/Invoke), Python (ctypes),
 * and other languages that support C FFI.
 * 
 * All functions use opaque handles and C-compatible types.
 * Memory management follows create/destroy patterns.
 */
#pragma once

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef _WIN32
    #ifdef POINTCLOUD_EXPORTS
        #define PCL_API __declspec(dllexport)
    #else
        #define PCL_API __declspec(dllimport)
    #endif
#else
    #define PCL_API __attribute__((visibility("default")))
#endif

// --- Opaque handles ---
typedef void* PCL_PointCloud;
typedef void* PCL_KDTree;

// --- Error codes ---
typedef enum {
    PCL_OK = 0,
    PCL_ERROR_NULL_POINTER = -1,
    PCL_ERROR_INVALID_ARGUMENT = -2,
    PCL_ERROR_FILE_NOT_FOUND = -3,
    PCL_ERROR_IO = -4,
    PCL_ERROR_OUT_OF_MEMORY = -5,
    PCL_ERROR_UNKNOWN = -99
} PCL_ErrorCode;

// --- Point structure (C-compatible) ---
typedef struct {
    double x, y, z;
    uint8_t r, g, b, a;
    float intensity;
    uint8_t classification;
    float nx, ny, nz;
} PCL_Point;

// --- Bounding box ---
typedef struct {
    double min_x, min_y, min_z;
    double max_x, max_y, max_z;
} PCL_BoundingBox;

// --- Benchmark result ---
typedef struct {
    char operation[128];
    size_t point_count;
    double time_ms;
    double memory_mb;
} PCL_BenchmarkResult;

// --- Point Cloud lifecycle ---

PCL_API PCL_PointCloud pcl_create();
PCL_API void pcl_destroy(PCL_PointCloud cloud);
PCL_API PCL_ErrorCode pcl_load_file(PCL_PointCloud cloud, const char* filepath);
PCL_API PCL_ErrorCode pcl_save_ply(PCL_PointCloud cloud, const char* filepath);
PCL_API PCL_ErrorCode pcl_save_xyz(PCL_PointCloud cloud, const char* filepath);

// --- Point access ---

PCL_API size_t pcl_get_point_count(PCL_PointCloud cloud);
PCL_API PCL_ErrorCode pcl_get_point(PCL_PointCloud cloud, size_t index, PCL_Point* point);
PCL_API PCL_ErrorCode pcl_add_point(PCL_PointCloud cloud, const PCL_Point* point);
PCL_API PCL_ErrorCode pcl_get_bounds(PCL_PointCloud cloud, PCL_BoundingBox* bounds);

// --- Bulk data access (for efficient transfer to .NET) ---

PCL_API PCL_ErrorCode pcl_get_positions(PCL_PointCloud cloud, double* buffer, size_t max_points);
PCL_API PCL_ErrorCode pcl_get_colors(PCL_PointCloud cloud, uint8_t* buffer, size_t max_points);

// --- Filters ---

PCL_API PCL_PointCloud pcl_filter_sor(PCL_PointCloud cloud, int mean_k, double std_mul);
PCL_API PCL_PointCloud pcl_filter_voxel_grid(PCL_PointCloud cloud,
    double voxel_x, double voxel_y, double voxel_z);
PCL_API PCL_PointCloud pcl_filter_pass_through(PCL_PointCloud cloud,
    double min_x, double max_x,
    double min_y, double max_y,
    double min_z, double max_z, int keep_inside);
PCL_API PCL_PointCloud pcl_filter_moving_average(PCL_PointCloud cloud,
    int window_size, int preserve_edges, double edge_threshold);
PCL_API PCL_PointCloud pcl_filter_gaussian(PCL_PointCloud cloud,
    double sigma, int neighbor_count);

// --- Ground plane ---
PCL_API PCL_ErrorCode pcl_detect_ground(PCL_PointCloud cloud,
    double distance_threshold, int max_iterations,
    PCL_PointCloud* ground, PCL_PointCloud* non_ground,
    double* plane_coefficients /* a,b,c,d */);

// --- Normal estimation ---
PCL_API PCL_ErrorCode pcl_estimate_normals(PCL_PointCloud cloud, int k_neighbors);

// --- Color mapping ---
PCL_API PCL_ErrorCode pcl_color_by_elevation(PCL_PointCloud cloud);
PCL_API PCL_ErrorCode pcl_color_by_intensity(PCL_PointCloud cloud);
PCL_API PCL_ErrorCode pcl_color_by_classification(PCL_PointCloud cloud);

// --- Decimation ---
PCL_API PCL_PointCloud pcl_decimate(PCL_PointCloud cloud, size_t factor);

// --- Benchmarking ---
PCL_API PCL_ErrorCode pcl_benchmark_filters(PCL_PointCloud cloud, 
    PCL_BenchmarkResult* results, size_t* result_count, size_t max_results);
PCL_API const char* pcl_benchmark_json(PCL_PointCloud cloud);

// --- Version info ---
PCL_API const char* pcl_version();
PCL_API const char* pcl_last_error();

#ifdef __cplusplus
}
#endif
