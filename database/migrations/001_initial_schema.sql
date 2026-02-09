-- ============================================================
-- 001_initial_schema.sql
-- 3D Point Cloud Visualization System - Database Initialization
-- PostgreSQL 15+ with PostGIS
-- ============================================================

-- Enable extensions
CREATE EXTENSION IF NOT EXISTS postgis;
CREATE EXTENSION IF NOT EXISTS "uuid-ossp";

-- ============================================================
-- Point Cloud Datasets
-- ============================================================
CREATE TABLE point_cloud_datasets (
    id              UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    name            VARCHAR(255) NOT NULL,
    description     TEXT,
    file_path       VARCHAR(1024) NOT NULL,
    file_size       BIGINT NOT NULL DEFAULT 0,
    format          VARCHAR(10) NOT NULL CHECK (format IN ('PLY', 'XYZ', 'PTS', 'LAS')),
    point_count     BIGINT NOT NULL DEFAULT 0,
    
    -- Bounding box stored as PostGIS 3D geometry
    bounds          geometry(PolygonZ, 4326),
    
    -- Scalar value ranges for filtering
    min_x           DOUBLE PRECISION,
    max_x           DOUBLE PRECISION,
    min_y           DOUBLE PRECISION,
    max_y           DOUBLE PRECISION,
    min_z           DOUBLE PRECISION,
    max_z           DOUBLE PRECISION,
    
    -- Metadata
    has_colors      BOOLEAN NOT NULL DEFAULT FALSE,
    has_normals     BOOLEAN NOT NULL DEFAULT FALSE,
    has_intensity   BOOLEAN NOT NULL DEFAULT FALSE,
    coordinate_system VARCHAR(50),
    
    -- Timestamps
    uploaded_at     TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    processed_at    TIMESTAMPTZ,
    updated_at      TIMESTAMPTZ NOT NULL DEFAULT NOW()
);

-- Spatial index for bounding box queries
CREATE INDEX idx_datasets_bounds ON point_cloud_datasets USING GIST (bounds);

-- Index for listing/filtering
CREATE INDEX idx_datasets_uploaded_at ON point_cloud_datasets (uploaded_at DESC);
CREATE INDEX idx_datasets_format ON point_cloud_datasets (format);
CREATE INDEX idx_datasets_point_count ON point_cloud_datasets (point_count);

-- ============================================================
-- Processing Jobs
-- ============================================================
CREATE TABLE processing_jobs (
    id              UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    dataset_id      UUID NOT NULL REFERENCES point_cloud_datasets(id) ON DELETE CASCADE,
    
    -- Job info
    filter_type     VARCHAR(50) NOT NULL,
    parameters      JSONB NOT NULL DEFAULT '{}',
    status          VARCHAR(20) NOT NULL DEFAULT 'Pending' 
                    CHECK (status IN ('Pending', 'Processing', 'Completed', 'Failed')),
    progress        INTEGER NOT NULL DEFAULT 0 CHECK (progress >= 0 AND progress <= 100),
    
    -- Results
    output_path     VARCHAR(1024),
    output_point_count BIGINT,
    error_message   TEXT,
    
    -- Timing
    processing_time_ms DOUBLE PRECISION,
    
    -- Timestamps
    created_at      TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    started_at      TIMESTAMPTZ,
    completed_at    TIMESTAMPTZ
);

CREATE INDEX idx_jobs_dataset_id ON processing_jobs (dataset_id);
CREATE INDEX idx_jobs_status ON processing_jobs (status);
CREATE INDEX idx_jobs_created_at ON processing_jobs (created_at DESC);

-- ============================================================
-- Performance Benchmarks
-- ============================================================
CREATE TABLE performance_benchmarks (
    id                  UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    dataset_id          UUID NOT NULL REFERENCES point_cloud_datasets(id) ON DELETE CASCADE,
    
    -- Benchmark info
    filter_type         VARCHAR(50) NOT NULL,
    point_count         BIGINT NOT NULL,
    
    -- C++ native performance
    cpp_time_ms         DOUBLE PRECISION NOT NULL,
    cpp_memory_bytes    BIGINT NOT NULL DEFAULT 0,
    
    -- C# managed performance
    csharp_time_ms      DOUBLE PRECISION NOT NULL,
    csharp_memory_bytes BIGINT NOT NULL DEFAULT 0,
    
    -- Derived
    speedup_factor      DOUBLE PRECISION GENERATED ALWAYS AS (
        CASE WHEN cpp_time_ms > 0 THEN csharp_time_ms / cpp_time_ms ELSE 0 END
    ) STORED,
    
    -- Environment
    cpu_info            VARCHAR(255),
    thread_count        INTEGER,
    
    -- Timestamps
    created_at          TIMESTAMPTZ NOT NULL DEFAULT NOW()
);

CREATE INDEX idx_benchmarks_dataset_id ON performance_benchmarks (dataset_id);
CREATE INDEX idx_benchmarks_filter_type ON performance_benchmarks (filter_type);

-- ============================================================
-- Trigger: auto-update updated_at
-- ============================================================
CREATE OR REPLACE FUNCTION update_updated_at_column()
RETURNS TRIGGER AS $$
BEGIN
    NEW.updated_at = NOW();
    RETURN NEW;
END;
$$ LANGUAGE plpgsql;

CREATE TRIGGER trigger_datasets_updated_at
    BEFORE UPDATE ON point_cloud_datasets
    FOR EACH ROW
    EXECUTE FUNCTION update_updated_at_column();

-- ============================================================
-- Helper functions
-- ============================================================

-- Function to create 3D bounding box geometry from min/max coords
CREATE OR REPLACE FUNCTION make_bounds_3d(
    min_x DOUBLE PRECISION, min_y DOUBLE PRECISION, min_z DOUBLE PRECISION,
    max_x DOUBLE PRECISION, max_y DOUBLE PRECISION, max_z DOUBLE PRECISION
) RETURNS geometry AS $$
BEGIN
    RETURN ST_SetSRID(
        ST_MakePolygon(
            ST_MakeLine(ARRAY[
                ST_MakePoint(min_x, min_y, min_z),
                ST_MakePoint(max_x, min_y, min_z),
                ST_MakePoint(max_x, max_y, max_z),
                ST_MakePoint(min_x, max_y, max_z),
                ST_MakePoint(min_x, min_y, min_z)
            ])
        ),
        4326
    );
END;
$$ LANGUAGE plpgsql IMMUTABLE;

-- Function to check if two datasets overlap spatially
CREATE OR REPLACE FUNCTION datasets_overlap(id1 UUID, id2 UUID)
RETURNS BOOLEAN AS $$
    SELECT ST_Intersects(a.bounds, b.bounds)
    FROM point_cloud_datasets a, point_cloud_datasets b
    WHERE a.id = id1 AND b.id = id2;
$$ LANGUAGE sql STABLE;

-- ============================================================
-- Sample query: find datasets within a geographic region
-- ============================================================
-- SELECT * FROM point_cloud_datasets
-- WHERE ST_Intersects(bounds, ST_MakeEnvelope(-122.5, 37.5, -122.0, 38.0, 4326));
