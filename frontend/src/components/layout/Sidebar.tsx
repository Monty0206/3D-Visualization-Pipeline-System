'use client';

import { usePointCloudStore } from '@/store/pointCloudStore';
import { useEffect } from 'react';

export function Sidebar() {
  const {
    datasets,
    currentDataset,
    loading,
    fetchDatasets,
    setCurrentDataset,
    deleteDataset,
    fetchPreview,
  } = usePointCloudStore();

  useEffect(() => {
    fetchDatasets();
  }, [fetchDatasets]);

  const formatFileSize = (bytes: number) => {
    if (bytes < 1024) return `${bytes} B`;
    if (bytes < 1048576) return `${(bytes / 1024).toFixed(1)} KB`;
    if (bytes < 1073741824) return `${(bytes / 1048576).toFixed(1)} MB`;
    return `${(bytes / 1073741824).toFixed(2)} GB`;
  };

  const formatDate = (dateStr: string) => {
    const d = new Date(dateStr);
    return d.toLocaleDateString('en-US', {
      month: 'short',
      day: 'numeric',
      hour: '2-digit',
      minute: '2-digit',
    });
  };

  const handleSelect = async (dataset: typeof datasets[0]) => {
    setCurrentDataset(dataset);
    await fetchPreview(dataset.id, 100000);
  };

  const getFormat = (dataset: typeof datasets[0]) => dataset.format ?? 'PLY';

  return (
    <aside className="w-64 border-r border-[var(--border)] bg-[var(--bg-secondary)] flex flex-col shrink-0 overflow-hidden">
      {/* Header */}
      <div className="p-3 border-b border-[var(--border)]">
        <div className="flex items-center justify-between">
          <h2 className="text-xs font-semibold uppercase tracking-wider text-[var(--text-secondary)]">
            Datasets
          </h2>
          <span className="text-[10px] bg-[var(--bg-tertiary)] text-[var(--text-secondary)] px-2 py-0.5 rounded-full">
            {datasets.length}
          </span>
        </div>
      </div>

      {/* Dataset List */}
      <div className="flex-1 overflow-y-auto p-2 space-y-1">
        {loading ? (
          <div className="flex flex-col items-center justify-center h-32 gap-2">
            <div className="w-5 h-5 border-2 border-blue-500 border-t-transparent rounded-full animate-spin" />
            <p className="text-xs text-[var(--text-secondary)]">Loading...</p>
          </div>
        ) : datasets.length === 0 ? (
          <div className="flex flex-col items-center justify-center h-32 gap-2 text-center px-4">
            <svg
              width="24"
              height="24"
              viewBox="0 0 24 24"
              fill="none"
              stroke="currentColor"
              strokeWidth="1.5"
              className="text-[var(--text-secondary)]"
            >
              <path d="M14.5 2H6a2 2 0 0 0-2 2v16a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V7.5L14.5 2z" />
              <polyline points="14 2 14 8 20 8" />
            </svg>
            <p className="text-xs text-[var(--text-secondary)]">
              No datasets yet. Upload a PLY or XYZ file to get started.
            </p>
          </div>
        ) : (
          datasets.map((dataset) => (
            <button
              key={dataset.id}
              onClick={() => handleSelect(dataset)}
              className={`w-full text-left p-3 rounded-lg transition-all group ${
                currentDataset?.id === dataset.id
                  ? 'bg-blue-600/10 border border-blue-500/30'
                  : 'hover:bg-[var(--bg-tertiary)] border border-transparent'
              }`}
            >
              <div className="flex items-start justify-between">
                <div className="flex-1 min-w-0">
                  <p className="text-sm font-medium truncate">{dataset.name}</p>
                  <div className="flex items-center gap-2 mt-1">
                    <span className="text-[10px] text-[var(--text-secondary)]">
                      {dataset.pointCount?.toLocaleString()} pts
                    </span>
                    <span className="text-[10px] text-[var(--text-secondary)]">•</span>
                    <span className="text-[10px] text-[var(--text-secondary)]">
                      {formatFileSize(dataset.fileSize ?? 0)}
                    </span>
                  </div>
                  <p className="text-[10px] text-[var(--text-secondary)] mt-1">
                    {formatDate(dataset.uploadedAt)}
                  </p>
                </div>
                <button
                  onClick={(e) => {
                    e.stopPropagation();
                    if (confirm('Delete this dataset?')) {
                      deleteDataset(dataset.id);
                    }
                  }}
                  className="opacity-0 group-hover:opacity-100 p-1 hover:bg-red-500/10 rounded transition-all"
                  title="Delete"
                >
                  <svg
                    width="12"
                    height="12"
                    viewBox="0 0 24 24"
                    fill="none"
                    stroke="currentColor"
                    strokeWidth="2"
                    className="text-red-400"
                  >
                    <polyline points="3 6 5 6 21 6" />
                    <path d="M19 6v14a2 2 0 0 1-2 2H7a2 2 0 0 1-2-2V6m3 0V4a2 2 0 0 1 2-2h4a2 2 0 0 1 2 2v2" />
                  </svg>
                </button>
              </div>

              {/* Format badge */}
              <div className="mt-2">
                <span
                  className={`text-[10px] px-1.5 py-0.5 rounded font-medium ${
                    getFormat(dataset) === 'PLY'
                      ? 'bg-green-500/10 text-green-400'
                      : 'bg-orange-500/10 text-orange-400'
                  }`}
                >
                  {getFormat(dataset)}
                </span>
              </div>
            </button>
          ))
        )}
      </div>

      {/* Footer Stats */}
      <div className="p-3 border-t border-[var(--border)] text-[10px] text-[var(--text-secondary)]">
        <div className="flex justify-between">
          <span>Total Points</span>
          <span>{datasets.reduce((a, d) => a + (d.pointCount || 0), 0).toLocaleString()}</span>
        </div>
        <div className="flex justify-between mt-1">
          <span>Total Size</span>
          <span>{formatFileSize(datasets.reduce((a, d) => a + (d.fileSize ?? 0), 0))}</span>
        </div>
      </div>
    </aside>
  );
}
