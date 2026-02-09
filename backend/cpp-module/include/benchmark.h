/**
 * @file benchmark.h
 * @brief Performance benchmarking utilities.
 */
#pragma once

#include <string>
#include <vector>
#include <chrono>
#include <functional>

namespace pcl {

/**
 * @brief Single benchmark result entry.
 */
struct BenchmarkResult {
    std::string operation;
    size_t point_count;
    double time_ms;
    double memory_mb;
    std::string details;
};

/**
 * @brief Benchmarking harness for point cloud operations.
 */
class Benchmark {
public:
    /**
     * @brief Time a function and record the result.
     * @param name Operation name
     * @param point_count Number of points involved
     * @param func Function to benchmark
     * @return Elapsed time in milliseconds
     */
    double run(const std::string& name, size_t point_count,
               const std::function<void()>& func);

    /**
     * @brief Run multiple iterations and compute statistics.
     */
    BenchmarkResult run_iterations(const std::string& name, size_t point_count,
                                    const std::function<void()>& func,
                                    int iterations = 5);

    /// Export results to JSON string
    [[nodiscard]] std::string to_json() const;

    /// Export results to CSV string
    [[nodiscard]] std::string to_csv() const;

    /// Get all results
    [[nodiscard]] const std::vector<BenchmarkResult>& results() const { return results_; }

    /// Clear stored results
    void clear() { results_.clear(); }

    /// Get current memory usage in MB
    static double get_memory_usage_mb();

private:
    std::vector<BenchmarkResult> results_;
};

} // namespace pcl
