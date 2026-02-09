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

    public BenchmarkController(BenchmarkService benchmarkService)
    {
        _benchmarkService = benchmarkService;
    }

    /// <summary>Run C++ vs C# benchmark comparison on a dataset.</summary>
    [HttpPost("compare")]
    [ProducesResponseType(typeof(BenchmarkComparison), StatusCodes.Status200OK)]
    [ProducesResponseType(StatusCodes.Status404NotFound)]
    public async Task<IActionResult> Compare([FromBody] BenchmarkRequest request)
    {
        try
        {
            var result = await _benchmarkService.RunComparisonAsync(request.DatasetId);
            return Ok(result);
        }
        catch (KeyNotFoundException)
        {
            return NotFound(new { Error = "Dataset not found" });
        }
    }
}

public class BenchmarkRequest
{
    public Guid DatasetId { get; set; }
}
