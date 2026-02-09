using FluentAssertions;
using Microsoft.EntityFrameworkCore;
using PointCloudAPI.Data;
using Xunit;

namespace PointCloudAPI.Tests;

/// <summary>
/// Tests for EF Core model configuration and entity relationships.
/// Validates the DbContext model builder setup.
/// </summary>
public class DbContextTests : IDisposable
{
    private readonly PointCloudDbContext _db;

    public DbContextTests()
    {
        var options = new DbContextOptionsBuilder<PointCloudDbContext>()
            .UseInMemoryDatabase(databaseName: Guid.NewGuid().ToString())
            .Options;
        _db = new PointCloudDbContext(options);
    }

    public void Dispose() => _db.Dispose();

    [Fact]
    public async Task CanCreateAndReadDataset()
    {
        var id = Guid.NewGuid();
        _db.Datasets.Add(new PointCloudDataset
        {
            Id = id,
            Name = "Test Cloud",
            FilePath = "/test.ply",
            FileSizeBytes = 1024,
            PointCount = 500,
            Status = "uploaded",
            CreatedAt = DateTime.UtcNow,
            UpdatedAt = DateTime.UtcNow,
        });
        await _db.SaveChangesAsync();

        var dataset = await _db.Datasets.FindAsync(id);

        dataset.Should().NotBeNull();
        dataset!.Name.Should().Be("Test Cloud");
        dataset.PointCount.Should().Be(500);
    }

    [Fact]
    public async Task ProcessingJob_CascadesOnDatasetDelete()
    {
        var datasetId = Guid.NewGuid();
        var jobId = Guid.NewGuid();

        _db.Datasets.Add(new PointCloudDataset
        {
            Id = datasetId, Name = "Cascade Test", FilePath = "/c.ply",
            Status = "uploaded", CreatedAt = DateTime.UtcNow, UpdatedAt = DateTime.UtcNow,
        });
        _db.ProcessingJobs.Add(new ProcessingJob
        {
            Id = jobId, DatasetId = datasetId, JobType = "sor",
            Status = "pending", CreatedAt = DateTime.UtcNow,
        });
        await _db.SaveChangesAsync();

        // Delete dataset
        var dataset = await _db.Datasets.FindAsync(datasetId);
        _db.Datasets.Remove(dataset!);
        await _db.SaveChangesAsync();

        // Job should be cascade-deleted
        var job = await _db.ProcessingJobs.FindAsync(jobId);
        job.Should().BeNull();
    }

    [Fact]
    public async Task Benchmark_CanBePersisted()
    {
        var datasetId = Guid.NewGuid();
        _db.Datasets.Add(new PointCloudDataset
        {
            Id = datasetId, Name = "Bench", FilePath = "/b.ply",
            Status = "uploaded", CreatedAt = DateTime.UtcNow, UpdatedAt = DateTime.UtcNow,
        });

        var benchId = Guid.NewGuid();
        _db.Benchmarks.Add(new PerformanceBenchmark
        {
            Id = benchId, DatasetId = datasetId, Operation = "VoxelGrid",
            PointCount = 1000, CppTimeMs = 10, CsharpTimeMs = 150,
            SpeedupFactor = 15.0, CreatedAt = DateTime.UtcNow,
        });
        await _db.SaveChangesAsync();

        var bench = await _db.Benchmarks.FindAsync(benchId);
        bench.Should().NotBeNull();
        bench!.SpeedupFactor.Should().Be(15.0);
    }
}
