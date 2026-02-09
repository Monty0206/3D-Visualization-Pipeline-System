'use client';

import { usePointCloudStore } from '@/store/pointCloudStore';

export function StatsPanel() {
  const { currentDataset, previewData, viewerSettings, setViewerSettings } = usePointCloudStore();

  if (!currentDataset) {
    return (
      <div className="p-4 flex flex-col items-center justify-center h-full text-center">
        <svg
          width="32"
          height="32"
          viewBox="0 0 24 24"
          fill="none"
          stroke="currentColor"
          strokeWidth="1.5"
          className="text-[var(--text-secondary)] mb-2"
        >
          <rect x="3" y="3" width="18" height="18" rx="2" />
          <line x1="3" y1="9" x2="21" y2="9" />
          <line x1="9" y1="21" x2="9" y2="9" />
        </svg>
        <p className="text-sm text-[var(--text-secondary)]">Select a dataset to view stats</p>
      </div>
    );
  }

  const formatNumber = (n: number) => n?.toLocaleString() ?? '—';
  const formatSize = (bytes: number) => {
    if (bytes < 1024) return `${bytes} B`;
    if (bytes < 1048576) return `${(bytes / 1024).toFixed(1)} KB`;
    if (bytes < 1073741824) return `${(bytes / 1048576).toFixed(1)} MB`;
    return `${(bytes / 1073741824).toFixed(2)} GB`;
  };

  const bounds = currentDataset.bounds;

  return (
    <div className="p-4 space-y-5 overflow-y-auto h-full">
      {/* Dataset Info */}
      <section>
        <h3 className="text-xs font-semibold uppercase tracking-wider text-[var(--text-secondary)] mb-3">
          Dataset Info
        </h3>
        <div className="grid grid-cols-2 gap-2">
          <StatCard label="Name" value={currentDataset.name} span={2} />
          <StatCard label="Points" value={formatNumber(currentDataset.pointCount)} />
          <StatCard label="File Size" value={formatSize(currentDataset.fileSize ?? 0)} />
          <StatCard label="Format" value={currentDataset.format ?? 'N/A'} />
          <StatCard label="Uploaded" value={new Date(currentDataset.uploadedAt ?? Date.now()).toLocaleDateString()} />
        </div>
      </section>

      {/* Bounding Box */}
      {bounds && (
        <section>
          <h3 className="text-xs font-semibold uppercase tracking-wider text-[var(--text-secondary)] mb-3">
            Bounding Box
          </h3>
          <div className="bg-[var(--bg-tertiary)] rounded-lg p-3 font-mono text-xs space-y-1.5">
            <div className="flex justify-between">
              <span className="text-red-400">X:</span>
              <span className="text-[var(--text-secondary)]">
                [{bounds.minX?.toFixed(2)}, {bounds.maxX?.toFixed(2)}]
              </span>
            </div>
            <div className="flex justify-between">
              <span className="text-green-400">Y:</span>
              <span className="text-[var(--text-secondary)]">
                [{bounds.minY?.toFixed(2)}, {bounds.maxY?.toFixed(2)}]
              </span>
            </div>
            <div className="flex justify-between">
              <span className="text-blue-400">Z:</span>
              <span className="text-[var(--text-secondary)]">
                [{bounds.minZ?.toFixed(2)}, {bounds.maxZ?.toFixed(2)}]
              </span>
            </div>
            <div className="border-t border-[var(--border)] pt-1.5 flex justify-between">
              <span className="text-[var(--text-secondary)]">Extent:</span>
              <span className="text-[var(--text-primary)]">
                {((bounds.maxX - bounds.minX) || 0).toFixed(1)} ×{' '}
                {((bounds.maxY - bounds.minY) || 0).toFixed(1)} ×{' '}
                {((bounds.maxZ - bounds.minZ) || 0).toFixed(1)} m
              </span>
            </div>
          </div>
        </section>
      )}

      {/* Preview Stats */}
      {previewData && (
        <section>
          <h3 className="text-xs font-semibold uppercase tracking-wider text-[var(--text-secondary)] mb-3">
            Preview
          </h3>
          <div className="grid grid-cols-2 gap-2">
            <StatCard label="Displayed Points" value={formatNumber(previewData.totalPoints ?? previewData.pointCount)} />
            <StatCard label="Subsampling" value={(previewData.subsamplingRatio ?? previewData.decimationFactor ?? 1) < 1 ? `1:${Math.round(1 / (previewData.subsamplingRatio ?? previewData.decimationFactor ?? 1))}` : '1:1'} />
          </div>
        </section>
      )}

      {/* Viewer Settings */}
      <section>
        <h3 className="text-xs font-semibold uppercase tracking-wider text-[var(--text-secondary)] mb-3">
          Viewer Settings
        </h3>
        <div className="space-y-3">
          {/* Point Size */}
          <div>
            <div className="flex items-center justify-between mb-1">
              <label className="text-xs text-[var(--text-secondary)]">Point Size</label>
              <span className="text-xs font-mono text-[var(--text-primary)]">{viewerSettings.pointSize.toFixed(1)}</span>
            </div>
            <input
              type="range"
              min="0.5"
              max="10"
              step="0.5"
              value={viewerSettings.pointSize}
              onChange={(e) => setViewerSettings({ pointSize: parseFloat(e.target.value) })}
              className="w-full accent-blue-500"
            />
          </div>

          {/* Color Mode */}
          <div>
            <label className="text-xs text-[var(--text-secondary)] mb-1 block">Color Mode</label>
            <select
              value={viewerSettings.colorMode}
              onChange={(e) => setViewerSettings({ colorMode: e.target.value as any })}
              className="w-full bg-[var(--bg-tertiary)] border border-[var(--border)] rounded-lg px-3 py-2 text-xs focus:outline-none focus:ring-1 focus:ring-blue-500"
            >
              <option value="rgb">Original RGB</option>
              <option value="elevation">Elevation</option>
              <option value="intensity">Intensity</option>
              <option value="classification">Classification</option>
            </select>
          </div>

          {/* Toggle Options */}
          <div className="space-y-2">
            <ToggleOption
              label="Bounding Box"
              checked={viewerSettings.showBoundingBox}
              onChange={(v) => setViewerSettings({ showBoundingBox: v })}
            />
            <ToggleOption
              label="Ground Grid"
              checked={viewerSettings.showGrid}
              onChange={(v) => setViewerSettings({ showGrid: v })}
            />
            <ToggleOption
              label="Axis Helper"
              checked={viewerSettings.showAxes}
              onChange={(v) => setViewerSettings({ showAxes: v })}
            />
          </div>
        </div>
      </section>
    </div>
  );
}

function StatCard({ label, value, span }: { label: string; value: string; span?: number }) {
  return (
    <div
      className={`p-2.5 bg-[var(--bg-tertiary)] rounded-lg ${span === 2 ? 'col-span-2' : ''}`}
    >
      <p className="text-[10px] text-[var(--text-secondary)] uppercase tracking-wider">{label}</p>
      <p className="text-sm font-medium mt-0.5 truncate">{value}</p>
    </div>
  );
}

function ToggleOption({
  label,
  checked,
  onChange,
}: {
  label: string;
  checked: boolean;
  onChange: (v: boolean) => void;
}) {
  return (
    <label className="flex items-center justify-between cursor-pointer">
      <span className="text-xs text-[var(--text-secondary)]">{label}</span>
      <button
        role="switch"
        aria-checked={checked}
        onClick={() => onChange(!checked)}
        className={`relative w-9 h-5 rounded-full transition-colors ${
          checked ? 'bg-blue-600' : 'bg-[var(--bg-tertiary)] border border-[var(--border)]'
        }`}
      >
        <span
          className={`absolute top-0.5 left-0.5 w-4 h-4 rounded-full bg-white transition-transform ${
            checked ? 'translate-x-4' : ''
          }`}
        />
      </button>
    </label>
  );
}
