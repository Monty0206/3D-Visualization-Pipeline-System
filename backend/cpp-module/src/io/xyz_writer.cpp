/**
 * @file xyz_writer.cpp
 * @brief XYZ file format writer.
 */
#include "io.h"
#include <iomanip>

namespace pcl { namespace io {

bool write_xyz(const PointCloud& cloud, const std::string& filepath, bool include_color) {
    std::ofstream file(filepath);
    if (!file.is_open()) return false;

    file << "# XYZ Point Cloud - " << cloud.size() << " points\n";
    file << std::fixed << std::setprecision(6);

    for (const auto& p : cloud.points()) {
        file << p.x << " " << p.y << " " << p.z;
        if (include_color) {
            file << " " << static_cast<int>(p.r) 
                 << " " << static_cast<int>(p.g) 
                 << " " << static_cast<int>(p.b);
        }
        file << "\n";
    }

    return true;
}

PointCloud read_auto(const std::string& filepath) {
    // Detect format by extension
    std::string ext = filepath.substr(filepath.find_last_of('.') + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    if (ext == "ply") return read_ply(filepath);
    if (ext == "xyz" || ext == "txt" || ext == "csv") return read_xyz(filepath);
    
    throw std::runtime_error("Unsupported file format: " + ext);
}

// StreamingReader implementation
StreamingReader::StreamingReader(const std::string& filepath, size_t chunk_size)
    : filepath_(filepath), chunk_size_(chunk_size) {
    file_.open(filepath);
    if (!file_.is_open()) {
        throw std::runtime_error("Cannot open file: " + filepath);
    }
    
    std::string ext = filepath.substr(filepath.find_last_of('.') + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    format_ = ext;
}

bool StreamingReader::read_chunk(PointCloud& chunk) {
    if (done_ || !file_.is_open()) return false;
    
    chunk.clear();
    chunk.reserve(chunk_size_);
    
    // Skip PLY header on first read
    if (!header_parsed_ && format_ == "ply") {
        std::string line;
        while (std::getline(file_, line)) {
            if (line == "end_header") break;
        }
        header_parsed_ = true;
    }
    
    std::string line;
    size_t count = 0;
    
    while (count < chunk_size_ && std::getline(file_, line)) {
        if (line.empty() || line[0] == '#') continue;
        
        std::istringstream iss(line);
        Point p;
        if (iss >> p.x >> p.y >> p.z) {
            double r, g, b;
            if (iss >> r >> g >> b) {
                p.r = static_cast<uint8_t>(r);
                p.g = static_cast<uint8_t>(g);
                p.b = static_cast<uint8_t>(b);
            }
            chunk.add_point(p);
            count++;
            total_read_++;
        }
    }
    
    if (count == 0 || file_.eof()) {
        done_ = true;
    }
    
    return count > 0;
}

}} // namespace pcl::io
