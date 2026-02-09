-- ============================================================
-- 002_seed_data.sql
-- Insert test/demo seed data
-- ============================================================

-- Insert sample datasets (metadata only - no actual files)
INSERT INTO point_cloud_datasets (id, name, description, file_path, file_size, format, point_count,
    min_x, max_x, min_y, max_y, min_z, max_z, has_colors, has_normals, has_intensity)
VALUES
    (
        'a1b2c3d4-e5f6-7890-abcd-ef1234567890',
        'Construction Site Alpha',
        'Sample construction site scan with building foundations and excavation areas',
        '/data/uploads/construction_site_alpha.ply',
        52428800,  -- 50MB
        'PLY',
        500000,
        -50.0, 50.0, -50.0, 50.0, -5.0, 25.0,
        TRUE, TRUE, FALSE
    ),
    (
        'b2c3d4e5-f6a7-8901-bcde-f12345678901',
        'Mining Excavation Zone B',
        'Open-pit mining scan with terrain classification data',
        '/data/uploads/mining_zone_b.ply',
        104857600,  -- 100MB
        'PLY',
        1000000,
        -200.0, 200.0, -200.0, 200.0, -80.0, 40.0,
        TRUE, FALSE, TRUE
    ),
    (
        'c3d4e5f6-a7b8-9012-cdef-123456789012',
        'Small Test Set',
        'Small point cloud for integration testing',
        '/data/uploads/test_small.xyz',
        102400,  -- 100KB
        'XYZ',
        10000,
        -5.0, 5.0, -5.0, 5.0, 0.0, 3.0,
        TRUE, FALSE, FALSE
    );

-- Update bounds geometry from scalar values
UPDATE point_cloud_datasets
SET bounds = make_bounds_3d(min_x, min_y, min_z, max_x, max_y, max_z)
WHERE bounds IS NULL AND min_x IS NOT NULL;

-- Insert sample benchmark results
INSERT INTO performance_benchmarks (dataset_id, filter_type, point_count,
    cpp_time_ms, cpp_memory_bytes, csharp_time_ms, csharp_memory_bytes,
    cpu_info, thread_count)
VALUES
    (
        'a1b2c3d4-e5f6-7890-abcd-ef1234567890',
        'VoxelGrid',
        500000,
        45.2, 8388608,
        312.7, 41943040,
        'Intel Core i7-12700K',
        8
    ),
    (
        'a1b2c3d4-e5f6-7890-abcd-ef1234567890',
        'SOR',
        500000,
        128.5, 12582912,
        1847.3, 67108864,
        'Intel Core i7-12700K',
        8
    ),
    (
        'b2c3d4e5-f6a7-8901-bcde-f12345678901',
        'VoxelGrid',
        1000000,
        89.1, 16777216,
        623.8, 83886080,
        'Intel Core i7-12700K',
        8
    );
