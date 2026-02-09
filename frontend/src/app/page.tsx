'use client';

import { useState } from 'react';
import { Header } from '@/components/layout/Header';
import { Sidebar } from '@/components/layout/Sidebar';
import { Viewer3D } from '@/components/viewer/Viewer3D';
import { FilterPanel } from '@/components/panels/FilterPanel';
import { StatsPanel } from '@/components/panels/StatsPanel';
import { UploadModal } from '@/components/modals/UploadModal';
import { BenchmarkPanel } from '@/components/panels/BenchmarkPanel';
import { usePointCloudStore } from '@/store/pointCloudStore';

export default function HomePage() {
  const [showUpload, setShowUpload] = useState(false);
  const [activePanel, setActivePanel] = useState<'filters' | 'stats' | 'benchmark'>('filters');
  const { currentDataset, isLoading } = usePointCloudStore();

  return (
    <div className="flex flex-col h-screen">
      <Header onUpload={() => setShowUpload(true)} />

      <div className="flex flex-1 overflow-hidden">
        {/* Left Sidebar - Dataset List */}
        <Sidebar />

        {/* Main Viewport */}
        <main className="flex-1 relative">
          <Viewer3D />

          {/* Floating Stats */}
          {currentDataset && (
            <div className="absolute top-4 left-4 flex gap-2 z-10">
              <span className="stat-badge text-blue-400">
                {currentDataset.pointCount.toLocaleString()} pts
              </span>
              <span className="stat-badge text-green-400">
                {(currentDataset.fileSize / 1024 / 1024).toFixed(1)} MB
              </span>
              <span className="stat-badge text-yellow-400">
                {currentDataset.format}
              </span>
            </div>
          )}

          {/* Loading Overlay */}
          {isLoading && (
            <div className="absolute inset-0 flex items-center justify-center bg-black/50 z-20">
              <div className="text-center">
                <div className="w-16 h-16 border-4 border-blue-500 border-t-transparent rounded-full animate-spin mx-auto" />
                <p className="mt-4 text-lg text-blue-300">Loading point cloud...</p>
              </div>
            </div>
          )}
        </main>

        {/* Right Panel */}
        <aside className="w-80 border-l border-[var(--border)] bg-[var(--bg-secondary)] flex flex-col">
          {/* Panel Tabs */}
          <div className="flex border-b border-[var(--border)]">
            {(['filters', 'stats', 'benchmark'] as const).map((tab) => (
              <button
                key={tab}
                onClick={() => setActivePanel(tab)}
                className={`flex-1 py-3 text-sm font-medium capitalize transition-colors
                  ${activePanel === tab
                    ? 'text-blue-400 border-b-2 border-blue-400 bg-blue-500/10'
                    : 'text-[var(--text-secondary)] hover:text-[var(--text-primary)]'
                  }`}
              >
                {tab}
              </button>
            ))}
          </div>

          {/* Panel Content */}
          <div className="flex-1 overflow-y-auto p-4">
            {activePanel === 'filters' && <FilterPanel />}
            {activePanel === 'stats' && <StatsPanel />}
            {activePanel === 'benchmark' && <BenchmarkPanel />}
          </div>
        </aside>
      </div>

      {/* Upload Modal */}
      <UploadModal isOpen={showUpload} onClose={() => setShowUpload(false)} />
    </div>
  );
}
