'use client';

import { useEffect, useState, useCallback, createContext, useContext, type ReactNode } from 'react';

// ─── Types ───────────────────────────────────────────────────
type ToastType = 'success' | 'error' | 'warning' | 'info';

interface Toast {
  id: string;
  type: ToastType;
  title: string;
  message?: string;
  duration?: number;
}

interface ToastContextType {
  addToast: (toast: Omit<Toast, 'id'>) => void;
  removeToast: (id: string) => void;
}

// ─── Context ─────────────────────────────────────────────────
const ToastContext = createContext<ToastContextType | null>(null);

export function useToast() {
  const ctx = useContext(ToastContext);
  if (!ctx) throw new Error('useToast must be used inside <ToastProvider>');
  return ctx;
}

// ─── Provider ────────────────────────────────────────────────
export function ToastProvider({ children }: { children: ReactNode }) {
  const [toasts, setToasts] = useState<Toast[]>([]);

  const addToast = useCallback((t: Omit<Toast, 'id'>) => {
    const id = `${Date.now()}-${Math.random().toString(36).slice(2, 7)}`;
    setToasts((prev) => [...prev, { ...t, id }]);
  }, []);

  const removeToast = useCallback((id: string) => {
    setToasts((prev) => prev.filter((t) => t.id !== id));
  }, []);

  return (
    <ToastContext.Provider value={{ addToast, removeToast }}>
      {children}
      {/* Toast container */}
      <div className="fixed bottom-4 right-4 z-[100] flex flex-col gap-2 pointer-events-none">
        {toasts.map((toast) => (
          <ToastItem key={toast.id} toast={toast} onDismiss={() => removeToast(toast.id)} />
        ))}
      </div>
    </ToastContext.Provider>
  );
}

// ─── Single Toast ────────────────────────────────────────────
function ToastItem({ toast, onDismiss }: { toast: Toast; onDismiss: () => void }) {
  const [exiting, setExiting] = useState(false);

  useEffect(() => {
    const duration = toast.duration ?? 4000;
    const fadeTimer = setTimeout(() => setExiting(true), duration - 300);
    const removeTimer = setTimeout(onDismiss, duration);
    return () => {
      clearTimeout(fadeTimer);
      clearTimeout(removeTimer);
    };
  }, [toast.duration, onDismiss]);

  const colors: Record<ToastType, { bg: string; border: string; icon: string; accent: string }> = {
    success: { bg: 'bg-emerald-900/80', border: 'border-emerald-500/40', icon: '✓', accent: 'text-emerald-400' },
    error:   { bg: 'bg-red-900/80',     border: 'border-red-500/40',     icon: '✗', accent: 'text-red-400' },
    warning: { bg: 'bg-amber-900/80',   border: 'border-amber-500/40',   icon: '⚠', accent: 'text-amber-400' },
    info:    { bg: 'bg-blue-900/80',    border: 'border-blue-500/40',    icon: 'ℹ', accent: 'text-blue-400' },
  };

  const c = colors[toast.type];

  return (
    <div
      className={`pointer-events-auto max-w-sm w-full ${c.bg} ${c.border} border backdrop-blur-md rounded-lg shadow-xl px-4 py-3 flex items-start gap-3 transition-all duration-300 ${
        exiting ? 'opacity-0 translate-x-4' : 'opacity-100 translate-x-0'
      }`}
      role="alert"
    >
      <span className={`text-lg ${c.accent} shrink-0 mt-0.5`}>{c.icon}</span>
      <div className="flex-1 min-w-0">
        <p className={`text-sm font-semibold ${c.accent}`}>{toast.title}</p>
        {toast.message && (
          <p className="text-xs text-[var(--text-secondary)] mt-0.5 line-clamp-2">{toast.message}</p>
        )}
      </div>
      <button
        onClick={onDismiss}
        className="shrink-0 text-[var(--text-secondary)] hover:text-[var(--text-primary)] transition-colors"
      >
        <svg width="14" height="14" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2">
          <line x1="18" y1="6" x2="6" y2="18" />
          <line x1="6" y1="6" x2="18" y2="18" />
        </svg>
      </button>
    </div>
  );
}
