using FluentAssertions;
using Microsoft.EntityFrameworkCore;
using Microsoft.Extensions.Configuration;
using Microsoft.Extensions.Logging;
using Moq;
using PointCloudAPI.Data;
using PointCloudAPI.Services;
using Xunit;

namespace PointCloudAPI.Tests;

/// <summary>
/// Unit tests for PointCloudService — dataset CRUD operations.
/// Uses EF Core InMemory provider for isolation.
/// </summary>
public class PointCloudServiceTests : IDisposable
{
    private readonly PointCloudDbContext _db;
    private readonly PointCloudService _service;
    private readonly string _tempDir;

    public PointCloudServiceTests()
    {
        var options = new DbContextOptionsBuilder<PointCloudDbContext>()
            .UseInMemoryDatabase(databaseName: Guid.NewGuid().ToString())
            .Options;

        _db = new PointCloudDbContext(options);
        _tempDir = Path.Combine(Path.GetTempPath(), $"pcl_test_{Guid.NewGuid():N}");
        Directory.CreateDirectory(_tempDir);

        var config = new ConfigurationBuilder()
            .AddInMemoryCollection(new Dictionary<string, string?>
            {
                ["Storage:DataPath"] = _tempDir
            })
            .Build();

        var logger = Mock.Of<ILogger<PointCloudService>>();
        _service = new PointCloudService(_db, config, logger);
    }

    public void Dispose()
    {
        _db.Dispose();
        if (Directory.Exists(_tempDir))
            Directory.Delete(_tempDir, recursive: true);
    }

    [Fact]
    public async Task UploadAsync_CreatesDatasetRecord()
    {
        // Arrange: create a minimal PLY file
        var plyContent = """
            ply
            format ascii 1.0
            element vertex 3
            property float x
            property float y
            property float z
            end_header
            1.0 2.0 3.0
            4.0 5.0 6.0
            7.0 8.0 9.0
            """;
        var stream = new MemoryStream(System.Text.Encoding.UTF8.GetBytes(plyContent));

        // Act
        var result = await _service.UploadAsync(stream, "test.ply", plyContent.Length);

        // Assert
        result.Should().NotBeNull();
        result.Name.Should().Be("test.ply");
        result.PointCount.Should().Be(3);
        result.Status.Should().Be("uploaded");
        result.Id.Should().NotBeEmpty();

        // Verify persisted in DB
        var fromDb = await _db.Datasets.FindAsync(result.Id);
        fromDb.Should().NotBeNull();
        fromDb!.Name.Should().Be("test.ply");
    }

    [Fact]
    public async Task UploadAsync_XYZ_CountsPoints()
    {
        var xyzContent = "1.0 2.0 3.0\n4.0 5.0 6.0\n# comment\n7.0 8.0 9.0\n10.0 11.0 12.0\n";
        var stream = new MemoryStream(System.Text.Encoding.UTF8.GetBytes(xyzContent));

        var result = await _service.UploadAsync(stream, "test.xyz", xyzContent.Length);

        result.PointCount.Should().Be(4);
    }

    [Fact]
    public async Task ListAsync_ReturnsAllDatasets()
    {
        // Seed
        _db.Datasets.Add(new PointCloudDataset
        {
            Id = Guid.NewGuid(), Name = "A", FilePath = "/a.ply",
            Status = "uploaded", CreatedAt = DateTime.UtcNow, UpdatedAt = DateTime.UtcNow,
        });
        _db.Datasets.Add(new PointCloudDataset
        {
            Id = Guid.NewGuid(), Name = "B", FilePath = "/b.ply",
            Status = "uploaded", CreatedAt = DateTime.UtcNow, UpdatedAt = DateTime.UtcNow,
        });
        await _db.SaveChangesAsync();

        var list = await _service.ListAsync();

        list.Should().HaveCount(2);
        list.Select(d => d.Name).Should().Contain(new[] { "A", "B" });
    }

    [Fact]
    public async Task ListAsync_FiltersByStatus()
    {
        _db.Datasets.Add(new PointCloudDataset
        {
            Id = Guid.NewGuid(), Name = "Uploaded", FilePath = "/u.ply",
            Status = "uploaded", CreatedAt = DateTime.UtcNow, UpdatedAt = DateTime.UtcNow,
        });
        _db.Datasets.Add(new PointCloudDataset
        {
            Id = Guid.NewGuid(), Name = "Processed", FilePath = "/p.ply",
            Status = "processed", CreatedAt = DateTime.UtcNow, UpdatedAt = DateTime.UtcNow,
        });
        await _db.SaveChangesAsync();

        var list = await _service.ListAsync("processed");

        list.Should().HaveCount(1);
        list[0].Name.Should().Be("Processed");
    }

    [Fact]
    public async Task DeleteAsync_RemovesFromDb()
    {
        var id = Guid.NewGuid();
        var path = Path.Combine(_tempDir, "delete_me.ply");
        await File.WriteAllTextAsync(path, "dummy");

        _db.Datasets.Add(new PointCloudDataset
        {
            Id = id, Name = "ToDelete", FilePath = path,
            Status = "uploaded", CreatedAt = DateTime.UtcNow, UpdatedAt = DateTime.UtcNow,
        });
        await _db.SaveChangesAsync();

        var result = await _service.DeleteAsync(id);

        result.Should().BeTrue();
        (await _db.Datasets.FindAsync(id)).Should().BeNull();
        File.Exists(path).Should().BeFalse();
    }

    [Fact]
    public async Task DeleteAsync_ReturnsForMissingDataset()
    {
        var result = await _service.DeleteAsync(Guid.NewGuid());
        result.Should().BeFalse();
    }

    [Fact]
    public async Task GetByIdAsync_ReturnsWithJobs()
    {
        var id = Guid.NewGuid();
        _db.Datasets.Add(new PointCloudDataset
        {
            Id = id, Name = "WithJobs", FilePath = "/wj.ply",
            Status = "uploaded", CreatedAt = DateTime.UtcNow, UpdatedAt = DateTime.UtcNow,
        });
        _db.ProcessingJobs.Add(new ProcessingJob
        {
            Id = Guid.NewGuid(), DatasetId = id, JobType = "sor",
            Status = "completed", CreatedAt = DateTime.UtcNow,
        });
        await _db.SaveChangesAsync();

        var result = await _service.GetByIdAsync(id);

        result.Should().NotBeNull();
        result!.Jobs.Should().HaveCount(1);
    }
}
