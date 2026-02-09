using PointCloudAPI.Data;
using PointCloudAPI.Interop;
using System.Diagnostics;
using System.Text.Json;

namespace PointCloudAPI.Services;

/// <summary>
/// Service for running and comparing C++ vs C# performance benchmarks.
/// </summary>
public class BenchmarkService
{
    private readonly PointCloudDbContext _db;
    private readonly CppInteropService _cpp;
    private readonly ILogger<BenchmarkService> _logger;

    public BenchmarkService(PointCloudDbContext db, CppInteropService cpp,
        ILogger<BenchmarkService> logger)
    {
        _db = db;
        _cpp = cpp;
        _logger = logger;
    }

    /// <summary>Run comparative benchmarks (C++ vs C#) on a dataset.</summary>
    public async Task<BenchmarkComparison> RunComparisonAsync(Guid datasetId)
    {
        var dataset = await _db.Datasets.FindAsync(datasetId)
            ?? throw new KeyNotFoundException($"Dataset {datasetId} not found");

        var results = new BenchmarkComparison
        {
            DatasetId = datasetId,
            DatasetName = dataset.Name,
            PointCount = dataset.PointCount,
            Operations = new List<OperationComparison>()
        };

        // VoxelGrid Benchmark
        var voxelResult = await BenchmarkVoxelGrid(dataset.FilePath, dataset.PointCount);
        results.Operations.Add(voxelResult);

        // SOR Benchmark (only on smaller datasets due to C# O(n^2))
        if (dataset.PointCount <= 50000)
        {
            var sorResult = await BenchmarkSOR(dataset.FilePath, dataset.PointCount);
            results.Operations.Add(sorResult);
        }

        // Store results
        foreach (var op in results.Operations)
        {
            _db.Benchmarks.Add(new PerformanceBenchmark
            {
                DatasetId = datasetId,
                Operation = op.Operation,
                PointCount = dataset.PointCount,
                CppTimeMs = (long)op.CppTimeMs,
                CsharpTimeMs = (long)op.CsharpTimeMs,
                SpeedupFactor = op.SpeedupFactor,
                MemoryCppMb = op.MemoryCppMb,
                MemoryCsharpMb = op.MemoryCsharpMb,
                CreatedAt = DateTime.UtcNow
            });
        }
        await _db.SaveChangesAsync();

        return results;
    }

    private async Task<OperationComparison> BenchmarkVoxelGrid(string filePath, long pointCount)
    {
        double cppTime = 0, csharpTime = 0;
        var tmpOutput = Path.GetTempFileName();

        // C++ benchmark
        if (_cpp.IsAvailable)
        {
            var (_, time) = _cpp.ApplyVoxelGrid(filePath, tmpOutput, 0.1);
            cppTime = time;
        }

        // C# benchmark - simple voxel grid
        var sw = Stopwatch.StartNew();
        var voxels = new Dictionary<(int, int, int), (double x, double y, double z, int count)>();
        double voxelSize = 0.1;
        
        using (var reader = new StreamReader(filePath))
        {
            bool headerDone = !filePath.EndsWith(".ply");
            string? line;
            while ((line = await reader.ReadLineAsync()) != null)
            {
                if (!headerDone) { if (line.Trim() == "end_header") headerDone = true; continue; }
                var parts = line.Split(' ');
                if (parts.Length >= 3 &&
                    double.TryParse(parts[0], out var x) &&
                    double.TryParse(parts[1], out var y) &&
                    double.TryParse(parts[2], out var z))
                {
                    var key = ((int)(x / voxelSize), (int)(y / voxelSize), (int)(z / voxelSize));
                    if (voxels.TryGetValue(key, out var v))
                        voxels[key] = (v.x + x, v.y + y, v.z + z, v.count + 1);
                    else
                        voxels[key] = (x, y, z, 1);
                }
            }
        }
        sw.Stop();
        csharpTime = sw.Elapsed.TotalMilliseconds;

        if (File.Exists(tmpOutput)) File.Delete(tmpOutput);

        return new OperationComparison
        {
            Operation = "Voxel Grid Downsampling",
            CppTimeMs = cppTime,
            CsharpTimeMs = csharpTime,
            SpeedupFactor = csharpTime > 0 ? csharpTime / Math.Max(cppTime, 0.001) : 0,
            PointCount = pointCount
        };
    }

    private async Task<OperationComparison> BenchmarkSOR(string filePath, long pointCount)
    {
        double cppTime = 0, csharpTime = 0;
        var tmpOutput = Path.GetTempFileName();

        if (_cpp.IsAvailable)
        {
            var (_, time) = _cpp.ApplySOR(filePath, tmpOutput, 20, 1.0);
            cppTime = time;
        }

        // C# SOR (simplified)
        var sw = Stopwatch.StartNew();
        var points = new List<(double x, double y, double z)>();
        using (var reader = new StreamReader(filePath))
        {
            bool headerDone = !filePath.EndsWith(".ply");
            string? line;
            while ((line = await reader.ReadLineAsync()) != null)
            {
                if (!headerDone) { if (line.Trim() == "end_header") headerDone = true; continue; }
                var parts = line.Split(' ');
                if (parts.Length >= 3 &&
                    double.TryParse(parts[0], out var x) &&
                    double.TryParse(parts[1], out var y) &&
                    double.TryParse(parts[2], out var z))
                    points.Add((x, y, z));
            }
        }

        // Brute-force kNN in C# (deliberately unoptimized for comparison)
        int k = 20;
        var meanDists = new double[points.Count];
        for (int i = 0; i < Math.Min(points.Count, 10000); i++)
        {
            var dists = new double[points.Count];
            for (int j = 0; j < points.Count; j++)
            {
                double dx = points[i].x - points[j].x;
                double dy = points[i].y - points[j].y;
                double dz = points[i].z - points[j].z;
                dists[j] = Math.Sqrt(dx * dx + dy * dy + dz * dz);
            }
            Array.Sort(dists);
            meanDists[i] = dists.Skip(1).Take(k).Average();
        }
        sw.Stop();
        csharpTime = sw.Elapsed.TotalMilliseconds;

        if (File.Exists(tmpOutput)) File.Delete(tmpOutput);

        return new OperationComparison
        {
            Operation = "Statistical Outlier Removal",
            CppTimeMs = cppTime,
            CsharpTimeMs = csharpTime,
            SpeedupFactor = csharpTime > 0 ? csharpTime / Math.Max(cppTime, 0.001) : 0,
            PointCount = pointCount
        };
    }
}

// DTOs
public class BenchmarkComparison
{
    public Guid DatasetId { get; set; }
    public string DatasetName { get; set; } = string.Empty;
    public long PointCount { get; set; }
    public List<OperationComparison> Operations { get; set; } = new();
}

public class OperationComparison
{
    public string Operation { get; set; } = string.Empty;
    public double CppTimeMs { get; set; }
    public double CsharpTimeMs { get; set; }
    public double SpeedupFactor { get; set; }
    public long PointCount { get; set; }
    public double? MemoryCppMb { get; set; }
    public double? MemoryCsharpMb { get; set; }
}
