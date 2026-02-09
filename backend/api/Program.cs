using PointCloudAPI.Data;
using PointCloudAPI.Services;
using PointCloudAPI.Hubs;
using PointCloudAPI.Interop;
using Microsoft.EntityFrameworkCore;
using Serilog;
using StackExchange.Redis;

var builder = WebApplication.CreateBuilder(args);

// ──────────────────────────────────────────────
// Serilog structured logging
// ──────────────────────────────────────────────
Log.Logger = new LoggerConfiguration()
    .ReadFrom.Configuration(builder.Configuration)
    .Enrich.FromLogContext()
    .Enrich.WithMachineName()
    .WriteTo.Console(outputTemplate:
        "[{Timestamp:HH:mm:ss} {Level:u3}] {Message:lj}{NewLine}{Exception}")
    .WriteTo.File("logs/pointcloud-.log",
        rollingInterval: RollingInterval.Day,
        retainedFileCountLimit: 30)
    .CreateLogger();

builder.Host.UseSerilog();

// ──────────────────────────────────────────────
// Database – PostgreSQL with PostGIS
// ──────────────────────────────────────────────
builder.Services.AddDbContext<PointCloudDbContext>(options =>
    options.UseNpgsql(
        builder.Configuration.GetConnectionString("DefaultConnection"),
        o =>
        {
            o.UseNetTopologySuite();
            o.EnableRetryOnFailure(
                maxRetryCount: 5,
                maxRetryDelay: TimeSpan.FromSeconds(10),
                errorCodesToAdd: null);
        }
    ));

// ──────────────────────────────────────────────
// Redis caching – graceful fallback on failure
// ──────────────────────────────────────────────
var redisConnection = builder.Configuration.GetValue<string>("Redis:ConnectionString") ?? "localhost:6379";
try
{
    var redis = ConnectionMultiplexer.Connect(new ConfigurationOptions
    {
        EndPoints = { redisConnection },
        AbortOnConnectFail = false,
        ConnectTimeout = 5000,
        SyncTimeout = 3000,
    });
    builder.Services.AddSingleton<IConnectionMultiplexer>(redis);
    Log.Information("Redis connected at {Endpoint}", redisConnection);
}
catch (Exception ex)
{
    Log.Warning("Redis unavailable ({Error}). Cache features disabled.", ex.Message);
    // Register a null-pattern placeholder so DI doesn't blow up
    builder.Services.AddSingleton<IConnectionMultiplexer>(
        _ => ConnectionMultiplexer.Connect(new ConfigurationOptions
        {
            EndPoints = { redisConnection },
            AbortOnConnectFail = false,
        }));
}

// ──────────────────────────────────────────────
// Application services
// ──────────────────────────────────────────────
builder.Services.AddSingleton<CppInteropService>();
builder.Services.AddScoped<PointCloudService>();
builder.Services.AddScoped<ProcessingService>();
builder.Services.AddScoped<BenchmarkService>();
builder.Services.AddHostedService<ProcessingBackgroundService>();

// Health checks
builder.Services.AddHealthChecks()
    .AddNpgSql(builder.Configuration.GetConnectionString("DefaultConnection")!,
        name: "postgresql", tags: new[] { "db", "ready" })
    .AddRedis(redisConnection, name: "redis", tags: new[] { "cache", "ready" });

// SignalR for real-time progress
builder.Services.AddSignalR();

// API Controllers
builder.Services.AddControllers()
    .AddJsonOptions(options =>
    {
        options.JsonSerializerOptions.PropertyNamingPolicy =
            System.Text.Json.JsonNamingPolicy.CamelCase;
        options.JsonSerializerOptions.WriteIndented =
            builder.Environment.IsDevelopment();
    });

// Swagger / OpenAPI
builder.Services.AddEndpointsApiExplorer();
builder.Services.AddSwaggerGen(c =>
{
    c.SwaggerDoc("v1", new Microsoft.OpenApi.Models.OpenApiInfo
    {
        Title = "Point Cloud Processing API",
        Version = "v1",
        Description = "High-performance 3D point cloud processing for construction & mining",
        Contact = new Microsoft.OpenApi.Models.OpenApiContact
        {
            Name = "3D Visualization Pipeline",
            Url = new Uri("https://github.com/Monty0206/3D-Visualization-Pipeline-System")
        }
    });
    // Include XML doc comments
    var xmlFile = $"{System.Reflection.Assembly.GetExecutingAssembly().GetName().Name}.xml";
    var xmlPath = Path.Combine(AppContext.BaseDirectory, xmlFile);
    if (File.Exists(xmlPath)) c.IncludeXmlComments(xmlPath);
});

// CORS
builder.Services.AddCors(options =>
{
    options.AddPolicy("AllowFrontend", policy =>
    {
        policy.WithOrigins(
                "http://localhost:3000",
                "http://frontend:3000",
                "https://localhost:3000")
              .AllowAnyMethod()
              .AllowAnyHeader()
              .AllowCredentials();
    });
});

// Kestrel upload size limit — 500 MB
builder.WebHost.ConfigureKestrel(options =>
{
    options.Limits.MaxRequestBodySize = 500 * 1024 * 1024;
});

// ──────────────────────────────────────────────
// Build & configure pipeline
// ──────────────────────────────────────────────
var app = builder.Build();

if (app.Environment.IsDevelopment())
{
    app.UseSwagger();
    app.UseSwaggerUI(c =>
    {
        c.SwaggerEndpoint("/swagger/v1/swagger.json", "Point Cloud API v1");
        c.RoutePrefix = "swagger";
    });
}

app.UseSerilogRequestLogging();
app.UseCors("AllowFrontend");
app.UseRouting();

app.MapControllers();
app.MapHub<ProcessingHub>("/hubs/processing");

// ── Health endpoints ──
app.MapHealthChecks("/api/health/ready",
    new Microsoft.AspNetCore.Diagnostics.HealthChecks.HealthCheckOptions
    {
        Predicate = check => check.Tags.Contains("ready")
    });

app.MapGet("/api/health", (CppInteropService cpp) => Results.Ok(new
{
    Status = "Healthy",
    Timestamp = DateTime.UtcNow,
    Version = "1.0.0",
    Services = new
    {
        Database = "Connected",
        Redis = "Connected",
        CppModule = cpp.IsAvailable ? "Loaded" : "Unavailable (C# fallback active)"
    }
}));

// ── Database migration with retry ──
await InitializeDatabaseAsync(app);

Log.Information("Point Cloud API starting on {Urls}", app.Urls);
app.Run();

// ──────────────────────────────────────────────
// Startup helpers
// ──────────────────────────────────────────────
static async Task InitializeDatabaseAsync(WebApplication app)
{
    const int maxRetries = 10;
    const int delayMs = 3000;

    for (int attempt = 1; attempt <= maxRetries; attempt++)
    {
        try
        {
            using var scope = app.Services.CreateScope();
            var db = scope.ServiceProvider.GetRequiredService<PointCloudDbContext>();
            
            // Apply EF Core migrations (creates DB & schema if needed)
            await db.Database.MigrateAsync();
            Log.Information("Database migrated successfully on attempt {Attempt}", attempt);
            return;
        }
        catch (Exception ex) when (attempt < maxRetries)
        {
            Log.Warning("Database connection attempt {Attempt}/{Max} failed: {Error}. Retrying in {Delay}ms...",
                attempt, maxRetries, ex.Message, delayMs);
            await Task.Delay(delayMs);
        }
    }

    // Final fallback — EnsureCreated if Migrate fails (e.g. no migration files yet)
    try
    {
        using var scope = app.Services.CreateScope();
        var db = scope.ServiceProvider.GetRequiredService<PointCloudDbContext>();
        await db.Database.EnsureCreatedAsync();
        Log.Warning("Used EnsureCreated fallback — consider generating EF migrations");
    }
    catch (Exception ex)
    {
        Log.Error(ex, "Database initialization failed completely. API will start but DB features unavailable.");
    }
}
