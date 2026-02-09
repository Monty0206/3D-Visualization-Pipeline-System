#!/bin/bash
# ============================================================
# load_sample.sh — Generate sample data & upload to running API
# ============================================================
#
# Usage:
#   ./scripts/load_sample.sh [API_URL]
#
# Defaults to http://localhost:5000 if no URL provided.
# Requires: curl, python3

set -euo pipefail

API_URL="${1:-http://localhost:5000}"
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
SAMPLES_DIR="${SCRIPT_DIR}/../samples"

echo "╔═══════════════════════════════════════════╗"
echo "║  3D Point Cloud — Sample Data Loader      ║"
echo "╚═══════════════════════════════════════════╝"
echo ""

# 1. Check API health
echo "→ Checking API at ${API_URL}..."
if ! curl -sf "${API_URL}/api/health" > /dev/null 2>&1; then
    echo "✗ API is not reachable at ${API_URL}"
    echo "  Start the stack first: docker-compose up -d"
    exit 1
fi
echo "✓ API is healthy"
echo ""

# 2. Generate sample files if they don't exist
if [ ! -f "${SAMPLES_DIR}/test_small.ply" ]; then
    echo "→ Generating sample point clouds..."
    python3 "${SCRIPT_DIR}/generate_sample_data.py" --output-dir "${SAMPLES_DIR}" 2>&1
    echo "✓ Sample files generated"
else
    echo "✓ Sample files already exist"
fi
echo ""

# 3. Upload each sample
for file in "${SAMPLES_DIR}"/*.ply "${SAMPLES_DIR}"/*.xyz; do
    [ -f "$file" ] || continue
    filename=$(basename "$file")
    filesize=$(stat -f%z "$file" 2>/dev/null || stat --printf="%s" "$file" 2>/dev/null || echo "?")
    
    echo "→ Uploading ${filename} (${filesize} bytes)..."
    response=$(curl -sf -X POST "${API_URL}/api/pointclouds/upload" \
        -F "file=@${file}" \
        -H "Accept: application/json" 2>&1) || {
        echo "  ✗ Upload failed for ${filename}"
        continue
    }
    
    id=$(echo "$response" | grep -o '"id":"[^"]*"' | head -1 | cut -d'"' -f4)
    points=$(echo "$response" | grep -o '"pointCount":[0-9]*' | head -1 | cut -d: -f2)
    echo "  ✓ ${filename} → id=${id}, points=${points}"
done

echo ""
echo "════════════════════════════════════════════"
echo "  Done! Open http://localhost:3000 to view"
echo "════════════════════════════════════════════"
