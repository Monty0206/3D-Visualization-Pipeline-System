using Microsoft.AspNetCore.Mvc;
using PointCloudAPI.Services;

namespace PointCloudAPI.Controllers;

/// <summary>
/// Controller for C++ vs C# performance benchmarks.
/// </summary>
[ApiController]
[Route("api/[controller]")]
[Produces("application/json")]
public class BenchmarkController : ControllerBase
{
    private readonly BenchmarkService _benchmarkService;
    private readonly ILogger<BenchmarkController> _logger;

    public BenchmarkController(BenchmarkService benchmarkService, ILogger<BenchmarkController> logger)
    {
        _benchmarkService = benchmarkService;
        _logger = logger;
    }

    /// <summary>Run C++ vs C# benchmark comparison on a dataset.</summary>
    /// <remarks>
    /// Executes VoxelGrid and SOR filters using both native C++ (with KD-Tree + OpenMP)
    /// and managed C# (brute-force) implementations, returning timing comparisons.
    /// </remarks>
    [HttpPost("compare")]
    [ProducesResponseType(typeof(BenchmarkComparison), StatusCodes.Status200OK)]
    [ProducesResponseType(StatusCodes.Status404NotFound)]
    public async Task<IActionResult> Compare([FromBody] BenchmarkRequest request)
    {
        try
        {
            var result = await _benchmarkService.RunComparisonAsync(request.DatasetId);

            // Map to the shape the frontend expects
            return Ok(new
            {
                result.DatasetId,
                result.DatasetName,
                result.PointCount,
                Results = result.Operations.Select(op => new
                {
                    FilterType = op.Operation,
                    op.PointCount,
                    op.CppTimeMs,
                    op.CsharpTimeMs,
                    op.SpeedupFactor,
                    CppMemoryBytes = (long)((op.MemoryCppMb ?? 0) * 1048576),
                    CsharpMemoryBytes = (long)((op.MemoryCsharpMb ?? 0) * 1048576),
                })
            });
        }
        catch (KeyNotFoundException)
        {
            return NotFound(new { Error = "Dataset not found" });
        }
        catch (Exception ex)
        {
            _logger.LogError(ex, "Benchmark failed for dataset {DatasetId}", request.DatasetId);
            return StatusCode(500, new { Error = "Benchmark execution failed", Details = ex.Message });
        }
    }

    /// <summary>Get historical benchmark results for a dataset.</summary>
    [HttpGet("history/{datasetId:guid}")]
    [ProducesResponseType(StatusCodes.Status200OK)]
    public IActionResult History(Guid datasetId)
    {
        return Ok(new { DatasetId = datasetId, Results = Array.Empty<object>() });
    }
}

public class BenchmarkRequest
{
    public Guid DatasetId { get; set; }
    public List<string>? Filters { get; set; }
}
