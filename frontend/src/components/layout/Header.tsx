'use client';

import { ConnectionStatus } from '@/components/ui/ConnectionStatus';

interface HeaderProps {
  onUpload: () => void;
}

export function Header({ onUpload }: HeaderProps) {
  return (
    <header className="h-14 border-b border-[var(--border)] bg-[var(--bg-secondary)] flex items-center justify-between px-4 shrink-0">
      {/* Logo & Title */}
      <div className="flex items-center gap-3">
        <div className="w-8 h-8 rounded-lg bg-gradient-to-br from-blue-500 to-cyan-400 flex items-center justify-center">
          <svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="white" strokeWidth="2">
            <circle cx="12" cy="12" r="3" />
            <circle cx="5" cy="5" r="1.5" />
            <circle cx="19" cy="5" r="1.5" />
            <circle cx="5" cy="19" r="1.5" />
            <circle cx="19" cy="19" r="1.5" />
            <circle cx="12" cy="3" r="1" />
            <circle cx="12" cy="21" r="1" />
          </svg>
        </div>
        <div>
          <h1 className="text-sm font-bold tracking-tight">3D PointCloud Viz</h1>
          <p className="text-[10px] text-[var(--text-secondary)] -mt-0.5">
            Construction & Mining Visualization
          </p>
        </div>
      </div>

      {/* Actions */}
      <div className="flex items-center gap-3">
        {/* Connection Status */}
        <ConnectionStatus />

        {/* Upload Button */}
        <button
          onClick={onUpload}
          className="px-4 py-2 bg-blue-600 hover:bg-blue-700 text-white text-sm font-medium rounded-lg transition-colors flex items-center gap-2"
        >
          <svg width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2">
            <path d="M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4" />
            <polyline points="17 8 12 3 7 8" />
            <line x1="12" y1="3" x2="12" y2="15" />
          </svg>
          Upload
        </button>

        {/* Keyboard shortcut hint */}
        <div className="hidden lg:flex items-center gap-1 text-[10px] text-[var(--text-secondary)]">
          <kbd className="px-1.5 py-0.5 bg-[var(--bg-tertiary)] rounded border border-[var(--border)] font-mono">?</kbd>
          <span>Help</span>
        </div>
      </div>
    </header>
  );
}
