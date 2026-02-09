using PointCloudAPI.Data;
using Microsoft.EntityFrameworkCore;
using NetTopologySuite.Geometries;

namespace PointCloudAPI.Services;

/// <summary>
/// Service for managing point cloud datasets (CRUD operations).
/// </summary>
public class PointCloudService
{
    private readonly PointCloudDbContext _db;
    private readonly IConfiguration _config;
    private readonly ILogger<PointCloudService> _logger;

    public PointCloudService(PointCloudDbContext db, IConfiguration config,
        ILogger<PointCloudService> logger)
    {
        _db = db;
        _config = config;
        _logger = logger;
    }

    /// <summary>Upload and register a new point cloud dataset.</summary>
    public async Task<PointCloudDataset> UploadAsync(
        Stream fileStream, string fileName, long fileSize)
    {
        var dataPath = _config.GetValue<string>("Storage:DataPath") ?? "/app/data";
        var uploadsDir = Path.Combine(dataPath, "uploads");
        Directory.CreateDirectory(uploadsDir);

        var id = Guid.NewGuid();
        var ext = Path.GetExtension(fileName).ToLowerInvariant();
        var storedPath = Path.Combine(uploadsDir, $"{id}{ext}");

        // Save file to disk
        await using var fs = new FileStream(storedPath, FileMode.Create);
        await fileStream.CopyToAsync(fs);

        // Count points (quick scan)
        long pointCount = await CountPointsAsync(storedPath, ext);

        var dataset = new PointCloudDataset
        {
            Id = id,
            Name = fileName,
            FilePath = storedPath,
            FileSizeBytes = fileSize,
            PointCount = pointCount,
            Status = "uploaded",
            CreatedAt = DateTime.UtcNow,
            UpdatedAt = DateTime.UtcNow,
            Metadata = System.Text.Json.JsonSerializer.Serialize(new
            {
                OriginalFileName = fileName,
                Format = ext.TrimStart('.').ToUpper(),
                UploadedAt = DateTime.UtcNow
            })
        };

        _db.Datasets.Add(dataset);
        await _db.SaveChangesAsync();

        _logger.LogInformation("Uploaded dataset {Id}: {Name} ({PointCount} points)",
            id, fileName, pointCount);

        return dataset;
    }

    /// <summary>List all datasets with optional filtering.</summary>
    public async Task<List<DatasetDto>> ListAsync(string? status = null)
    {
        var query = _db.Datasets.AsQueryable();
        if (!string.IsNullOrEmpty(status))
            query = query.Where(d => d.Status == status);

        return await query
            .OrderByDescending(d => d.CreatedAt)
            .Select(d => new DatasetDto
            {
                Id = d.Id,
                Name = d.Name,
                Description = d.Description,
                PointCount = d.PointCount,
                FileSizeBytes = d.FileSizeBytes,
                MinElevation = d.MinElevation,
                MaxElevation = d.MaxElevation,
                Status = d.Status,
                CreatedAt = d.CreatedAt,
                Metadata = d.Metadata
            })
            .ToListAsync();
    }

    /// <summary>Get dataset by ID.</summary>
    public async Task<PointCloudDataset?> GetByIdAsync(Guid id)
    {
        return await _db.Datasets
            .Include(d => d.Jobs)
            .FirstOrDefaultAsync(d => d.Id == id);
    }

    /// <summary>Delete a dataset and its file.</summary>
    public async Task<bool> DeleteAsync(Guid id)
    {
        var dataset = await _db.Datasets.FindAsync(id);
        if (dataset == null) return false;

        // Delete file
        if (File.Exists(dataset.FilePath))
            File.Delete(dataset.FilePath);

        _db.Datasets.Remove(dataset);
        await _db.SaveChangesAsync();
        
        return true;
    }

    private async Task<long> CountPointsAsync(string path, string ext)
    {
        long count = 0;
        using var reader = new StreamReader(path);
        string? line;
        bool headerDone = ext != ".ply";

        while ((line = await reader.ReadLineAsync()) != null)
        {
            if (!headerDone)
            {
                if (line.Trim() == "end_header") headerDone = true;
                continue;
            }
            if (!string.IsNullOrWhiteSpace(line) && !line.StartsWith('#'))
                count++;
        }
        return count;
    }
}

/// <summary>DTO for dataset listing (excludes spatial/binary data).</summary>
public class DatasetDto
{
    public Guid Id { get; set; }
    public string Name { get; set; } = string.Empty;
    public string? Description { get; set; }
    public long PointCount { get; set; }
    public long FileSizeBytes { get; set; }
    public double? MinElevation { get; set; }
    public double? MaxElevation { get; set; }
    public string Status { get; set; } = string.Empty;
    public DateTime CreatedAt { get; set; }
    public string? Metadata { get; set; }
}
