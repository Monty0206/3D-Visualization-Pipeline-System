/**
 * @file pass_through.cpp
 * @brief Pass-Through filter (axis-aligned cropping).
 */
#include "filters.h"

#ifdef USE_OPENMP
#include <omp.h>
#endif

namespace pcl { namespace filters {

PointCloud pass_through_filter(
    const PointCloud& cloud,
    const PassThroughConfig& config) {
    
    PointCloud result;
    result.reserve(cloud.size());
    
    for (const auto& p : cloud.points()) {
        bool inside = true;
        
        if (config.min_x.has_value() && p.x < config.min_x.value()) inside = false;
        if (config.max_x.has_value() && p.x > config.max_x.value()) inside = false;
        if (config.min_y.has_value() && p.y < config.min_y.value()) inside = false;
        if (config.max_y.has_value() && p.y > config.max_y.value()) inside = false;
        if (config.min_z.has_value() && p.z < config.min_z.value()) inside = false;
        if (config.max_z.has_value() && p.z > config.max_z.value()) inside = false;
        
        // keep_inside=true: keep points inside bounds
        // keep_inside=false: keep points outside bounds
        if (inside == config.keep_inside) {
            result.add_point(p);
        }
    }
    
    return result;
}

}} // namespace pcl::filters
