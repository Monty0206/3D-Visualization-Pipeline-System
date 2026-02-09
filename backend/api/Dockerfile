# ASP.NET Core API with C++ native library
FROM mcr.microsoft.com/dotnet/sdk:8.0 AS build
WORKDIR /src

# Copy csproj and restore
COPY *.csproj .
RUN dotnet restore

# Copy source and build
COPY . .
RUN dotnet publish -c Release -o /app/publish

# Runtime image
FROM mcr.microsoft.com/dotnet/aspnet:8.0
WORKDIR /app

# Install native dependencies for C++ module
RUN apt-get update && apt-get install -y \
    libomp5 \
    curl \
    && rm -rf /var/lib/apt/lists/*

# Copy built app
COPY --from=build /app/publish .

# Create data directories
RUN mkdir -p /app/data/uploads /app/data/processed

# Copy C++ library from shared volume (mounted at runtime)
# The library will be available at /app/lib/libpointcloud.so

EXPOSE 5000
ENV ASPNETCORE_URLS=http://+:5000
ENTRYPOINT ["dotnet", "PointCloudAPI.dll"]
