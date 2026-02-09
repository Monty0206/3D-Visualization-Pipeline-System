/**
 * @file xyz_reader.cpp
 * @brief XYZ file format reader.
 * Supports: x y z | x y z r g b | x y z r g b intensity
 */
#include "io.h"
#include <sstream>
#include <algorithm>

namespace pcl { namespace io {

PointCloud read_xyz(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open XYZ file: " + filepath);
    }

    PointCloud cloud;
    std::string line;
    
    // Detect format from first data line
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#' || line[0] == '/') continue;
        break;
    }
    
    // Count fields in first line
    std::istringstream first_iss(line);
    std::vector<double> first_values;
    double val;
    while (first_iss >> val) first_values.push_back(val);
    int fields = static_cast<int>(first_values.size());
    
    // Reset to beginning
    file.clear();
    file.seekg(0);
    
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#' || line[0] == '/') continue;
        
        std::istringstream iss(line);
        Point p;
        
        if (!(iss >> p.x >> p.y >> p.z)) continue;
        
        if (fields >= 6) {
            double r, g, b;
            if (iss >> r >> g >> b) {
                p.r = static_cast<uint8_t>(std::clamp(r, 0.0, 255.0));
                p.g = static_cast<uint8_t>(std::clamp(g, 0.0, 255.0));
                p.b = static_cast<uint8_t>(std::clamp(b, 0.0, 255.0));
            }
        }
        
        if (fields >= 7) {
            double intensity;
            if (iss >> intensity) {
                p.intensity = static_cast<float>(intensity);
            }
        }
        
        cloud.add_point(p);
    }
    
    DatasetMetadata meta;
    meta.name = filepath;
    meta.format = "XYZ";
    meta.has_color = (fields >= 6);
    meta.has_intensity = (fields >= 7);
    cloud.set_metadata(meta);
    
    return cloud;
}

}} // namespace pcl::io
