cmake_minimum_required(VERSION 3.16)
project(PointCloudProcessor VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Options
option(BUILD_TESTS "Build unit tests" ON)
option(BUILD_BENCHMARKS "Build benchmarks" ON)
option(USE_OPENMP "Use OpenMP for parallelism" ON)

# Find packages
if(USE_OPENMP)
    find_package(OpenMP)
    if(OpenMP_CXX_FOUND)
        message(STATUS "OpenMP found: ${OpenMP_CXX_VERSION}")
    else()
        message(WARNING "OpenMP not found, falling back to std::thread")
        set(USE_OPENMP OFF)
    endif()
endif()

# Find threading support
find_package(Threads REQUIRED)

# Source files
set(LIB_SOURCES
    src/point_cloud.cpp
    src/kdtree.cpp
    src/filters/statistical_outlier_removal.cpp
    src/filters/voxel_grid.cpp
    src/filters/pass_through.cpp
    src/filters/moving_average.cpp
    src/filters/gaussian_filter.cpp
    src/filters/ground_plane.cpp
    src/io/ply_reader.cpp
    src/io/xyz_reader.cpp
    src/io/ply_writer.cpp
    src/io/xyz_writer.cpp
    src/normal_estimation.cpp
    src/benchmark.cpp
    src/c_api.cpp
)

# Shared library
add_library(pointcloud SHARED ${LIB_SOURCES})
target_include_directories(pointcloud PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(pointcloud PRIVATE Threads::Threads)

if(USE_OPENMP AND OpenMP_CXX_FOUND)
    target_link_libraries(pointcloud PRIVATE OpenMP::OpenMP_CXX)
    target_compile_definitions(pointcloud PRIVATE USE_OPENMP)
endif()

# Static library
add_library(pointcloud_static STATIC ${LIB_SOURCES})
target_include_directories(pointcloud_static PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(pointcloud_static PRIVATE Threads::Threads)

if(USE_OPENMP AND OpenMP_CXX_FOUND)
    target_link_libraries(pointcloud_static PRIVATE OpenMP::OpenMP_CXX)
    target_compile_definitions(pointcloud_static PRIVATE USE_OPENMP)
endif()

# Compiler warnings
target_compile_options(pointcloud PRIVATE
    $<$<CXX_COMPILER_ID:GNU>:-Wall -Wextra -O3>
    $<$<CXX_COMPILER_ID:Clang>:-Wall -Wextra -O3>
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /O2>
)

# Testing
if(BUILD_TESTS)
    enable_testing()
    
    # Try to find GTest, or fetch it
    find_package(GTest QUIET)
    if(NOT GTest_FOUND)
        include(FetchContent)
        FetchContent_Declare(
            googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG v1.14.0
        )
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(pointcloud_tests
        tests/test_point_cloud.cpp
        tests/test_kdtree.cpp
        tests/test_filters.cpp
        tests/test_io.cpp
        tests/test_normals.cpp
    )
    target_link_libraries(pointcloud_tests PRIVATE pointcloud_static GTest::gtest_main)
    
    include(GoogleTest)
    gtest_discover_tests(pointcloud_tests)
endif()

# Install rules
install(TARGETS pointcloud pointcloud_static
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
)
install(DIRECTORY include/ DESTINATION include)

# Export package config
install(EXPORT PointCloudProcessorTargets
    FILE PointCloudProcessorTargets.cmake
    NAMESPACE PointCloud::
    DESTINATION lib/cmake/PointCloudProcessor
)
