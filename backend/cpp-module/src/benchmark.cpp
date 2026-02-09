/**
 * @file benchmark.cpp
 * @brief Performance benchmarking utilities.
 */
#include "benchmark.h"
#include <sstream>
#include <iomanip>

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#else
#include <fstream>
#include <unistd.h>
#endif

namespace pcl {

double Benchmark::run(const std::string& name, size_t point_count,
                       const std::function<void()>& func) {
    double mem_before = get_memory_usage_mb();
    
    auto start = std::chrono::high_resolution_clock::now();
    func();
    auto end = std::chrono::high_resolution_clock::now();
    
    double mem_after = get_memory_usage_mb();
    
    double ms = std::chrono::duration<double, std::milli>(end - start).count();
    
    BenchmarkResult result;
    result.operation = name;
    result.point_count = point_count;
    result.time_ms = ms;
    result.memory_mb = mem_after - mem_before;
    results_.push_back(result);
    
    return ms;
}

BenchmarkResult Benchmark::run_iterations(
    const std::string& name, size_t point_count,
    const std::function<void()>& func, int iterations) {
    
    double total_ms = 0;
    double min_ms = std::numeric_limits<double>::max();
    double max_ms = 0;
    
    for (int i = 0; i < iterations; ++i) {
        auto start = std::chrono::high_resolution_clock::now();
        func();
        auto end = std::chrono::high_resolution_clock::now();
        double ms = std::chrono::duration<double, std::milli>(end - start).count();
        total_ms += ms;
        min_ms = std::min(min_ms, ms);
        max_ms = std::max(max_ms, ms);
    }
    
    BenchmarkResult result;
    result.operation = name;
    result.point_count = point_count;
    result.time_ms = total_ms / iterations;
    result.memory_mb = get_memory_usage_mb();
    result.details = "min=" + std::to_string(min_ms) + "ms, max=" + 
                     std::to_string(max_ms) + "ms, iterations=" + 
                     std::to_string(iterations);
    results_.push_back(result);
    
    return result;
}

std::string Benchmark::to_json() const {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(3);
    ss << "{\n  \"benchmarks\": [\n";
    
    for (size_t i = 0; i < results_.size(); ++i) {
        const auto& r = results_[i];
        ss << "    {\n";
        ss << "      \"operation\": \"" << r.operation << "\",\n";
        ss << "      \"point_count\": " << r.point_count << ",\n";
        ss << "      \"time_ms\": " << r.time_ms << ",\n";
        ss << "      \"memory_mb\": " << r.memory_mb << ",\n";
        ss << "      \"details\": \"" << r.details << "\"\n";
        ss << "    }";
        if (i < results_.size() - 1) ss << ",";
        ss << "\n";
    }
    
    ss << "  ]\n}";
    return ss.str();
}

std::string Benchmark::to_csv() const {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(3);
    ss << "operation,point_count,time_ms,memory_mb,details\n";
    
    for (const auto& r : results_) {
        ss << r.operation << "," << r.point_count << ","
           << r.time_ms << "," << r.memory_mb << ","
           << "\"" << r.details << "\"\n";
    }
    
    return ss.str();
}

double Benchmark::get_memory_usage_mb() {
    #ifdef _WIN32
    PROCESS_MEMORY_COUNTERS_EX pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), 
            reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc), sizeof(pmc))) {
        return static_cast<double>(pmc.WorkingSetSize) / (1024.0 * 1024.0);
    }
    return 0.0;
    #else
    std::ifstream status("/proc/self/status");
    std::string line;
    while (std::getline(status, line)) {
        if (line.substr(0, 6) == "VmRSS:") {
            std::istringstream iss(line.substr(6));
            double kb;
            iss >> kb;
            return kb / 1024.0;
        }
    }
    return 0.0;
    #endif
}

} // namespace pcl
