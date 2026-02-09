'use client';

import { useState } from 'react';
import { usePointCloudStore } from '@/store/pointCloudStore';

const FILTER_CONFIGS = {
  sor: {
    label: 'Statistical Outlier Removal',
    description: 'Remove noise by analyzing point neighborhood statistics',
    icon: (
      <svg width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2">
        <circle cx="12" cy="12" r="10" />
        <line x1="4.93" y1="4.93" x2="19.07" y2="19.07" />
      </svg>
    ),
    params: [
      { key: 'meanK', label: 'Mean K Neighbors', type: 'number', min: 5, max: 100, default: 50, step: 5 },
      { key: 'stddevThreshold', label: 'Std Dev Threshold', type: 'number', min: 0.1, max: 5.0, default: 1.0, step: 0.1 },
    ],
  },
  voxelGrid: {
    label: 'Voxel Grid Downsampling',
    description: 'Reduce point density using uniform voxel grid',
    icon: (
      <svg width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2">
        <rect x="3" y="3" width="7" height="7" />
        <rect x="14" y="3" width="7" height="7" />
        <rect x="3" y="14" width="7" height="7" />
        <rect x="14" y="14" width="7" height="7" />
      </svg>
    ),
    params: [
      { key: 'leafSize', label: 'Voxel Size (m)', type: 'number', min: 0.01, max: 5.0, default: 0.1, step: 0.01 },
    ],
  },
  passThrough: {
    label: 'Pass-Through Filter',
    description: 'Crop points by axis-aligned bounding box',
    icon: (
      <svg width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2">
        <rect x="3" y="3" width="18" height="18" rx="2" />
        <line x1="9" y1="3" x2="9" y2="21" />
        <line x1="15" y1="3" x2="15" y2="21" />
      </svg>
    ),
    params: [
      { key: 'axis', label: 'Filter Axis', type: 'select', options: ['x', 'y', 'z'], default: 'z' },
      { key: 'min', label: 'Min Value', type: 'number', min: -1000, max: 1000, default: -10, step: 0.5 },
      { key: 'max', label: 'Max Value', type: 'number', min: -1000, max: 1000, default: 10, step: 0.5 },
    ],
  },
  movingAverage: {
    label: 'Moving Average Smoothing',
    description: 'Smooth Z values using KNN moving average',
    icon: (
      <svg width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2">
        <polyline points="22 12 18 12 15 21 9 3 6 12 2 12" />
      </svg>
    ),
    params: [
      { key: 'windowSize', label: 'Window Size (K)', type: 'number', min: 3, max: 50, default: 10, step: 1 },
    ],
  },
  gaussian: {
    label: 'Gaussian Filter',
    description: 'Apply Gaussian-weighted smoothing to positions',
    icon: (
      <svg width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2">
        <path d="M2 20 C6 20 8 4 12 4 C16 4 18 20 22 20" />
      </svg>
    ),
    params: [
      { key: 'sigma', label: 'Sigma', type: 'number', min: 0.01, max: 5.0, default: 0.5, step: 0.05 },
      { key: 'radius', label: 'Search Radius (m)', type: 'number', min: 0.05, max: 10.0, default: 1.0, step: 0.05 },
    ],
  },
  groundPlane: {
    label: 'Ground Plane Detection',
    description: 'RANSAC-based ground plane extraction',
    icon: (
      <svg width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2">
        <line x1="2" y1="18" x2="22" y2="18" />
        <polyline points="6 14 12 8 18 14" />
      </svg>
    ),
    params: [
      { key: 'distanceThreshold', label: 'Distance Threshold (m)', type: 'number', min: 0.01, max: 2.0, default: 0.3, step: 0.01 },
      { key: 'maxIterations', label: 'RANSAC Iterations', type: 'number', min: 100, max: 10000, default: 1000, step: 100 },
    ],
  },
};

type FilterType = keyof typeof FILTER_CONFIGS;

export function FilterPanel() {
  const { currentDataset, processDataset, processingJobs } = usePointCloudStore();
  const [selectedFilter, setSelectedFilter] = useState<FilterType>('sor');
  const [params, setParams] = useState<Record<string, any>>(() => {
    const init: Record<string, any> = {};
    Object.entries(FILTER_CONFIGS).forEach(([key, config]) => {
      config.params.forEach((p) => {
        init[`${key}.${p.key}`] = p.default;
      });
    });
    return init;
  });

  const activeJobs = processingJobs.filter((j) => j.status === 'Processing' || j.status === 'Pending');

  const handleApply = async () => {
    if (!currentDataset) return;
    const filterConfig = FILTER_CONFIGS[selectedFilter];
    const filterParams: Record<string, any> = {};
    filterConfig.params.forEach((p) => {
      filterParams[p.key] = params[`${selectedFilter}.${p.key}`];
    });
    await processDataset(currentDataset.id, selectedFilter, filterParams);
  };

  const updateParam = (filterKey: string, paramKey: string, value: any) => {
    setParams((prev) => ({ ...prev, [`${filterKey}.${paramKey}`]: value }));
  };

  return (
    <div className="p-4 space-y-4 overflow-y-auto h-full">
      <h3 className="text-sm font-semibold text-[var(--text-primary)]">Signal Processing Filters</h3>

      {!currentDataset && (
        <div className="p-3 bg-yellow-500/10 border border-yellow-500/20 rounded-lg">
          <p className="text-xs text-yellow-400">Select a dataset first to apply filters.</p>
        </div>
      )}

      {/* Filter Type Selection */}
      <div className="space-y-1">
        {(Object.entries(FILTER_CONFIGS) as [FilterType, typeof FILTER_CONFIGS[FilterType]][]).map(
          ([key, config]) => (
            <button
              key={key}
              onClick={() => setSelectedFilter(key)}
              className={`w-full text-left p-2.5 rounded-lg transition-all flex items-center gap-2.5 ${
                selectedFilter === key
                  ? 'bg-blue-600/10 border border-blue-500/30'
                  : 'hover:bg-[var(--bg-tertiary)] border border-transparent'
              }`}
            >
              <span className={selectedFilter === key ? 'text-blue-400' : 'text-[var(--text-secondary)]'}>
                {config.icon}
              </span>
              <div>
                <p className="text-xs font-medium">{config.label}</p>
                <p className="text-[10px] text-[var(--text-secondary)]">{config.description}</p>
              </div>
            </button>
          )
        )}
      </div>

      {/* Selected Filter Parameters */}
      <div className="border-t border-[var(--border)] pt-4">
        <h4 className="text-xs font-semibold uppercase tracking-wider text-[var(--text-secondary)] mb-3">
          Parameters
        </h4>
        <div className="space-y-3">
          {FILTER_CONFIGS[selectedFilter].params.map((param) => (
            <div key={param.key}>
              <label className="block text-xs text-[var(--text-secondary)] mb-1">
                {param.label}
              </label>
              {param.type === 'select' ? (
                <select
                  value={params[`${selectedFilter}.${param.key}`]}
                  onChange={(e) => updateParam(selectedFilter, param.key, e.target.value)}
                  className="w-full bg-[var(--bg-tertiary)] border border-[var(--border)] rounded-lg px-3 py-2 text-sm focus:outline-none focus:ring-1 focus:ring-blue-500"
                >
                  {(param as any).options.map((opt: string) => (
                    <option key={opt} value={opt}>
                      {opt.toUpperCase()}
                    </option>
                  ))}
                </select>
              ) : (
                <div className="flex items-center gap-2">
                  <input
                    type="range"
                    min={param.min}
                    max={param.max}
                    step={param.step}
                    value={params[`${selectedFilter}.${param.key}`]}
                    onChange={(e) => updateParam(selectedFilter, param.key, parseFloat(e.target.value))}
                    className="flex-1 accent-blue-500"
                  />
                  <input
                    type="number"
                    min={param.min}
                    max={param.max}
                    step={param.step}
                    value={params[`${selectedFilter}.${param.key}`]}
                    onChange={(e) => updateParam(selectedFilter, param.key, parseFloat(e.target.value))}
                    className="w-20 bg-[var(--bg-tertiary)] border border-[var(--border)] rounded px-2 py-1 text-xs text-right focus:outline-none focus:ring-1 focus:ring-blue-500"
                  />
                </div>
              )}
            </div>
          ))}
        </div>
      </div>

      {/* Apply Button */}
      <button
        onClick={handleApply}
        disabled={!currentDataset || activeJobs.length > 0}
        className="w-full py-2.5 bg-blue-600 hover:bg-blue-700 disabled:bg-gray-600 disabled:cursor-not-allowed text-white text-sm font-medium rounded-lg transition-colors flex items-center justify-center gap-2"
      >
        {activeJobs.length > 0 ? (
          <>
            <div className="w-4 h-4 border-2 border-white border-t-transparent rounded-full animate-spin" />
            Processing...
          </>
        ) : (
          <>
            <svg width="14" height="14" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2">
              <polygon points="5 3 19 12 5 21 5 3" />
            </svg>
            Apply Filter
          </>
        )}
      </button>

      {/* Active Jobs */}
      {activeJobs.length > 0 && (
        <div className="space-y-2">
          <h4 className="text-xs font-semibold uppercase tracking-wider text-[var(--text-secondary)]">
            Active Jobs
          </h4>
          {activeJobs.map((job) => (
            <div key={job.id} className="p-2.5 bg-[var(--bg-tertiary)] rounded-lg">
              <div className="flex items-center justify-between text-xs">
                <span className="font-medium">{job.filterType}</span>
                <span className="text-[var(--text-secondary)]">{job.progress}%</span>
              </div>
              <div className="mt-1.5 h-1.5 bg-[var(--bg-primary)] rounded-full overflow-hidden">
                <div
                  className="h-full bg-blue-500 rounded-full transition-all duration-300"
                  style={{ width: `${job.progress}%` }}
                />
              </div>
            </div>
          ))}
        </div>
      )}
    </div>
  );
}
