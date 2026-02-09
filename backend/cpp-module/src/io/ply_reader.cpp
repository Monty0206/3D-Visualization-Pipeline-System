/**
 * @file ply_reader.cpp
 * @brief PLY file format reader (ASCII and binary).
 */
#include "io.h"
#include <sstream>
#include <iostream>
#include <algorithm>

namespace pcl { namespace io {

PointCloud read_ply(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open PLY file: " + filepath);
    }

    PointCloud cloud;
    std::string line;
    size_t vertex_count = 0;
    bool header_done = false;
    
    // Property indices
    struct PropMap {
        int x = -1, y = -1, z = -1;
        int r = -1, g = -1, b = -1;
        int nx = -1, ny = -1, nz = -1;
        int intensity = -1;
        int classification = -1;
    } props;
    int prop_index = 0;

    // Parse header
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string token;
        iss >> token;

        if (token == "element") {
            std::string elem_type;
            iss >> elem_type >> vertex_count;
        } else if (token == "property") {
            std::string dtype, name;
            iss >> dtype >> name;
            
            if (name == "x") props.x = prop_index;
            else if (name == "y") props.y = prop_index;
            else if (name == "z") props.z = prop_index;
            else if (name == "red" || name == "r") props.r = prop_index;
            else if (name == "green" || name == "g") props.g = prop_index;
            else if (name == "blue" || name == "b") props.b = prop_index;
            else if (name == "nx") props.nx = prop_index;
            else if (name == "ny") props.ny = prop_index;
            else if (name == "nz") props.nz = prop_index;
            else if (name == "intensity" || name == "scalar_intensity") 
                props.intensity = prop_index;
            else if (name == "classification" || name == "label")
                props.classification = prop_index;
            
            prop_index++;
        } else if (token == "end_header") {
            header_done = true;
            break;
        }
    }

    if (!header_done) {
        throw std::runtime_error("Invalid PLY header in: " + filepath);
    }

    cloud.reserve(vertex_count);

    // Parse vertices
    for (size_t i = 0; i < vertex_count && std::getline(file, line); ++i) {
        std::istringstream iss(line);
        std::vector<double> values;
        double val;
        while (iss >> val) {
            values.push_back(val);
        }

        Point p;
        int max_idx = static_cast<int>(values.size()) - 1;
        
        if (props.x >= 0 && props.x <= max_idx) p.x = values[props.x];
        if (props.y >= 0 && props.y <= max_idx) p.y = values[props.y];
        if (props.z >= 0 && props.z <= max_idx) p.z = values[props.z];
        if (props.r >= 0 && props.r <= max_idx) 
            p.r = static_cast<uint8_t>(std::clamp(values[props.r], 0.0, 255.0));
        if (props.g >= 0 && props.g <= max_idx)
            p.g = static_cast<uint8_t>(std::clamp(values[props.g], 0.0, 255.0));
        if (props.b >= 0 && props.b <= max_idx)
            p.b = static_cast<uint8_t>(std::clamp(values[props.b], 0.0, 255.0));
        if (props.nx >= 0 && props.nx <= max_idx)
            p.nx = static_cast<float>(values[props.nx]);
        if (props.ny >= 0 && props.ny <= max_idx)
            p.ny = static_cast<float>(values[props.ny]);
        if (props.nz >= 0 && props.nz <= max_idx)
            p.nz = static_cast<float>(values[props.nz]);
        if (props.intensity >= 0 && props.intensity <= max_idx)
            p.intensity = static_cast<float>(values[props.intensity]);
        if (props.classification >= 0 && props.classification <= max_idx)
            p.classification = static_cast<uint8_t>(values[props.classification]);

        cloud.add_point(p);
    }

    DatasetMetadata meta;
    meta.name = filepath;
    meta.format = "PLY";
    meta.has_color = (props.r >= 0);
    meta.has_normals = (props.nx >= 0);
    meta.has_intensity = (props.intensity >= 0);
    meta.has_classification = (props.classification >= 0);
    cloud.set_metadata(meta);

    return cloud;
}

}} // namespace pcl::io
