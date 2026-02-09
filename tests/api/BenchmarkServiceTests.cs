using FluentAssertions;
using Microsoft.EntityFrameworkCore;
using Microsoft.Extensions.Configuration;
using Microsoft.Extensions.Logging;
using Moq;
using PointCloudAPI.Data;
using PointCloudAPI.Interop;
using PointCloudAPI.Services;
using Xunit;

namespace PointCloudAPI.Tests;

/// <summary>
/// Unit tests for BenchmarkService — verifies C# fallback benchmarks work
/// without the C++ module being available.
/// </summary>
public class BenchmarkServiceTests : IDisposable
{
    private readonly PointCloudDbContext _db;
    private readonly string _tempDir;

    public BenchmarkServiceTests()
    {
        var options = new DbContextOptionsBuilder<PointCloudDbContext>()
            .UseInMemoryDatabase(databaseName: Guid.NewGuid().ToString())
            .Options;
        _db = new PointCloudDbContext(options);

        _tempDir = Path.Combine(Path.GetTempPath(), $"pcl_bench_{Guid.NewGuid():N}");
        Directory.CreateDirectory(_tempDir);
    }

    public void Dispose()
    {
        _db.Dispose();
        if (Directory.Exists(_tempDir))
            Directory.Delete(_tempDir, recursive: true);
    }

    [Fact]
    public async Task RunComparisonAsync_ThrowsForMissingDataset()
    {
        // Arrange — no C++ module, so we pass a mock that's "unavailable"
        var cppMock = CreateUnavailableCppMock();
        var logger = Mock.Of<ILogger<BenchmarkService>>();
        var service = new BenchmarkService(_db, cppMock, logger);

        // Act & Assert
        await Assert.ThrowsAsync<KeyNotFoundException>(
            () => service.RunComparisonAsync(Guid.NewGuid()));
    }

    [Fact]
    public async Task RunComparisonAsync_ReturnsVoxelGridResult()
    {
        // Arrange: seed a small test file
        var id = Guid.NewGuid();
        var filePath = Path.Combine(_tempDir, "bench_test.xyz");
        var lines = new List<string>();
        var rng = new Random(42);
        for (int i = 0; i < 100; i++)
            lines.Add($"{rng.NextDouble() * 10:F3} {rng.NextDouble() * 10:F3} {rng.NextDouble() * 10:F3}");
        await File.WriteAllLinesAsync(filePath, lines);

        _db.Datasets.Add(new PointCloudDataset
        {
            Id = id, Name = "BenchTest", FilePath = filePath,
            PointCount = 100, Status = "uploaded",
            CreatedAt = DateTime.UtcNow, UpdatedAt = DateTime.UtcNow,
        });
        await _db.SaveChangesAsync();

        var cppMock = CreateUnavailableCppMock();
        var logger = Mock.Of<ILogger<BenchmarkService>>();
        var service = new BenchmarkService(_db, cppMock, logger);

        // Act
        var result = await service.RunComparisonAsync(id);

        // Assert
        result.Should().NotBeNull();
        result.DatasetName.Should().Be("BenchTest");
        result.Operations.Should().NotBeEmpty();
        result.Operations.Should().Contain(o => o.Operation == "Voxel Grid Downsampling");

        // C++ should be 0 (unavailable), C# should have run
        var voxel = result.Operations.First(o => o.Operation == "Voxel Grid Downsampling");
        voxel.CppTimeMs.Should().Be(0);
        voxel.CsharpTimeMs.Should().BeGreaterThan(0);
    }

    /// <summary>
    /// Creates a CppInteropService that reports IsAvailable = false.
    /// Since the constructor tries DllImport and catches DllNotFoundException,
    /// we use a real instance which will gracefully degrade on Windows/test.
    /// </summary>
    private CppInteropService CreateUnavailableCppMock()
    {
        var configMock = new Mock<IConfiguration>();
        var sectionMock = new Mock<IConfigurationSection>();
        sectionMock.Setup(s => s.Value).Returns("nonexistent_library");
        configMock.Setup(c => c.GetSection("CppModule:LibraryPath")).Returns(sectionMock.Object);
        
        var logger = Mock.Of<ILogger<CppInteropService>>();
        return new CppInteropService(configMock.Object, logger);
    }
}
