'use client';

import { useState } from 'react';
import { usePointCloudStore } from '@/store/pointCloudStore';
import {
  BarChart,
  Bar,
  XAxis,
  YAxis,
  Tooltip,
  Legend,
  ResponsiveContainer,
  CartesianGrid,
} from 'recharts';

export function BenchmarkPanel() {
  const { currentDataset, benchmarkResults, runBenchmark } = usePointCloudStore();
  const [running, setRunning] = useState(false);
  const [selectedFilters, setSelectedFilters] = useState<string[]>(['voxelGrid', 'sor']);

  const availableFilters = [
    { key: 'voxelGrid', label: 'Voxel Grid' },
    { key: 'sor', label: 'Statistical Outlier Removal' },
  ];

  const handleRun = async () => {
    if (!currentDataset) return;
    setRunning(true);
    try {
      await runBenchmark(currentDataset.id, selectedFilters);
    } finally {
      setRunning(false);
    }
  };

  const toggleFilter = (key: string) => {
    setSelectedFilters((prev) =>
      prev.includes(key) ? prev.filter((f) => f !== key) : [...prev, key]
    );
  };

  // Transform benchmark results for chart
  const chartData = benchmarkResults.map((r) => ({
    name: r.filterType,
    'C++ (ms)': r.cppTimeMs,
    'C# (ms)': r.csharpTimeMs,
    speedup: r.speedupFactor?.toFixed(1),
  }));

  const memoryData = benchmarkResults.map((r) => ({
    name: r.filterType,
    'C++ (MB)': (r.cppMemoryBytes / 1048576).toFixed(1),
    'C# (MB)': (r.csharpMemoryBytes / 1048576).toFixed(1),
  }));

  return (
    <div className="p-4 space-y-5 overflow-y-auto h-full">
      <div>
        <h3 className="text-sm font-semibold text-[var(--text-primary)]">Performance Benchmarks</h3>
        <p className="text-[10px] text-[var(--text-secondary)] mt-0.5">
          Compare C++ native vs C# managed execution
        </p>
      </div>

      {!currentDataset && (
        <div className="p-3 bg-yellow-500/10 border border-yellow-500/20 rounded-lg">
          <p className="text-xs text-yellow-400">Select a dataset to run benchmarks.</p>
        </div>
      )}

      {/* Filter Selection */}
      <section>
        <h4 className="text-xs font-semibold uppercase tracking-wider text-[var(--text-secondary)] mb-2">
          Filters to Benchmark
        </h4>
        <div className="space-y-1.5">
          {availableFilters.map((f) => (
            <label key={f.key} className="flex items-center gap-2 cursor-pointer">
              <input
                type="checkbox"
                checked={selectedFilters.includes(f.key)}
                onChange={() => toggleFilter(f.key)}
                className="rounded border-[var(--border)] bg-[var(--bg-tertiary)] text-blue-500 focus:ring-blue-500"
              />
              <span className="text-xs">{f.label}</span>
            </label>
          ))}
        </div>
      </section>

      {/* Run Button */}
      <button
        onClick={handleRun}
        disabled={!currentDataset || running || selectedFilters.length === 0}
        className="w-full py-2.5 bg-emerald-600 hover:bg-emerald-700 disabled:bg-gray-600 disabled:cursor-not-allowed text-white text-sm font-medium rounded-lg transition-colors flex items-center justify-center gap-2"
      >
        {running ? (
          <>
            <div className="w-4 h-4 border-2 border-white border-t-transparent rounded-full animate-spin" />
            Running Benchmarks...
          </>
        ) : (
          <>
            <svg width="14" height="14" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2">
              <path d="M13 2L3 14h9l-1 8 10-12h-9l1-8z" />
            </svg>
            Run Benchmark
          </>
        )}
      </button>

      {/* Results */}
      {benchmarkResults.length > 0 && (
        <>
          {/* Execution Time Chart */}
          <section>
            <h4 className="text-xs font-semibold uppercase tracking-wider text-[var(--text-secondary)] mb-3">
              Execution Time
            </h4>
            <div className="bg-[var(--bg-tertiary)] rounded-lg p-3" style={{ height: 200 }}>
              <ResponsiveContainer width="100%" height="100%">
                <BarChart data={chartData} barCategoryGap="20%">
                  <CartesianGrid strokeDasharray="3 3" stroke="rgba(255,255,255,0.1)" />
                  <XAxis dataKey="name" tick={{ fontSize: 10, fill: '#999' }} />
                  <YAxis tick={{ fontSize: 10, fill: '#999' }} />
                  <Tooltip
                    contentStyle={{
                      backgroundColor: '#1a1a2e',
                      border: '1px solid rgba(255,255,255,0.1)',
                      borderRadius: '8px',
                      fontSize: '12px',
                    }}
                  />
                  <Legend wrapperStyle={{ fontSize: '10px' }} />
                  <Bar dataKey="C++ (ms)" fill="#3b82f6" radius={[4, 4, 0, 0]} />
                  <Bar dataKey="C# (ms)" fill="#8b5cf6" radius={[4, 4, 0, 0]} />
                </BarChart>
              </ResponsiveContainer>
            </div>
          </section>

          {/* Memory Usage Chart */}
          <section>
            <h4 className="text-xs font-semibold uppercase tracking-wider text-[var(--text-secondary)] mb-3">
              Memory Usage
            </h4>
            <div className="bg-[var(--bg-tertiary)] rounded-lg p-3" style={{ height: 200 }}>
              <ResponsiveContainer width="100%" height="100%">
                <BarChart data={memoryData} barCategoryGap="20%">
                  <CartesianGrid strokeDasharray="3 3" stroke="rgba(255,255,255,0.1)" />
                  <XAxis dataKey="name" tick={{ fontSize: 10, fill: '#999' }} />
                  <YAxis tick={{ fontSize: 10, fill: '#999' }} />
                  <Tooltip
                    contentStyle={{
                      backgroundColor: '#1a1a2e',
                      border: '1px solid rgba(255,255,255,0.1)',
                      borderRadius: '8px',
                      fontSize: '12px',
                    }}
                  />
                  <Legend wrapperStyle={{ fontSize: '10px' }} />
                  <Bar dataKey="C++ (MB)" fill="#3b82f6" radius={[4, 4, 0, 0]} />
                  <Bar dataKey="C# (MB)" fill="#8b5cf6" radius={[4, 4, 0, 0]} />
                </BarChart>
              </ResponsiveContainer>
            </div>
          </section>

          {/* Speedup Table */}
          <section>
            <h4 className="text-xs font-semibold uppercase tracking-wider text-[var(--text-secondary)] mb-3">
              Speedup Summary
            </h4>
            <div className="space-y-2">
              {benchmarkResults.map((r) => (
                <div key={r.filterType} className="bg-[var(--bg-tertiary)] rounded-lg p-3">
                  <div className="flex items-center justify-between">
                    <span className="text-xs font-medium">{r.filterType}</span>
                    <span className="text-xs font-bold text-emerald-400">
                      {r.speedupFactor?.toFixed(1)}× faster
                    </span>
                  </div>
                  <div className="mt-2 grid grid-cols-2 gap-2 text-[10px] text-[var(--text-secondary)]">
                    <div>
                      <span>C++: </span>
                      <span className="text-blue-400">{r.cppTimeMs.toFixed(1)} ms</span>
                    </div>
                    <div>
                      <span>C#: </span>
                      <span className="text-purple-400">{r.csharpTimeMs.toFixed(1)} ms</span>
                    </div>
                    <div>
                      <span>Points: </span>
                      <span className="text-[var(--text-primary)]">{r.pointCount?.toLocaleString()}</span>
                    </div>
                    <div>
                      <span>Memory Δ: </span>
                      <span className="text-[var(--text-primary)]">
                        {((r.csharpMemoryBytes - r.cppMemoryBytes) / 1048576).toFixed(1)} MB
                      </span>
                    </div>
                  </div>
                </div>
              ))}
            </div>
          </section>
        </>
      )}
    </div>
  );
}
