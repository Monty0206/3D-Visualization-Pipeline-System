'use client';

import { useEffect, useState } from 'react';
import { apiClient } from '@/lib/api';

type Status = 'checking' | 'connected' | 'disconnected';

/**
 * Floating connection indicator that shows API health status.
 * Polls every 30s. Shows a small dot in the header area.
 */
export function ConnectionStatus() {
  const [status, setStatus] = useState<Status>('checking');
  const [details, setDetails] = useState<string>('');

  useEffect(() => {
    let mounted = true;

    const check = async () => {
      try {
        const health = await apiClient.healthCheck();
        if (!mounted) return;
        setStatus('connected');
        setDetails(
          `API v${(health as any).version ?? '?'} — DB: ${(health as any).services?.database ?? '?'}`
        );
      } catch {
        if (!mounted) return;
        setStatus('disconnected');
        setDetails('API unreachable');
      }
    };

    check();
    const interval = setInterval(check, 30_000);
    return () => {
      mounted = false;
      clearInterval(interval);
    };
  }, []);

  const colorMap: Record<Status, string> = {
    checking: 'bg-yellow-400 animate-pulse',
    connected: 'bg-emerald-400',
    disconnected: 'bg-red-400 animate-pulse',
  };

  return (
    <div className="flex items-center gap-1.5 group relative" title={details}>
      <span className={`w-2 h-2 rounded-full ${colorMap[status]}`} />
      <span className="text-[10px] text-[var(--text-secondary)]">
        {status === 'connected' ? 'API' : status === 'checking' ? '...' : 'Offline'}
      </span>
      {/* Tooltip on hover */}
      <div className="absolute top-full right-0 mt-1 hidden group-hover:block bg-[var(--bg-tertiary)] border border-[var(--border)] rounded-lg px-3 py-2 text-xs text-[var(--text-secondary)] shadow-lg whitespace-nowrap z-50">
        {details || 'Checking...'}
      </div>
    </div>
  );
}
