import axios from 'axios';

const API_URL = process.env.NEXT_PUBLIC_API_URL || 'http://localhost:5000';

const api = axios.create({
  baseURL: `${API_URL}/api`,
  timeout: 120000,
});

// Types
export interface BoundingBox {
  minX: number;
  maxX: number;
  minY: number;
  maxY: number;
  minZ: number;
  maxZ: number;
}

export interface Dataset {
  id: string;
  name: string;
  description?: string;
  pointCount: number;
  fileSize: number;
  format: string;
  uploadedAt: string;
  bounds?: BoundingBox;
  hasColors?: boolean;
  hasNormals?: boolean;
  hasIntensity?: boolean;
  status: string;
  processedAt?: string;
  jobs?: ProcessingJob[];
}

export interface ProcessingJob {
  id: string;
  datasetId: string;
  filterType: string;
  status: string;
  progress: number;
  parameters?: Record<string, unknown>;
  processingTimeMs?: number;
  errorMessage?: string;
  createdAt: string;
  completedAt?: string;
}

export interface PreviewData {
  totalPoints: number;
  subsamplingRatio: number;
  positions: string;   // Base64 encoded float64 array
  colors: string;      // Base64 encoded RGBA array
  bounds?: BoundingBox;
  colorMapping?: string;
  format: string;
  // JSON fallback
  points?: number[][];
  // Alias accessors
  pointCount: number;
  decimationFactor: number;
}

export interface BenchmarkResultItem {
  filterType: string;
  pointCount: number;
  cppTimeMs: number;
  csharpTimeMs: number;
  speedupFactor: number;
  cppMemoryBytes: number;
  csharpMemoryBytes: number;
}

export interface BenchmarkResult {
  datasetId: string;
  datasetName: string;
  pointCount: number;
  results: BenchmarkResultItem[];
}

// API Client
export const apiClient = {
  // Dataset CRUD
  async uploadFile(file: File, onProgress?: (pct: number) => void): Promise<Dataset> {
    const formData = new FormData();
    formData.append('file', file);
    const { data } = await api.post('/pointclouds/upload', formData, {
      headers: { 'Content-Type': 'multipart/form-data' },
      onUploadProgress: (e) => {
        if (onProgress && e.total) onProgress(Math.round((e.loaded / e.total) * 100));
      },
    });
    return data;
  },

  async listDatasets(): Promise<Dataset[]> {
    const { data } = await api.get('/pointclouds');
    return data;
  },

  async getDataset(id: string): Promise<Dataset> {
    const { data } = await api.get(`/pointclouds/${id}`);
    return data;
  },

  async deleteDataset(id: string): Promise<void> {
    await api.delete(`/pointclouds/${id}`);
  },

  // Processing
  async processDataset(id: string, filterType: string, parameters: Record<string, unknown>): Promise<ProcessingJob> {
    const { data } = await api.post(`/pointclouds/${id}/process`, {
      filterType,
      parameters,
    });
    return data;
  },

  // Preview
  async getPreview(id: string, maxPoints = 200000): Promise<PreviewData> {
    const { data } = await api.get(`/pointclouds/${id}/preview`, {
      params: { maxPoints, colorBy: 'elevation' },
    });
    return data;
  },

  // Benchmarks
  async runBenchmark(datasetId: string): Promise<BenchmarkResult> {
    const { data } = await api.post('/benchmark/compare', { datasetId });
    return data;
  },

  // Health check
  async healthCheck(): Promise<{ status: string }> {
    const { data } = await api.get('/health');
    return data;
  },
};

/**
 * Decode base64-encoded Float64Array positions into a Float32Array for Three.js.
 * Input format: base64-encoded array of float64 (x,y,z triplets)
 * Output: Float32Array suitable for BufferGeometry
 */
export function decodePositions(base64: string): Float32Array {
  const binary = atob(base64);
  const bytes = new Uint8Array(binary.length);
  for (let i = 0; i < binary.length; i++) {
    bytes[i] = binary.charCodeAt(i);
  }
  const float64 = new Float64Array(bytes.buffer);
  // Convert to Float32 for WebGL (GPU prefers 32-bit)
  const float32 = new Float32Array(float64.length);
  for (let i = 0; i < float64.length; i++) {
    float32[i] = float64[i];
  }
  return float32;
}

/**
 * Decode base64-encoded RGBA colors into a Float32Array [0-1].
 */
export function decodeColors(base64: string): Float32Array {
  const binary = atob(base64);
  const bytes = new Uint8Array(binary.length);
  for (let i = 0; i < binary.length; i++) {
    bytes[i] = binary.charCodeAt(i);
  }
  // Convert from RGBA uint8 to RGB float32
  const pointCount = bytes.length / 4;
  const colors = new Float32Array(pointCount * 3);
  for (let i = 0; i < pointCount; i++) {
    colors[i * 3] = bytes[i * 4] / 255;
    colors[i * 3 + 1] = bytes[i * 4 + 1] / 255;
    colors[i * 3 + 2] = bytes[i * 4 + 2] / 255;
  }
  return colors;
}
