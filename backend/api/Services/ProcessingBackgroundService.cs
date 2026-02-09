using PointCloudAPI.Data;
using Microsoft.EntityFrameworkCore;

namespace PointCloudAPI.Services;

/// <summary>
/// Background service that processes queued point cloud jobs.
/// Polls the database for pending jobs and executes them.
/// </summary>
public class ProcessingBackgroundService : BackgroundService
{
    private readonly IServiceProvider _services;
    private readonly ILogger<ProcessingBackgroundService> _logger;

    public ProcessingBackgroundService(IServiceProvider services,
        ILogger<ProcessingBackgroundService> logger)
    {
        _services = services;
        _logger = logger;
    }

    protected override async Task ExecuteAsync(CancellationToken stoppingToken)
    {
        _logger.LogInformation("Processing background service started");

        while (!stoppingToken.IsCancellationRequested)
        {
            try
            {
                using var scope = _services.CreateScope();
                var db = scope.ServiceProvider.GetRequiredService<PointCloudDbContext>();
                var processingService = scope.ServiceProvider.GetRequiredService<ProcessingService>();

                // Get next pending job
                var job = await db.ProcessingJobs
                    .Where(j => j.Status == "pending")
                    .OrderBy(j => j.CreatedAt)
                    .FirstOrDefaultAsync(stoppingToken);

                if (job != null)
                {
                    _logger.LogInformation("Processing job {JobId} ({JobType})", job.Id, job.JobType);
                    await processingService.ExecuteJobAsync(job);
                }
                else
                {
                    // No pending jobs, wait before polling again
                    await Task.Delay(2000, stoppingToken);
                }
            }
            catch (OperationCanceledException) { break; }
            catch (Exception ex)
            {
                _logger.LogError(ex, "Error in processing background service");
                await Task.Delay(5000, stoppingToken);
            }
        }
    }
}
