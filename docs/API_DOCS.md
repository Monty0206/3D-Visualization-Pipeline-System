# API Documentation

## Base URL

```
http://localhost:5000/api
```

Interactive Swagger UI available at: `http://localhost:5000/swagger`

---

## Point Cloud Datasets

### Upload Dataset

```http
POST /api/pointclouds/upload
Content-Type: multipart/form-data
```

**Body:** Form-data with `file` field (PLY, XYZ, or PTS file, max 500MB)

**Response:** `201 Created`
```json
{
  "id": "a1b2c3d4-e5f6-7890-abcd-ef1234567890",
  "name": "construction_site.ply",
  "format": "PLY",
  "fileSize": 52428800,
  "pointCount": 500000,
  "uploadedAt": "2024-01-15T10:30:00Z"
}
```

### List Datasets

```http
GET /api/pointclouds
```

**Response:** `200 OK`
```json
[
  {
    "id": "a1b2c3d4-...",
    "name": "construction_site.ply",
    "format": "PLY",
    "fileSize": 52428800,
    "pointCount": 500000,
    "bounds": {
      "minX": -50.0, "maxX": 50.0,
      "minY": -50.0, "maxY": 50.0,
      "minZ": -5.0, "maxZ": 25.0
    },
    "uploadedAt": "2024-01-15T10:30:00Z"
  }
]
```

### Get Dataset Details

```http
GET /api/pointclouds/{id}
```

**Response:** `200 OK` — Same schema as list item with additional fields.

### Delete Dataset

```http
DELETE /api/pointclouds/{id}
```

**Response:** `204 No Content`

---

## Processing

### Start Processing Job

```http
POST /api/pointclouds/{id}/process
Content-Type: application/json
```

**Body:**
```json
{
  "filterType": "sor",
  "parameters": {
    "meanK": 50,
    "stddevThreshold": 1.0
  }
}
```

**Supported filter types and parameters:**

| Filter | Parameters |
|--------|-----------|
| `sor` | `meanK` (int), `stddevThreshold` (float) |
| `voxelGrid` | `leafSize` (float, meters) |
| `passThrough` | `axis` (string: x/y/z), `min` (float), `max` (float) |
| `movingAverage` | `windowSize` (int) |
| `gaussian` | `sigma` (float), `radius` (float, meters) |
| `groundPlane` | `distanceThreshold` (float), `maxIterations` (int) |

**Response:** `202 Accepted`
```json
{
  "jobId": "e5f6a7b8-...",
  "status": "Pending",
  "progress": 0
}
```

### Get Preview (Downsampled)

```http
GET /api/pointclouds/{id}/preview?maxPoints=100000
```

**Query Parameters:**
- `maxPoints` (optional, default: 100000) — Maximum points to return

**Response:** `200 OK`
```json
{
  "positions": "<base64-encoded Float32Array>",
  "colors": "<base64-encoded Float32Array>",
  "totalPoints": 100000,
  "subsamplingRatio": 0.2,
  "bounds": {
    "minX": -50.0, "maxX": 50.0,
    "minY": -50.0, "maxY": 50.0,
    "minZ": -5.0, "maxZ": 25.0
  }
}
```

**Note:** `positions` contains XYZ triplets as Float32 (12 bytes per point).  
`colors` contains RGB triplets as Float32 normalized to [0,1] (12 bytes per point).

### Download Processed File

```http
GET /api/pointclouds/{id}/download
```

**Response:** `200 OK` — File download (application/octet-stream)

---

## Benchmarks

### Run Benchmark Comparison

```http
POST /api/benchmark/compare
Content-Type: application/json
```

**Body:**
```json
{
  "datasetId": "a1b2c3d4-...",
  "filters": ["voxelGrid", "sor"]
}
```

**Response:** `200 OK`
```json
[
  {
    "filterType": "voxelGrid",
    "pointCount": 500000,
    "cppTimeMs": 45.2,
    "cppMemoryBytes": 8388608,
    "csharpTimeMs": 312.7,
    "csharpMemoryBytes": 41943040,
    "speedupFactor": 6.92
  }
]
```

---

## SignalR Hub

### Connection

```javascript
const connection = new signalR.HubConnectionBuilder()
  .withUrl("http://localhost:5000/hubs/processing")
  .build();
```

### Events

**Subscribe to job progress:**
```javascript
connection.invoke("JoinJobGroup", jobId);

connection.on("ProgressUpdate", (jobId, progress, status) => {
  console.log(`Job ${jobId}: ${progress}% — ${status}`);
});
```

| Event | Parameters | Description |
|-------|-----------|-------------|
| `ProgressUpdate` | `jobId`, `progress` (0-100), `status` | Processing progress update |

---

## Error Responses

All errors follow this format:

```json
{
  "error": "Description of the error",
  "statusCode": 400
}
```

| Status | Meaning |
|--------|---------|
| 400 | Bad request (invalid parameters) |
| 404 | Dataset or job not found |
| 413 | File too large (>500MB) |
| 415 | Unsupported file format |
| 500 | Internal server error |

## Health Check

```http
GET /health
```

**Response:** `200 OK` — `"Healthy"`
