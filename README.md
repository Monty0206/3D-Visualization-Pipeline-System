# 3D Point Cloud Visualization System

**Production-ready 3D point cloud visualization platform for construction and mining applications.**

Processes LiDAR/sensor data through a high-performance C++ pipeline, serves results via an ASP.NET Core API, and renders interactive 3D visualizations in a Next.js frontend using WebGL.

![Architecture](docs/architecture-diagram.png)

---

## Key Features

- **Real-time 3D Visualization** — WebGL-based renderer with custom shaders, handling millions of points at 60fps
- **Signal Processing Pipeline** — 6 filters: SOR, Voxel Grid, Pass-Through, Moving Average, Gaussian, RANSAC Ground Plane
- **C++ vs C# Benchmarking** — Side-by-side performance comparison with timing and memory metrics
- **Spatial Data Storage** — PostgreSQL 15 with PostGIS for 3D spatial queries and indexed bounding boxes
- **Real-time Updates** — SignalR WebSocket notifications for processing job progress
- **Docker Deployment** — Full containerized stack with docker-compose

## Tech Stack

| Layer | Technology |
|-------|-----------|
| **Frontend** | Next.js 14, TypeScript, Three.js (react-three-fiber), Zustand, Tailwind CSS, Recharts |
| **Backend API** | ASP.NET Core 8, Entity Framework Core 8, SignalR, Serilog, Swagger |
| **Processing** | C++20, OpenMP, KD-Tree spatial indexing, CMake build system |
| **Database** | PostgreSQL 15 + PostGIS 3.4 |
| **Cache** | Redis 7 |
| **Infrastructure** | Docker, Docker Compose, GitHub Actions CI/CD |

## Architecture

```
┌─────────────── Frontend (Next.js 14) ───────────────┐
│  Three.js Viewer  │  Filter Panel  │  Benchmark UI  │
└──────────────────────┬──────────────────────────────┘
                       │ REST + SignalR
┌──────────────────────▼──────────────────────────────┐
│              ASP.NET Core 8 API                      │
│  Controllers → Services → EF Core → PostgreSQL       │
│                    ↕ P/Invoke                         │
│            C++ Processing Module                     │
│  KD-Tree │ Filters │ I/O │ Benchmarks               │
└──────┬───────────────────────────────┬──────────────┘
       │                               │
  PostgreSQL 15                    Redis 7
  + PostGIS 3.4                   (Cache)
```

## Quick Start

### Prerequisites

- Docker & Docker Compose
- Git

### Run with Docker Compose

```bash
git clone https://github.com/yourusername/3d-pointcloud-viz.git
cd 3d-pointcloud-viz

# Copy environment config
cp .env.example .env

# Start all services
docker-compose up --build

# Access the application
# Frontend: http://localhost:3000
# API Swagger: http://localhost:5000/swagger
# API Health: http://localhost:5000/health
```

### Local Development

#### C++ Module

```bash
cd backend/cpp-module
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j$(nproc)
ctest --output-on-failure
```

#### ASP.NET Core API

```bash
cd backend/api
dotnet restore
dotnet run
```

#### Next.js Frontend

```bash
cd frontend
npm install
npm run dev
```

## Project Structure

```
3d-pointcloud-viz/
├── backend/
│   ├── cpp-module/          # C++20 processing library
│   │   ├── include/         # Public headers
│   │   ├── src/             # Implementation
│   │   │   ├── filters/     # Signal processing filters
│   │   │   └── io/          # PLY/XYZ readers & writers
│   │   ├── tests/           # Google Test suites
│   │   ├── CMakeLists.txt
│   │   └── Dockerfile
│   └── api/                 # ASP.NET Core 8 Web API
│       ├── Controllers/
│       ├── Services/
│       ├── Data/
│       ├── Hubs/
│       └── Dockerfile
├── frontend/                # Next.js 14 application
│   ├── src/
│   │   ├── app/             # App Router pages
│   │   ├── components/      # React components
│   │   │   ├── viewer/      # Three.js 3D viewer
│   │   │   ├── layout/      # Header, Sidebar
│   │   │   ├── panels/      # Filter, Stats, Benchmark
│   │   │   └── modals/      # Upload modal
│   │   ├── store/           # Zustand state management
│   │   └── lib/             # API client, utilities
│   └── Dockerfile
├── database/
│   └── migrations/          # PostgreSQL + PostGIS schemas
├── docs/                    # Documentation
├── scripts/                 # Utility scripts
├── docker-compose.yml
└── .github/workflows/       # CI/CD pipelines
```

## Signal Processing Filters

| Filter | Description | Complexity |
|--------|------------|-----------|
| **Statistical Outlier Removal** | KD-Tree kNN distance analysis with global σ thresholding | O(n·k·log n) |
| **Voxel Grid Downsampling** | FNV-1a spatial hashing with centroid computation | O(n) |
| **Pass-Through Filter** | Axis-aligned bounding box crop with inversion support | O(n) |
| **Moving Average** | kNN-based Z smoothing with edge preservation | O(n·k·log n) |
| **Gaussian Filter** | Distance-weighted kernel smoothing in 3D | O(n·k·log n) |
| **Ground Plane (RANSAC)** | Random sample consensus plane detection with early termination | O(n·iter) |

## API Endpoints

| Method | Endpoint | Description |
|--------|---------|-------------|
| POST | `/api/pointclouds/upload` | Upload PLY/XYZ file |
| GET | `/api/pointclouds` | List all datasets |
| GET | `/api/pointclouds/{id}` | Get dataset details |
| POST | `/api/pointclouds/{id}/process` | Start processing job |
| GET | `/api/pointclouds/{id}/preview` | Get downsampled preview |
| GET | `/api/pointclouds/{id}/download` | Download processed file |
| DELETE | `/api/pointclouds/{id}` | Delete dataset |
| POST | `/api/benchmark/compare` | Run C++ vs C# benchmark |

## Performance

Expected benchmarks on Intel Core i7-12700K, 32GB RAM:

| Filter | Points | C++ Time | C# Time | Speedup |
|--------|--------|----------|---------|---------|
| Voxel Grid | 500K | ~45ms | ~313ms | **6.9×** |
| SOR (k=50) | 500K | ~129ms | ~1847ms | **14.3×** |
| Voxel Grid | 1M | ~89ms | ~624ms | **7.0×** |
| Ground Plane | 500K | ~78ms | ~520ms | **6.7×** |

## License

MIT License - see [LICENSE](LICENSE) for details.
