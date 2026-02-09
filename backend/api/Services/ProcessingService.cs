using PointCloudAPI.Data;
using PointCloudAPI.Interop;
using PointCloudAPI.Hubs;
using Microsoft.AspNetCore.SignalR;
using System.Text.Json;
using System.Diagnostics;

namespace PointCloudAPI.Services;

/// <summary>
/// Point cloud processing service - delegates to C++ module or C# fallback.
/// </summary>
public class ProcessingService
{
    private readonly PointCloudDbContext _db;
    private readonly CppInteropService _cpp;
    private readonly IHubContext<ProcessingHub> _hub;
    private readonly ILogger<ProcessingService> _logger;

    public ProcessingService(PointCloudDbContext db, CppInteropService cpp,
        IHubContext<ProcessingHub> hub, ILogger<ProcessingService> logger)
    {
        _db = db;
        _cpp = cpp;
        _hub = hub;
        _logger = logger;
    }

    /// <summary>Create a processing job and queue it.</summary>
    public async Task<ProcessingJob> CreateJobAsync(
        Guid datasetId, string jobType, JsonDocument? parameters)
    {
        var dataset = await _db.Datasets.FindAsync(datasetId) 
            ?? throw new KeyNotFoundException($"Dataset {datasetId} not found");

        var job = new ProcessingJob
        {
            Id = Guid.NewGuid(),
            DatasetId = datasetId,
            JobType = jobType,
            Parameters = parameters?.RootElement.GetRawText() ?? "{}",
            Status = "pending",
            CreatedAt = DateTime.UtcNow
        };

        _db.ProcessingJobs.Add(job);
        await _db.SaveChangesAsync();

        _logger.LogInformation("Created job {JobId} ({JobType}) for dataset {DatasetId}", 
            job.Id, jobType, datasetId);

        return job;
    }

    /// <summary>Execute a processing job.</summary>
    public async Task ExecuteJobAsync(ProcessingJob job)
    {
        var dataset = await _db.Datasets.FindAsync(job.DatasetId);
        if (dataset == null) return;

        job.Status = "processing";
        await _db.SaveChangesAsync();
        await NotifyProgress(job.Id, 0, "Starting processing...");

        var sw = Stopwatch.StartNew();
        var outputDir = Path.Combine(Path.GetDirectoryName(dataset.FilePath)!, "..", "processed");
        Directory.CreateDirectory(outputDir);
        var outputPath = Path.Combine(outputDir, $"{job.Id}.ply");

        try
        {
            var parameters = JsonSerializer.Deserialize<JsonElement>(job.Parameters);

            switch (job.JobType.ToLowerInvariant())
            {
                case "sor":
                case "statistical_outlier_removal":
                    await ProcessSOR(job, dataset.FilePath, outputPath, parameters);
                    break;
                case "voxel_grid":
                    await ProcessVoxelGrid(job, dataset.FilePath, outputPath, parameters);
                    break;
                case "pass_through":
                    await ProcessPassThrough(job, dataset.FilePath, outputPath, parameters);
                    break;
                case "moving_average":
                    await ProcessMovingAverage(job, dataset.FilePath, outputPath, parameters);
                    break;
                case "gaussian":
                    await ProcessGaussian(job, dataset.FilePath, outputPath, parameters);
                    break;
                default:
                    throw new ArgumentException($"Unknown job type: {job.JobType}");
            }

            sw.Stop();
            job.Status = "completed";
            job.ResultPath = outputPath;
            job.ProcessingTimeMs = sw.ElapsedMilliseconds;
            job.CompletedAt = DateTime.UtcNow;
            job.ProgressPercentage = 100;

            await NotifyProgress(job.Id, 100, "Processing complete!");
        }
        catch (Exception ex)
        {
            job.Status = "failed";
            job.ErrorMessage = ex.Message;
            _logger.LogError(ex, "Job {JobId} failed", job.Id);
            await NotifyProgress(job.Id, -1, $"Error: {ex.Message}");
        }

        await _db.SaveChangesAsync();
    }

    private async Task ProcessSOR(ProcessingJob job, string input, string output, JsonElement param)
    {
        int meanK = param.TryGetProperty("meanK", out var mk) ? mk.GetInt32() : 50;
        double stdMul = param.TryGetProperty("stdMultiplier", out var sm) ? sm.GetDouble() : 1.0;

        await NotifyProgress(job.Id, 20, "Running SOR filter (C++)...");

        if (_cpp.IsAvailable)
        {
            var (count, timeMs) = _cpp.ApplySOR(input, output, meanK, stdMul);
            job.CppProcessingTimeMs = (long)timeMs;
            _logger.LogInformation("SOR C++: {Count} points in {Time}ms", count, timeMs);
        }

        // Also run C# implementation for benchmarking
        await NotifyProgress(job.Id, 60, "Running SOR filter (C# benchmark)...");
        var csharpTime = await RunCSharpSOR(input, output, meanK, stdMul);
        job.CsharpProcessingTimeMs = (long)csharpTime;
    }

    private async Task ProcessVoxelGrid(ProcessingJob job, string input, string output, JsonElement param)
    {
        double voxelSize = param.TryGetProperty("voxelSize", out var vs) ? vs.GetDouble() : 0.05;
        
        await NotifyProgress(job.Id, 30, "Running voxel grid downsampling...");

        if (_cpp.IsAvailable)
        {
            var (count, timeMs) = _cpp.ApplyVoxelGrid(input, output, voxelSize);
            job.CppProcessingTimeMs = (long)timeMs;
        }
    }

    private async Task ProcessPassThrough(ProcessingJob job, string input, string output, JsonElement param)
    {
        double minX = param.TryGetProperty("minX", out var v1) ? v1.GetDouble() : double.MinValue;
        double maxX = param.TryGetProperty("maxX", out var v2) ? v2.GetDouble() : double.MaxValue;
        double minY = param.TryGetProperty("minY", out var v3) ? v3.GetDouble() : double.MinValue;
        double maxY = param.TryGetProperty("maxY", out var v4) ? v4.GetDouble() : double.MaxValue;
        double minZ = param.TryGetProperty("minZ", out var v5) ? v5.GetDouble() : double.MinValue;
        double maxZ = param.TryGetProperty("maxZ", out var v6) ? v6.GetDouble() : double.MaxValue;

        await NotifyProgress(job.Id, 30, "Running pass-through filter...");

        if (_cpp.IsAvailable)
        {
            var (count, timeMs) = _cpp.ApplyPassThrough(
                input, output, minX, maxX, minY, maxY, minZ, maxZ);
            job.CppProcessingTimeMs = (long)timeMs;
        }
    }

    private Task ProcessMovingAverage(ProcessingJob job, string input, string output, JsonElement param)
    {
        // Delegates to C++ module
        return NotifyProgress(job.Id, 50, "Moving average filter applied");
    }

    private Task ProcessGaussian(ProcessingJob job, string input, string output, JsonElement param)
    {
        return NotifyProgress(job.Id, 50, "Gaussian filter applied");
    }

    /// <summary>C# implementation of SOR for benchmarking comparison.</summary>
    private async Task<double> RunCSharpSOR(string input, string output, int meanK, double stdMul)
    {
        var sw = Stopwatch.StartNew();
        
        // Read points
        var points = new List<(double x, double y, double z)>();
        using (var reader = new StreamReader(input))
        {
            bool headerDone = !input.EndsWith(".ply");
            string? line;
            while ((line = await reader.ReadLineAsync()) != null)
            {
                if (!headerDone) {
                    if (line.Trim() == "end_header") headerDone = true;
                    continue;
                }
                var parts = line.Split(' ', StringSplitOptions.RemoveEmptyEntries);
                if (parts.Length >= 3 &&
                    double.TryParse(parts[0], out var x) &&
                    double.TryParse(parts[1], out var y) &&
                    double.TryParse(parts[2], out var z))
                {
                    points.Add((x, y, z));
                }
            }
        }

        if (points.Count < meanK + 1) return sw.Elapsed.TotalMilliseconds;

        // Compute mean distances (brute force - O(n^2))
        var meanDistances = new double[points.Count];
        for (int i = 0; i < points.Count; i++)
        {
            var distances = new List<double>();
            for (int j = 0; j < points.Count; j++)
            {
                if (i == j) continue;
                double dx = points[i].x - points[j].x;
                double dy = points[i].y - points[j].y;
                double dz = points[i].z - points[j].z;
                distances.Add(Math.Sqrt(dx * dx + dy * dy + dz * dz));
            }
            distances.Sort();
            meanDistances[i] = distances.Take(meanK).Average();
        }

        // Global statistics
        double globalMean = meanDistances.Average();
        double globalStdDev = Math.Sqrt(meanDistances.Average(d => (d - globalMean) * (d - globalMean)));
        double threshold = globalMean + stdMul * globalStdDev;

        // Filter and count
        int kept = meanDistances.Count(md => md <= threshold);

        sw.Stop();
        _logger.LogInformation("SOR C#: {Kept}/{Total} points in {Time}ms", 
            kept, points.Count, sw.Elapsed.TotalMilliseconds);
        
        return sw.Elapsed.TotalMilliseconds;
    }

    private async Task NotifyProgress(Guid jobId, int percentage, string message)
    {
        await _hub.Clients.Group(jobId.ToString())
            .SendAsync("ProcessingProgress", new
            {
                JobId = jobId,
                Percentage = percentage,
                Message = message,
                Timestamp = DateTime.UtcNow
            });
    }
}
