using Microsoft.EntityFrameworkCore;
using NetTopologySuite.Geometries;

namespace PointCloudAPI.Data;

/// <summary>
/// Entity Framework DbContext for PostgreSQL + PostGIS spatial data.
/// </summary>
public class PointCloudDbContext : DbContext
{
    public PointCloudDbContext(DbContextOptions<PointCloudDbContext> options) 
        : base(options) { }

    public DbSet<PointCloudDataset> Datasets => Set<PointCloudDataset>();
    public DbSet<ProcessingJob> ProcessingJobs => Set<ProcessingJob>();
    public DbSet<PerformanceBenchmark> Benchmarks => Set<PerformanceBenchmark>();

    protected override void OnModelCreating(ModelBuilder modelBuilder)
    {
        modelBuilder.HasPostgresExtension("postgis");
        modelBuilder.HasPostgresExtension("uuid-ossp");

        // Point Cloud Datasets
        modelBuilder.Entity<PointCloudDataset>(entity =>
        {
            entity.ToTable("point_cloud_datasets");
            entity.HasKey(e => e.Id);
            entity.Property(e => e.Id).HasDefaultValueSql("gen_random_uuid()");
            entity.Property(e => e.Name).IsRequired().HasMaxLength(255);
            entity.Property(e => e.FilePath).IsRequired().HasMaxLength(500);
            entity.Property(e => e.Status).HasMaxLength(50).HasDefaultValue("uploaded");
            entity.Property(e => e.Bounds).HasColumnType("geometry(Polygon, 4326)");
            entity.Property(e => e.Metadata).HasColumnType("jsonb");
            entity.Property(e => e.CreatedAt).HasDefaultValueSql("NOW()");
            entity.Property(e => e.UpdatedAt).HasDefaultValueSql("NOW()");
            
            entity.HasIndex(e => e.Bounds).HasMethod("gist");
            entity.HasIndex(e => e.Status);
        });

        // Processing Jobs
        modelBuilder.Entity<ProcessingJob>(entity =>
        {
            entity.ToTable("processing_jobs");
            entity.HasKey(e => e.Id);
            entity.Property(e => e.Id).HasDefaultValueSql("gen_random_uuid()");
            entity.Property(e => e.JobType).IsRequired().HasMaxLength(100);
            entity.Property(e => e.Parameters).HasColumnType("jsonb");
            entity.Property(e => e.Status).HasMaxLength(50).HasDefaultValue("pending");
            entity.Property(e => e.CreatedAt).HasDefaultValueSql("NOW()");
            
            entity.HasOne(e => e.Dataset)
                  .WithMany(d => d.Jobs)
                  .HasForeignKey(e => e.DatasetId)
                  .OnDelete(DeleteBehavior.Cascade);
            
            entity.HasIndex(e => e.DatasetId);
            entity.HasIndex(e => e.Status);
        });

        // Performance Benchmarks
        modelBuilder.Entity<PerformanceBenchmark>(entity =>
        {
            entity.ToTable("performance_benchmarks");
            entity.HasKey(e => e.Id);
            entity.Property(e => e.Id).HasDefaultValueSql("gen_random_uuid()");
            entity.Property(e => e.Operation).IsRequired().HasMaxLength(100);
            entity.Property(e => e.CreatedAt).HasDefaultValueSql("NOW()");
            
            entity.HasOne(e => e.Dataset)
                  .WithMany()
                  .HasForeignKey(e => e.DatasetId);
        });
    }
}

// --- Entity Classes ---

public class PointCloudDataset
{
    public Guid Id { get; set; }
    public string Name { get; set; } = string.Empty;
    public string? Description { get; set; }
    public string FilePath { get; set; } = string.Empty;
    public long FileSizeBytes { get; set; }
    public long PointCount { get; set; }
    public Polygon? Bounds { get; set; }
    public double? MinElevation { get; set; }
    public double? MaxElevation { get; set; }
    public DateTime CreatedAt { get; set; }
    public DateTime UpdatedAt { get; set; }
    public string Status { get; set; } = "uploaded";
    public string? Metadata { get; set; }
    
    public ICollection<ProcessingJob> Jobs { get; set; } = new List<ProcessingJob>();
}

public class ProcessingJob
{
    public Guid Id { get; set; }
    public Guid DatasetId { get; set; }
    public string JobType { get; set; } = string.Empty;
    public string Parameters { get; set; } = "{}";
    public string Status { get; set; } = "pending";
    public int ProgressPercentage { get; set; }
    public string? ResultPath { get; set; }
    public long? ProcessingTimeMs { get; set; }
    public long? CppProcessingTimeMs { get; set; }
    public long? CsharpProcessingTimeMs { get; set; }
    public string? ErrorMessage { get; set; }
    public DateTime CreatedAt { get; set; }
    public DateTime? CompletedAt { get; set; }
    
    public PointCloudDataset? Dataset { get; set; }
}

public class PerformanceBenchmark
{
    public Guid Id { get; set; }
    public Guid? DatasetId { get; set; }
    public string Operation { get; set; } = string.Empty;
    public long PointCount { get; set; }
    public long CppTimeMs { get; set; }
    public long CsharpTimeMs { get; set; }
    public double? SpeedupFactor { get; set; }
    public double? MemoryCppMb { get; set; }
    public double? MemoryCsharpMb { get; set; }
    public DateTime CreatedAt { get; set; }
    
    public PointCloudDataset? Dataset { get; set; }
}
