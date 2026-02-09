# ASP.NET Core API with C++ native library support
FROM mcr.microsoft.com/dotnet/sdk:8.0 AS build
WORKDIR /src

# Copy csproj and restore
COPY *.csproj .
RUN dotnet restore

# Copy source and publish
COPY . .
RUN dotnet publish -c Release -o /app/publish /p:GenerateDocumentationFile=true

# Runtime image
FROM mcr.microsoft.com/dotnet/aspnet:8.0
WORKDIR /app

# Install native dependencies for C++ module + health check
RUN apt-get update && apt-get install -y \
    libomp5 \
    curl \
    && rm -rf /var/lib/apt/lists/*

# Copy built app
COPY --from=build /app/publish .

# Create data directories
RUN mkdir -p /app/data/uploads /app/data/processed /app/lib /app/logs

# C++ library will be mounted at /app/lib via Docker volume
ENV LD_LIBRARY_PATH=/app/lib
ENV ASPNETCORE_URLS=http://+:5000

EXPOSE 5000
ENTRYPOINT ["dotnet", "PointCloudAPI.dll"]
