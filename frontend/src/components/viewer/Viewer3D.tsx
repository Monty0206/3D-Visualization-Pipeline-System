'use client';

import { useRef, useMemo, useEffect, useState, useCallback } from 'react';
import { Canvas, useFrame, useThree } from '@react-three/fiber';
import { OrbitControls, GizmoHelper, GizmoViewport, Grid, Stats } from '@react-three/drei';
import * as THREE from 'three';
import { usePointCloudStore } from '@/store/pointCloudStore';
import { decodePositions, decodeColors } from '@/lib/api';
import { MeasurementTool, ClippingPlane } from './MeasurementTools';

// Custom shader for high-performance point rendering with size attenuation
const pointVertexShader = `
  uniform float pointSize;
  uniform float heightMin;
  uniform float heightRange;
  attribute vec3 color;
  varying vec3 vColor;
  varying float vAlpha;

  void main() {
    vColor = color;
    vAlpha = 1.0;
    
    vec4 mvPosition = modelViewMatrix * vec4(position, 1.0);
    
    // Size attenuation - points get smaller with distance
    gl_PointSize = pointSize * (300.0 / -mvPosition.z);
    gl_PointSize = clamp(gl_PointSize, 1.0, 32.0);
    
    gl_Position = projectionMatrix * mvPosition;
  }
`;

const pointFragmentShader = `
  varying vec3 vColor;
  varying float vAlpha;

  void main() {
    // Circular point shape
    float dist = length(gl_PointCoord - vec2(0.5));
    if (dist > 0.5) discard;
    
    // Soft edge
    float alpha = 1.0 - smoothstep(0.35, 0.5, dist);
    
    gl_FragColor = vec4(vColor, alpha * vAlpha);
  }
`;

/** Point cloud geometry rendered with custom WebGL shaders. */
function PointCloudMesh() {
  const meshRef = useRef<THREE.Points>(null);
  const { previewData, pointSize, showBoundingBox } = usePointCloudStore();
  const { scene } = useThree();

  const { positions, colors, count } = useMemo(() => {
    if (!previewData) return { positions: null, colors: null, count: 0 };

    let pos: Float32Array;
    let col: Float32Array;

    if (previewData.format === 'float64_xyz_rgba' && previewData.positions) {
      pos = decodePositions(previewData.positions);
      col = decodeColors(previewData.colors);
    } else if (previewData.points) {
      // JSON array fallback
      pos = new Float32Array(previewData.points.length * 3);
      col = new Float32Array(previewData.points.length * 3);
      previewData.points.forEach((pt, i) => {
        pos[i * 3] = pt[0];
        pos[i * 3 + 1] = pt[1];
        pos[i * 3 + 2] = pt[2];
        col[i * 3] = 0.5;
        col[i * 3 + 1] = 0.7;
        col[i * 3 + 2] = 1.0;
      });
    } else {
      return { positions: null, colors: null, count: 0 };
    }

    // Center the point cloud
    if (pos.length > 0) {
      let minX = Infinity, minY = Infinity, minZ = Infinity;
      let maxX = -Infinity, maxY = -Infinity, maxZ = -Infinity;
      for (let i = 0; i < pos.length; i += 3) {
        minX = Math.min(minX, pos[i]);
        minY = Math.min(minY, pos[i + 1]);
        minZ = Math.min(minZ, pos[i + 2]);
        maxX = Math.max(maxX, pos[i]);
        maxY = Math.max(maxY, pos[i + 1]);
        maxZ = Math.max(maxZ, pos[i + 2]);
      }
      const cx = (minX + maxX) / 2;
      const cy = (minY + maxY) / 2;
      const cz = (minZ + maxZ) / 2;
      for (let i = 0; i < pos.length; i += 3) {
        pos[i] -= cx;
        pos[i + 1] -= cy;
        pos[i + 2] -= cz;
      }
    }

    return { positions: pos, colors: col, count: pos.length / 3 };
  }, [previewData]);

  // Bounding box helper
  useEffect(() => {
    if (!meshRef.current || !showBoundingBox || !positions) return;
    const geometry = meshRef.current.geometry;
    geometry.computeBoundingBox();
    
    // Remove old bbox helper
    const old = scene.getObjectByName('bbox');
    if (old) scene.remove(old);
    
    if (geometry.boundingBox) {
      const helper = new THREE.Box3Helper(geometry.boundingBox, new THREE.Color(0x00ff88));
      helper.name = 'bbox';
      scene.add(helper);
    }
    
    return () => {
      const old = scene.getObjectByName('bbox');
      if (old) scene.remove(old);
    };
  }, [positions, showBoundingBox, scene]);

  if (!positions || positions.length === 0) return null;

  return (
    <points ref={meshRef}>
      <bufferGeometry>
        <bufferAttribute
          attach="attributes-position"
          count={count}
          array={positions}
          itemSize={3}
        />
        <bufferAttribute
          attach="attributes-color"
          count={count}
          array={colors!}
          itemSize={3}
        />
      </bufferGeometry>
      <shaderMaterial
        vertexShader={pointVertexShader}
        fragmentShader={pointFragmentShader}
        uniforms={{
          pointSize: { value: pointSize },
          heightMin: { value: 0 },
          heightRange: { value: 1 },
        }}
        transparent
        depthWrite={false}
        blending={THREE.NormalBlending}
      />
    </points>
  );
}

/** FPS counter component */
function FPSMonitor({ onFPS }: { onFPS: (fps: number) => void }) {
  const frames = useRef(0);
  const lastTime = useRef(performance.now());

  useFrame(() => {
    frames.current++;
    const now = performance.now();
    if (now - lastTime.current >= 1000) {
      onFPS(frames.current);
      frames.current = 0;
      lastTime.current = now;
    }
  });

  return null;
}

/** Placeholder content when no dataset is loaded */
function EmptyScene() {
  return (
    <group>
      {/* Floating particles as placeholder */}
      <points>
        <bufferGeometry>
          <bufferAttribute
            attach="attributes-position"
            count={2000}
            array={(() => {
              const arr = new Float32Array(2000 * 3);
              for (let i = 0; i < 2000; i++) {
                arr[i * 3] = (Math.random() - 0.5) * 20;
                arr[i * 3 + 1] = (Math.random() - 0.5) * 20;
                arr[i * 3 + 2] = (Math.random() - 0.5) * 20;
              }
              return arr;
            })()}
            itemSize={3}
          />
        </bufferGeometry>
        <pointsMaterial size={0.05} color="#3b82f6" transparent opacity={0.4} />
      </points>
    </group>
  );
}

/** Main 3D viewer component. */
export function Viewer3D() {
  const [fps, setFPS] = useState(0);
  const {
    previewData, showGrid, showAxes, backgroundColor,
    measureMode, setMeasureMode, setLastMeasurement, lastMeasurement,
    clippingEnabled, clippingAxis, clippingPosition,
  } = usePointCloudStore();

  return (
    <div className="w-full h-full relative">
      <Canvas
        camera={{ position: [15, 15, 15], fov: 60, near: 0.1, far: 10000 }}
        gl={{
          antialias: true,
          powerPreference: 'high-performance',
          alpha: false,
        }}
        style={{ background: backgroundColor }}
        dpr={[1, 2]}
      >
        {/* Performance monitor */}
        <FPSMonitor onFPS={setFPS} />

        {/* Lighting */}
        <ambientLight intensity={0.6} />
        <directionalLight position={[10, 20, 10]} intensity={0.8} />

        {/* Controls */}
        <OrbitControls
          enableDamping
          dampingFactor={0.1}
          rotateSpeed={0.5}
          panSpeed={0.5}
          zoomSpeed={1.2}
          minDistance={0.1}
          maxDistance={1000}
        />

        {/* Grid */}
        {showGrid && (
          <Grid
            args={[100, 100]}
            cellSize={1}
            cellThickness={0.5}
            cellColor="#334155"
            sectionSize={5}
            sectionThickness={1}
            sectionColor="#475569"
            fadeDistance={50}
            infiniteGrid
            position={[0, -0.01, 0]}
          />
        )}

        {/* Axes helper */}
        {showAxes && (
          <GizmoHelper alignment="bottom-left" margin={[80, 80]}>
            <GizmoViewport axisColors={['#ef4444', '#22c55e', '#3b82f6']} labelColor="white" />
          </GizmoHelper>
        )}

        {/* Point Cloud or Placeholder */}
        {previewData ? <PointCloudMesh /> : <EmptyScene />}

        {/* Measurement Tool (click-to-measure distance) */}
        <MeasurementTool enabled={measureMode} onMeasurement={setLastMeasurement} />

        {/* Clipping Plane */}
        <ClippingPlane
          enabled={clippingEnabled}
          axis={clippingAxis}
          position={clippingPosition}
        />
      </Canvas>

      {/* FPS Counter */}
      <div className="absolute bottom-4 right-4 z-10 stat-badge">
        <span className={fps >= 30 ? 'text-green-400' : fps >= 15 ? 'text-yellow-400' : 'text-red-400'}>
          {fps} FPS
        </span>
        {previewData && (
          <span className="text-[var(--text-secondary)] ml-2">
            | {previewData.pointCount.toLocaleString()} pts rendered
          </span>
        )}
      </div>

      {/* Measurement Toolbar */}
      <div className="absolute top-4 right-4 z-10 flex flex-col gap-1.5">
        <button
          onClick={() => setMeasureMode(!measureMode)}
          className={`p-2 rounded-lg border transition-all ${
            measureMode
              ? 'bg-blue-600/20 border-blue-500/50 text-blue-400'
              : 'bg-[var(--bg-secondary)]/80 border-[var(--border)] text-[var(--text-secondary)] hover:text-[var(--text-primary)]'
          }`}
          title="Measure distance (click two points)"
        >
          <svg width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2">
            <path d="M2 12h5l3-9 4 18 3-9h5" />
          </svg>
        </button>
      </div>

      {/* Measurement Result */}
      {lastMeasurement !== null && (
        <div className="absolute top-4 left-1/2 -translate-x-1/2 z-10 stat-badge">
          <span className="text-yellow-400 font-bold">{lastMeasurement.toFixed(3)} m</span>
          <span className="text-[var(--text-secondary)] ml-2">distance</span>
        </div>
      )}

      {/* Empty state message */}
      {!previewData && (
        <div className="absolute inset-0 flex items-center justify-center pointer-events-none z-10">
          <div className="text-center">
            <div className="text-6xl mb-4 opacity-30">☁️</div>
            <h2 className="text-xl font-semibold text-[var(--text-secondary)]">
              No Point Cloud Loaded
            </h2>
            <p className="text-sm text-[var(--text-secondary)] mt-2">
              Upload a .PLY or .XYZ file to get started
            </p>
          </div>
        </div>
      )}
    </div>
  );
}
