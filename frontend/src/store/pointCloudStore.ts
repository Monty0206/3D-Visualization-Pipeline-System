import { create } from 'zustand';
import { apiClient, type Dataset, type PreviewData, type ProcessingJob, type BenchmarkResultItem } from '@/lib/api';

interface ViewerSettings {
  pointSize: number;
  colorMode: 'elevation' | 'intensity' | 'classification' | 'rgb';
  showBoundingBox: boolean;
  showGrid: boolean;
  showAxes: boolean;
}

interface PointCloudState {
  // Data
  datasets: Dataset[];
  currentDataset: Dataset | null;
  previewData: PreviewData | null;
  processingJobs: ProcessingJob[];
  benchmarkResults: BenchmarkResultItem[];

  // UI State
  loading: boolean;
  isLoading: boolean;
  error: string | null;

  // Viewer settings (flat for Viewer3D)
  pointSize: number;
  colorMode: 'elevation' | 'intensity' | 'classification' | 'rgb';
  showBoundingBox: boolean;
  showGrid: boolean;
  showAxes: boolean;
  backgroundColor: string;

  // Measurement tools
  measureMode: boolean;
  lastMeasurement: number | null;
  clippingEnabled: boolean;
  clippingAxis: 'x' | 'y' | 'z';
  clippingPosition: number;

  // Viewer settings (grouped for StatsPanel)
  viewerSettings: ViewerSettings;

  // Actions
  fetchDatasets: () => Promise<void>;
  setCurrentDataset: (dataset: Dataset) => void;
  selectDataset: (id: string) => Promise<void>;
  fetchPreview: (id: string, maxPoints?: number) => Promise<void>;
  loadPreview: (id: string, maxPoints?: number) => Promise<void>;
  deleteDataset: (id: string) => Promise<void>;
  uploadDataset: (file: File) => Promise<void>;
  processDataset: (id: string, filterType: string, params: Record<string, unknown>) => Promise<void>;
  submitProcessingJob: (id: string, filterType: string, params: Record<string, unknown>) => Promise<void>;
  runBenchmark: (datasetId: string, filters: string[]) => Promise<void>;
  setPointSize: (size: number) => void;
  setColorMode: (mode: PointCloudState['colorMode']) => void;
  setShowBoundingBox: (show: boolean) => void;
  setShowGrid: (show: boolean) => void;
  setShowAxes: (show: boolean) => void;
  setBackgroundColor: (color: string) => void;
  setViewerSettings: (settings: Partial<ViewerSettings>) => void;
  setError: (error: string | null) => void;
  // Measurement tools
  setMeasureMode: (enabled: boolean) => void;
  setLastMeasurement: (distance: number | null) => void;
  setClippingEnabled: (enabled: boolean) => void;
  setClippingAxis: (axis: 'x' | 'y' | 'z') => void;
  setClippingPosition: (position: number) => void;
}

const defaultViewerSettings: ViewerSettings = {
  pointSize: 2.0,
  colorMode: 'elevation',
  showBoundingBox: true,
  showGrid: true,
  showAxes: true,
};

export const usePointCloudStore = create<PointCloudState>()((set, get) => ({
  // Initial state
  datasets: [],
  currentDataset: null,
  previewData: null,
  processingJobs: [],
  benchmarkResults: [],
  loading: false,
  isLoading: false,
  error: null,
  pointSize: defaultViewerSettings.pointSize,
  colorMode: defaultViewerSettings.colorMode,
  showBoundingBox: defaultViewerSettings.showBoundingBox,
  showGrid: defaultViewerSettings.showGrid,
  showAxes: defaultViewerSettings.showAxes,
  backgroundColor: '#0f172a',
  viewerSettings: { ...defaultViewerSettings },
  measureMode: false,
  lastMeasurement: null,
  clippingEnabled: false,
  clippingAxis: 'z',
  clippingPosition: 0,

  // Actions
  fetchDatasets: async () => {
    set({ loading: true });
    try {
      const datasets = await apiClient.listDatasets();
      set({ datasets, loading: false });
    } catch {
      set({ error: 'Failed to fetch datasets', loading: false });
    }
  },

  setCurrentDataset: (dataset: Dataset) => {
    set({ currentDataset: dataset });
  },

  selectDataset: async (id: string) => {
    set({ isLoading: true, loading: true, error: null });
    try {
      const dataset = await apiClient.getDataset(id);
      set({ currentDataset: dataset });
      await get().fetchPreview(id);
    } catch {
      set({ error: 'Failed to load dataset' });
    } finally {
      set({ isLoading: false, loading: false });
    }
  },

  fetchPreview: async (id: string, maxPoints = 200000) => {
    try {
      const preview = await apiClient.getPreview(id, maxPoints);
      set({ previewData: preview });
    } catch {
      set({ error: 'Failed to load preview' });
    }
  },

  loadPreview: async (id: string, maxPoints = 200000) => {
    await get().fetchPreview(id, maxPoints);
  },

  deleteDataset: async (id: string) => {
    try {
      await apiClient.deleteDataset(id);
      const { datasets, currentDataset } = get();
      set({
        datasets: datasets.filter((d) => d.id !== id),
        currentDataset: currentDataset?.id === id ? null : currentDataset,
        previewData: currentDataset?.id === id ? null : get().previewData,
      });
    } catch {
      set({ error: 'Failed to delete dataset' });
    }
  },

  uploadDataset: async (file: File) => {
    set({ isLoading: true, error: null });
    try {
      const dataset = await apiClient.uploadFile(file);
      set({ datasets: [...get().datasets, dataset], isLoading: false });
    } catch {
      set({ error: 'Upload failed', isLoading: false });
      throw new Error('Upload failed');
    }
  },

  processDataset: async (id: string, filterType: string, params: Record<string, unknown>) => {
    try {
      const job = await apiClient.processDataset(id, filterType, params);
      set({ processingJobs: [...get().processingJobs, job] });
    } catch {
      set({ error: 'Failed to submit processing job' });
    }
  },

  submitProcessingJob: async (id: string, filterType: string, params: Record<string, unknown>) => {
    await get().processDataset(id, filterType, params);
  },

  runBenchmark: async (datasetId: string, _filters: string[]) => {
    try {
      const result = await apiClient.runBenchmark(datasetId);
      set({ benchmarkResults: result.results ?? [] });
    } catch {
      set({ error: 'Benchmark failed' });
    }
  },

  setPointSize: (size: number) => set((state) => ({
    pointSize: size,
    viewerSettings: { ...state.viewerSettings, pointSize: size },
  })),
  setColorMode: (mode) => set((state) => ({
    colorMode: mode,
    viewerSettings: { ...state.viewerSettings, colorMode: mode },
  })),
  setShowBoundingBox: (show: boolean) => set((state) => ({
    showBoundingBox: show,
    viewerSettings: { ...state.viewerSettings, showBoundingBox: show },
  })),
  setShowGrid: (show: boolean) => set((state) => ({
    showGrid: show,
    viewerSettings: { ...state.viewerSettings, showGrid: show },
  })),
  setShowAxes: (show: boolean) => set((state) => ({
    showAxes: show,
    viewerSettings: { ...state.viewerSettings, showAxes: show },
  })),
  setBackgroundColor: (color: string) => set({ backgroundColor: color }),
  setViewerSettings: (settings: Partial<ViewerSettings>) => set((state) => {
    const merged = { ...state.viewerSettings, ...settings };
    return {
      viewerSettings: merged,
      pointSize: merged.pointSize,
      colorMode: merged.colorMode,
      showBoundingBox: merged.showBoundingBox,
      showGrid: merged.showGrid,
      showAxes: merged.showAxes,
    };
  }),
  setError: (error: string | null) => set({ error }),
  setMeasureMode: (enabled: boolean) => set({ measureMode: enabled, lastMeasurement: null }),
  setLastMeasurement: (distance: number | null) => set({ lastMeasurement: distance }),
  setClippingEnabled: (enabled: boolean) => set({ clippingEnabled: enabled }),
  setClippingAxis: (axis: 'x' | 'y' | 'z') => set({ clippingAxis: axis }),
  setClippingPosition: (position: number) => set({ clippingPosition: position }),
}));
