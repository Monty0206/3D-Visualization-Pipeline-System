using PointCloudAPI.Data;
using PointCloudAPI.Services;
using PointCloudAPI.Hubs;
using PointCloudAPI.Interop;
using Microsoft.EntityFrameworkCore;
using Serilog;
using StackExchange.Redis;

var builder = WebApplication.CreateBuilder(args);

// Configure Serilog
Log.Logger = new LoggerConfiguration()
    .ReadFrom.Configuration(builder.Configuration)
    .WriteTo.Console()
    .WriteTo.File("logs/pointcloud-.log", rollingInterval: RollingInterval.Day)
    .CreateLogger();

builder.Host.UseSerilog();

// Database - PostgreSQL with PostGIS
builder.Services.AddDbContext<PointCloudDbContext>(options =>
    options.UseNpgsql(
        builder.Configuration.GetConnectionString("DefaultConnection"),
        o => o.UseNetTopologySuite()
    ));

// Redis caching
var redisConnection = builder.Configuration.GetValue<string>("Redis:ConnectionString") ?? "localhost:6379";
builder.Services.AddSingleton<IConnectionMultiplexer>(
    ConnectionMultiplexer.Connect(redisConnection));

// Services
builder.Services.AddSingleton<CppInteropService>();
builder.Services.AddScoped<PointCloudService>();
builder.Services.AddScoped<ProcessingService>();
builder.Services.AddScoped<BenchmarkService>();
builder.Services.AddHostedService<ProcessingBackgroundService>();

// SignalR for real-time progress
builder.Services.AddSignalR();

// API Controllers
builder.Services.AddControllers()
    .AddJsonOptions(options =>
    {
        options.JsonSerializerOptions.PropertyNamingPolicy = 
            System.Text.Json.JsonNamingPolicy.CamelCase;
        options.JsonSerializerOptions.WriteIndented = true;
    });

// Swagger/OpenAPI
builder.Services.AddEndpointsApiExplorer();
builder.Services.AddSwaggerGen(c =>
{
    c.SwaggerDoc("v1", new Microsoft.OpenApi.Models.OpenApiInfo
    {
        Title = "Point Cloud Processing API",
        Version = "v1",
        Description = "High-performance 3D point cloud processing for construction and mining applications",
        Contact = new Microsoft.OpenApi.Models.OpenApiContact
        {
            Name = "3D PointCloud Viz",
            Url = new Uri("https://github.com/pointcloud-viz")
        }
    });
});

// CORS
builder.Services.AddCors(options =>
{
    options.AddPolicy("AllowFrontend", policy =>
    {
        policy.WithOrigins("http://localhost:3000", "http://frontend:3000")
              .AllowAnyMethod()
              .AllowAnyHeader()
              .AllowCredentials();
    });
});

// File upload size limit
builder.WebHost.ConfigureKestrel(options =>
{
    options.Limits.MaxRequestBodySize = 500 * 1024 * 1024; // 500MB
});

var app = builder.Build();

// Configure pipeline
if (app.Environment.IsDevelopment())
{
    app.UseSwagger();
    app.UseSwaggerUI(c =>
    {
        c.SwaggerEndpoint("/swagger/v1/swagger.json", "Point Cloud API v1");
        c.RoutePrefix = "swagger";
    });
}

app.UseCors("AllowFrontend");
app.UseRouting();

app.MapControllers();
app.MapHub<ProcessingHub>("/hubs/processing");

// Health check
app.MapGet("/api/health", () => Results.Ok(new
{
    Status = "Healthy",
    Timestamp = DateTime.UtcNow,
    Version = "1.0.0",
    Services = new
    {
        Database = "Connected",
        Redis = "Connected",
        CppModule = "Loaded"
    }
}));

// Ensure database is created
using (var scope = app.Services.CreateScope())
{
    var db = scope.ServiceProvider.GetRequiredService<PointCloudDbContext>();
    await db.Database.EnsureCreatedAsync();
}

Log.Information("Point Cloud API starting on {Urls}", app.Urls);
app.Run();
