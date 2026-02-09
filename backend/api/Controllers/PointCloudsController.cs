using Microsoft.AspNetCore.Mvc;
using PointCloudAPI.Services;
using PointCloudAPI.Interop;
using System.Text.Json;

namespace PointCloudAPI.Controllers;

/// <summary>
/// Main API controller for point cloud dataset operations.
/// </summary>
[ApiController]
[Route("api/[controller]")]
[Produces("application/json")]
public class PointCloudsController : ControllerBase
{
    private readonly PointCloudService _service;
    private readonly ProcessingService _processingService;
    private readonly CppInteropService _cpp;
    private readonly ILogger<PointCloudsController> _logger;

    public PointCloudsController(
        PointCloudService service,
        ProcessingService processingService,
        CppInteropService cpp,
        ILogger<PointCloudsController> logger)
    {
        _service = service;
        _processingService = processingService;
        _cpp = cpp;
        _logger = logger;
    }

    /// <summary>Upload a point cloud file.</summary>
    /// <remarks>
    /// Supported formats: PLY, XYZ, TXT
    /// Max file size: 500MB
    /// </remarks>
    [HttpPost("upload")]
    [RequestSizeLimit(500 * 1024 * 1024)]
    [ProducesResponseType(typeof(DatasetDto), StatusCodes.Status201Created)]
    [ProducesResponseType(StatusCodes.Status400BadRequest)]
    public async Task<IActionResult> Upload(IFormFile file)
    {
        if (file == null || file.Length == 0)
            return BadRequest(new { Error = "No file provided" });

        var ext = Path.GetExtension(file.FileName).ToLowerInvariant();
        var allowedExtensions = new[] { ".ply", ".xyz", ".txt", ".csv" };
        if (!allowedExtensions.Contains(ext))
            return BadRequest(new { Error = $"Unsupported format: {ext}" });

        var dataset = await _service.UploadAsync(file.OpenReadStream(), file.FileName, file.Length);

        return CreatedAtAction(nameof(GetById), new { id = dataset.Id }, new DatasetDto
        {
            Id = dataset.Id,
            Name = dataset.Name,
            PointCount = dataset.PointCount,
            FileSizeBytes = dataset.FileSizeBytes,
            Status = dataset.Status,
            CreatedAt = dataset.CreatedAt,
            Metadata = dataset.Metadata
        });
    }

    /// <summary>List all point cloud datasets.</summary>
    [HttpGet]
    [ProducesResponseType(typeof(List<DatasetDto>), StatusCodes.Status200OK)]
    public async Task<IActionResult> List([FromQuery] string? status = null)
    {
        var datasets = await _service.ListAsync(status);
        return Ok(datasets);
    }

    /// <summary>Get dataset metadata by ID.</summary>
    [HttpGet("{id:guid}")]
    [ProducesResponseType(typeof(DatasetDto), StatusCodes.Status200OK)]
    [ProducesResponseType(StatusCodes.Status404NotFound)]
    public async Task<IActionResult> GetById(Guid id)
    {
        var dataset = await _service.GetByIdAsync(id);
        if (dataset == null) return NotFound(new { Error = "Dataset not found" });

        return Ok(new
        {
            dataset.Id,
            dataset.Name,
            dataset.Description,
            dataset.PointCount,
            dataset.FileSizeBytes,
            dataset.MinElevation,
            dataset.MaxElevation,
            dataset.Status,
            dataset.CreatedAt,
            dataset.UpdatedAt,
            dataset.Metadata,
            Jobs = dataset.Jobs.Select(j => new
            {
                j.Id,
                j.JobType,
                j.Status,
                j.ProgressPercentage,
                j.ProcessingTimeMs,
                j.CppProcessingTimeMs,
                j.CsharpProcessingTimeMs,
                j.CreatedAt,
                j.CompletedAt
            })
        });
    }

    /// <summary>Apply processing filters to a dataset.</summary>
    [HttpPost("{id:guid}/process")]
    [ProducesResponseType(StatusCodes.Status202Accepted)]
    [ProducesResponseType(StatusCodes.Status404NotFound)]
    public async Task<IActionResult> Process(Guid id, [FromBody] ProcessRequest request)
    {
        try
        {
            var job = await _processingService.CreateJobAsync(
                id, request.FilterType, request.Parameters);

            return Accepted(new
            {
                job.Id,
                job.DatasetId,
                job.JobType,
                job.Status,
                Message = "Job queued for processing"
            });
        }
        catch (KeyNotFoundException)
        {
            return NotFound(new { Error = "Dataset not found" });
        }
    }

    /// <summary>Download a processed point cloud file.</summary>
    [HttpGet("{id:guid}/download")]
    [ProducesResponseType(typeof(FileResult), StatusCodes.Status200OK)]
    [ProducesResponseType(StatusCodes.Status404NotFound)]
    public async Task<IActionResult> Download(Guid id, [FromQuery] string? format = "ply")
    {
        var dataset = await _service.GetByIdAsync(id);
        if (dataset == null) return NotFound();

        var filePath = dataset.FilePath;
        if (!System.IO.File.Exists(filePath))
            return NotFound(new { Error = "File not found on disk" });

        var contentType = format?.ToLower() switch
        {
            "ply" => "application/x-ply",
            "xyz" => "text/plain",
            _ => "application/octet-stream"
        };

        var fileName = $"{dataset.Name}";
        return PhysicalFile(filePath, contentType, fileName);
    }

    /// <summary>Get decimated preview data for visualization.</summary>
    [HttpGet("{id:guid}/preview")]
    [ProducesResponseType(StatusCodes.Status200OK)]
    [ProducesResponseType(StatusCodes.Status404NotFound)]
    public async Task<IActionResult> Preview(Guid id, 
        [FromQuery] int maxPoints = 100000,
        [FromQuery] string colorBy = "elevation")
    {
        var dataset = await _service.GetByIdAsync(id);
        if (dataset == null) return NotFound();

        // Calculate decimation factor to hit target point count
        int factor = Math.Max(1, (int)(dataset.PointCount / maxPoints));

        if (_cpp.IsAvailable)
        {
            var (positions, colors, count) = _cpp.GetPreview(dataset.FilePath, factor);
            
            // Convert to base64 for efficient transfer
            var posBytes = new byte[positions.Length * sizeof(double)];
            Buffer.BlockCopy(positions, 0, posBytes, 0, posBytes.Length);

            return Ok(new
            {
                PointCount = count,
                DecimationFactor = factor,
                Positions = Convert.ToBase64String(posBytes),
                Colors = Convert.ToBase64String(colors),
                ColorMapping = colorBy,
                Format = "float64_xyz_rgba"
            });
        }

        // Fallback: read file directly and decimate
        var points = new List<float[]>();
        var cols = new List<byte[]>();
        int counter = 0;

        using var reader = new StreamReader(dataset.FilePath);
        bool headerDone = !dataset.FilePath.EndsWith(".ply");
        string? line;
        while ((line = await reader.ReadLineAsync()) != null)
        {
            if (!headerDone) { if (line.Trim() == "end_header") headerDone = true; continue; }
            if (counter++ % factor != 0) continue;

            var parts = line.Split(' ');
            if (parts.Length >= 3 &&
                float.TryParse(parts[0], out var x) &&
                float.TryParse(parts[1], out var y) &&
                float.TryParse(parts[2], out var z))
            {
                points.Add(new[] { x, y, z });
                
                byte r = 128, g = 128, b = 128;
                if (parts.Length >= 6)
                {
                    byte.TryParse(parts[3], out r);
                    byte.TryParse(parts[4], out g);
                    byte.TryParse(parts[5], out b);
                }
                cols.Add(new[] { r, g, b, (byte)255 });
            }
        }

        return Ok(new
        {
            PointCount = points.Count,
            DecimationFactor = factor,
            Points = points,
            Colors = cols,
            Format = "json_array"
        });
    }

    /// <summary>Delete a dataset.</summary>
    [HttpDelete("{id:guid}")]
    [ProducesResponseType(StatusCodes.Status204NoContent)]
    [ProducesResponseType(StatusCodes.Status404NotFound)]
    public async Task<IActionResult> Delete(Guid id)
    {
        var success = await _service.DeleteAsync(id);
        return success ? NoContent() : NotFound();
    }
}

/// <summary>Request body for processing endpoint.</summary>
public class ProcessRequest
{
    public string FilterType { get; set; } = string.Empty;
    public JsonDocument? Parameters { get; set; }
}
