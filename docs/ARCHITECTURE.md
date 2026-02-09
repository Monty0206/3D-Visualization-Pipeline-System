# Architecture Documentation

## System Overview

The 3D Point Cloud Visualization System is a multi-tier application designed to process, store, and visualize large-scale LiDAR and sensor point cloud data for construction and mining applications.

## Design Principles

1. **Performance First** — Critical data processing uses native C++20 with OpenMP parallelism
2. **Spatial Awareness** — PostGIS enables efficient spatial queries on 3D bounding boxes  
3. **Real-time Feedback** — SignalR WebSockets push processing progress to connected clients
4. **Clean Separation** — C++ module exposes a C ABI; ASP.NET Core uses P/Invoke to call it
5. **Containerized** — Every component runs in Docker with health checks and resource limits

## Component Architecture

### 1. C++ Processing Module (`backend/cpp-module/`)

The core computation engine, compiled as a shared library (`libpointcloud.so`).

**Key data structures:**
- `Point` — 64-byte aligned struct: `{x, y, z, r, g, b, intensity, classification, nx, ny, nz}`
- `PointCloud` — Container with parallel bounds computation and color mapping
- `KDTree` — Balanced KD-Tree with kNN (max-heap pruning) and radius search

**Signal processing pipeline:**
```
Input → I/O Reader → PointCloud → Filter Chain → I/O Writer → Output
                         ↓
                    KD-Tree (spatial index for kNN-based filters)
```

**Filter implementations:**
- **SOR**: Builds KD-Tree → kNN per point → compute mean distance → global μ±ασ threshold
- **Voxel Grid**: FNV-1a hash of quantized coords → accumulate per voxel → compute centroids
- **Pass-Through**: O(n) scan with axis-aligned min/max bounds, optional inversion
- **Moving Average**: KD-Tree kNN → average Z values of neighbors, edge preservation via distance threshold
- **Gaussian**: Radius search → Gaussian-weighted (exp(-d²/2σ²)) average of positions
- **Ground Plane**: RANSAC with configurable iterations, distance threshold, early termination

**Interop layer**: C API (`c_api.h`) with opaque handles, thread-local error storage, and DLL export macros.

### 2. ASP.NET Core API (`backend/api/`)

REST API that orchestrates the system and manages persistence.

**Service architecture:**
```
Controllers
    ↓ (DTOs)
Services
    ↓ (P/Invoke)         ↓ (EF Core)
C++ Module          PostgreSQL + PostGIS
                         ↓ (Redis)
                       Cache
```

**Key services:**
- `PointCloudService` — Upload handling (streaming to disk, metadata extraction), CRUD operations
- `ProcessingService` — Job creation, filter parameter serialization, C++ dispatch, SignalR progress
- `BenchmarkService` — Runs identical operations in C++ (P/Invoke) and C# (managed), compares results
- `CppInteropService` — P/Invoke declarations + managed wrappers for all C API functions
- `ProcessingBackgroundService` — Polls for pending jobs and processes them in the background

**Real-time communication:**
- SignalR hub at `/hubs/processing`
- Clients join a group per job ID
- Server pushes `ProgressUpdate(jobId, progress, status)` events

### 3. Next.js Frontend (`frontend/`)

App Router-based SPA with Three.js 3D rendering.

**State management** (Zustand):
```
Store
├── datasets[]        — All uploaded datasets
├── currentDataset    — Selected for viewing
├── previewData       — Downsampled positions & colors  
├── viewerSettings    — pointSize, colorMode, showGrid, etc.
├── processingJobs[]  — Active filter jobs
└── benchmarkResults  — C++ vs C# comparison data
```

**3D Rendering pipeline:**
```
API (base64 Float32Array) → decode → BufferGeometry
    → Custom ShaderMaterial (point size attenuation, circular discard)
    → Three.js Scene → WebGL
```

**Custom vertex shader** features:
- Size attenuation based on camera distance
- Maximum screen-space pixel limit
- Pass-through color to fragment shader

**Custom fragment shader** features:
- Circular point rendering (discard corners via distance-from-center)
- Per-fragment color from vertex colors

### 4. PostgreSQL + PostGIS (`database/`)

**Schema highlights:**
- `point_cloud_datasets` — Metadata with `geometry(PolygonZ, 4326)` bounds column + GIST index
- `processing_jobs` — Job queue with status, progress, timing, and parameters (JSONB)
- `performance_benchmarks` — C++/C# timing & memory with computed `speedup_factor` column
- Helper functions: `make_bounds_3d()`, `datasets_overlap()`

### 5. Redis Cache

- Caches processed dataset previews
- Key pattern: `preview:{datasetId}:{maxPoints}`
- TTL: configurable (default 1 hour)

## Data Flow

### Upload Flow
```
Browser → POST multipart/form-data → API → Stream to disk
    → Count points (read header) → Insert metadata to PostgreSQL
    → Return dataset ID → Frontend adds to sidebar
```

### Processing Flow
```
Browser → POST /process {filterType, params}
    → Create ProcessingJob (Pending) in DB
    → Background service picks up job
    → P/Invoke C++ → Load file → Apply filter → Save output
    → SignalR push progress updates
    → Update job status → Frontend updates UI
```

### Visualization Flow
```
Browser → GET /preview?maxPoints=100000
    → API loads file via C++ → Subsample
    → Return base64-encoded Float32Arrays (positions + colors)
    → Frontend decodes → Update Three.js BufferGeometry
    → Custom shader renders points
```

### Benchmark Flow
```
Browser → POST /benchmark/compare {filters}
    → For each filter:
        1. Run C++ via P/Invoke (with timing)
        2. Run C# implementation (with timing)
        3. Measure memory for both
        4. Store results in DB
    → Return comparison data
    → Frontend renders Recharts bar graphs
```

## Security Considerations

- File uploads limited to 500MB with format validation
- All file paths sanitized to prevent path traversal
- CORS configured for frontend origin only
- No authentication in demo (would add JWT/OAuth in production)

## Scalability Notes

- C++ module uses OpenMP for CPU parallelism on multi-core machines
- Streaming reader supports files >1GB without full memory load
- Voxel Grid and Pass-Through are O(n) — scale linearly
- KD-Tree operations are O(n·log n) build, O(k·log n) per query
- PostgreSQL with PostGIS handles spatial dataset indexing efficiently
