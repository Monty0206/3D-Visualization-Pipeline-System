using System.Runtime.InteropServices;

namespace PointCloudAPI.Interop;

/// <summary>
/// P/Invoke wrapper for the C++ point cloud processing library.
/// Calls native functions via the C API (c_api.h).
/// </summary>
public class CppInteropService : IDisposable
{
    private readonly string _libraryPath;
    private readonly ILogger<CppInteropService> _logger;
    private bool _isAvailable;

    // --- P/Invoke declarations ---

    [DllImport("libpointcloud", CallingConvention = CallingConvention.Cdecl)]
    private static extern IntPtr pcl_create();

    [DllImport("libpointcloud", CallingConvention = CallingConvention.Cdecl)]
    private static extern void pcl_destroy(IntPtr cloud);

    [DllImport("libpointcloud", CallingConvention = CallingConvention.Cdecl)]
    private static extern int pcl_load_file(IntPtr cloud, 
        [MarshalAs(UnmanagedType.LPStr)] string filepath);

    [DllImport("libpointcloud", CallingConvention = CallingConvention.Cdecl)]
    private static extern int pcl_save_ply(IntPtr cloud,
        [MarshalAs(UnmanagedType.LPStr)] string filepath);

    [DllImport("libpointcloud", CallingConvention = CallingConvention.Cdecl)]
    private static extern int pcl_save_xyz(IntPtr cloud,
        [MarshalAs(UnmanagedType.LPStr)] string filepath);

    [DllImport("libpointcloud", CallingConvention = CallingConvention.Cdecl)]
    private static extern nuint pcl_get_point_count(IntPtr cloud);

    [DllImport("libpointcloud", CallingConvention = CallingConvention.Cdecl)]
    private static extern int pcl_get_bounds(IntPtr cloud, out NativeBoundingBox bounds);

    [DllImport("libpointcloud", CallingConvention = CallingConvention.Cdecl)]
    private static extern int pcl_get_positions(IntPtr cloud, 
        [Out] double[] buffer, nuint maxPoints);

    [DllImport("libpointcloud", CallingConvention = CallingConvention.Cdecl)]
    private static extern int pcl_get_colors(IntPtr cloud,
        [Out] byte[] buffer, nuint maxPoints);

    [DllImport("libpointcloud", CallingConvention = CallingConvention.Cdecl)]
    private static extern IntPtr pcl_filter_sor(IntPtr cloud, int meanK, double stdMul);

    [DllImport("libpointcloud", CallingConvention = CallingConvention.Cdecl)]
    private static extern IntPtr pcl_filter_voxel_grid(IntPtr cloud,
        double voxelX, double voxelY, double voxelZ);

    [DllImport("libpointcloud", CallingConvention = CallingConvention.Cdecl)]
    private static extern IntPtr pcl_filter_pass_through(IntPtr cloud,
        double minX, double maxX, double minY, double maxY,
        double minZ, double maxZ, int keepInside);

    [DllImport("libpointcloud", CallingConvention = CallingConvention.Cdecl)]
    private static extern IntPtr pcl_filter_moving_average(IntPtr cloud,
        int windowSize, int preserveEdges, double edgeThreshold);

    [DllImport("libpointcloud", CallingConvention = CallingConvention.Cdecl)]
    private static extern IntPtr pcl_filter_gaussian(IntPtr cloud,
        double sigma, int neighborCount);

    [DllImport("libpointcloud", CallingConvention = CallingConvention.Cdecl)]
    private static extern int pcl_estimate_normals(IntPtr cloud, int kNeighbors);

    [DllImport("libpointcloud", CallingConvention = CallingConvention.Cdecl)]
    private static extern int pcl_color_by_elevation(IntPtr cloud);

    [DllImport("libpointcloud", CallingConvention = CallingConvention.Cdecl)]
    private static extern IntPtr pcl_decimate(IntPtr cloud, nuint factor);

    [DllImport("libpointcloud", CallingConvention = CallingConvention.Cdecl)]
    private static extern IntPtr pcl_benchmark_json(IntPtr cloud);

    [DllImport("libpointcloud", CallingConvention = CallingConvention.Cdecl)]
    private static extern IntPtr pcl_version();

    [DllImport("libpointcloud", CallingConvention = CallingConvention.Cdecl)]
    private static extern IntPtr pcl_last_error();

    // --- Native structures ---

    [StructLayout(LayoutKind.Sequential)]
    public struct NativeBoundingBox
    {
        public double MinX, MinY, MinZ;
        public double MaxX, MaxY, MaxZ;
    }

    // --- Managed wrapper ---

    public CppInteropService(IConfiguration config, ILogger<CppInteropService> logger)
    {
        _logger = logger;
        _libraryPath = config.GetValue<string>("CppModule:LibraryPath") 
                       ?? "libpointcloud";
        
        try
        {
            var versionPtr = pcl_version();
            var version = Marshal.PtrToStringAnsi(versionPtr);
            _isAvailable = true;
            _logger.LogInformation("C++ module loaded, version: {Version}", version);
        }
        catch (DllNotFoundException ex)
        {
            _isAvailable = false;
            _logger.LogWarning("C++ module not available: {Error}. Using C# fallback.", ex.Message);
        }
    }

    public bool IsAvailable => _isAvailable;

    /// <summary>Load a point cloud file and return positions + colors.</summary>
    public (double[] positions, byte[] colors, long pointCount, NativeBoundingBox bounds) 
        LoadFile(string filepath)
    {
        var cloud = pcl_create();
        try
        {
            int err = pcl_load_file(cloud, filepath);
            if (err != 0) throw new Exception($"Failed to load: {GetLastError()}");

            var count = (long)pcl_get_point_count(cloud);
            pcl_get_bounds(cloud, out var bounds);

            var positions = new double[count * 3];
            var colors = new byte[count * 4];
            
            pcl_get_positions(cloud, positions, (nuint)count);
            pcl_get_colors(cloud, colors, (nuint)count);

            return (positions, colors, count, bounds);
        }
        finally
        {
            pcl_destroy(cloud);
        }
    }

    /// <summary>Apply SOR filter to a file and save result.</summary>
    public (long resultCount, double timeMs) ApplySOR(
        string inputPath, string outputPath, int meanK = 50, double stdMul = 1.0)
    {
        var sw = System.Diagnostics.Stopwatch.StartNew();
        var cloud = pcl_create();
        try
        {
            pcl_load_file(cloud, inputPath);
            var filtered = pcl_filter_sor(cloud, meanK, stdMul);
            if (filtered == IntPtr.Zero) throw new Exception("SOR filter failed");
            
            pcl_save_ply(filtered, outputPath);
            var count = (long)pcl_get_point_count(filtered);
            pcl_destroy(filtered);
            
            sw.Stop();
            return (count, sw.Elapsed.TotalMilliseconds);
        }
        finally
        {
            pcl_destroy(cloud);
        }
    }

    /// <summary>Apply voxel grid downsampling.</summary>
    public (long resultCount, double timeMs) ApplyVoxelGrid(
        string inputPath, string outputPath, double voxelSize = 0.05)
    {
        var sw = System.Diagnostics.Stopwatch.StartNew();
        var cloud = pcl_create();
        try
        {
            pcl_load_file(cloud, inputPath);
            var filtered = pcl_filter_voxel_grid(cloud, voxelSize, voxelSize, voxelSize);
            if (filtered == IntPtr.Zero) throw new Exception("Voxel grid failed");
            
            pcl_save_ply(filtered, outputPath);
            var count = (long)pcl_get_point_count(filtered);
            pcl_destroy(filtered);
            
            sw.Stop();
            return (count, sw.Elapsed.TotalMilliseconds);
        }
        finally
        {
            pcl_destroy(cloud);
        }
    }

    /// <summary>Apply pass-through filter.</summary>
    public (long resultCount, double timeMs) ApplyPassThrough(
        string inputPath, string outputPath,
        double minX, double maxX, double minY, double maxY,
        double minZ, double maxZ, bool keepInside = true)
    {
        var sw = System.Diagnostics.Stopwatch.StartNew();
        var cloud = pcl_create();
        try
        {
            pcl_load_file(cloud, inputPath);
            var filtered = pcl_filter_pass_through(cloud,
                minX, maxX, minY, maxY, minZ, maxZ, keepInside ? 1 : 0);
            if (filtered == IntPtr.Zero) throw new Exception("Pass-through filter failed");
            
            pcl_save_ply(filtered, outputPath);
            var count = (long)pcl_get_point_count(filtered);
            pcl_destroy(filtered);
            
            sw.Stop();
            return (count, sw.Elapsed.TotalMilliseconds);
        }
        finally
        {
            pcl_destroy(cloud);
        }
    }

    /// <summary>Get the decimated preview of a point cloud.</summary>
    public (double[] positions, byte[] colors, long pointCount) GetPreview(
        string filepath, int decimationFactor = 10)
    {
        var cloud = pcl_create();
        try
        {
            pcl_load_file(cloud, filepath);
            pcl_color_by_elevation(cloud);
            
            var decimated = pcl_decimate(cloud, (nuint)decimationFactor);
            if (decimated == IntPtr.Zero) throw new Exception("Decimation failed");
            
            var count = (long)pcl_get_point_count(decimated);
            var positions = new double[count * 3];
            var colors = new byte[count * 4];
            
            pcl_get_positions(decimated, positions, (nuint)count);
            pcl_get_colors(decimated, colors, (nuint)count);
            
            pcl_destroy(decimated);
            return (positions, colors, count);
        }
        finally
        {
            pcl_destroy(cloud);
        }
    }

    /// <summary>Run benchmarks on a point cloud.</summary>
    public string RunBenchmarks(string filepath)
    {
        var cloud = pcl_create();
        try
        {
            pcl_load_file(cloud, filepath);
            var jsonPtr = pcl_benchmark_json(cloud);
            return Marshal.PtrToStringAnsi(jsonPtr) ?? "{}";
        }
        finally
        {
            pcl_destroy(cloud);
        }
    }

    private string GetLastError()
    {
        var ptr = pcl_last_error();
        return Marshal.PtrToStringAnsi(ptr) ?? "Unknown error";
    }

    public void Dispose()
    {
        // No unmanaged resources to clean up at service level
        GC.SuppressFinalize(this);
    }
}
