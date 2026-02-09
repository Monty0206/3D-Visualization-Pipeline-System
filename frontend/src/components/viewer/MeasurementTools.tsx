'use client';

import { useRef, useState, useCallback, useEffect } from 'react';
import { useThree, useFrame } from '@react-three/fiber';
import * as THREE from 'three';

// ─── Types ───────────────────────────────────────────────────
interface MeasurePoint {
  position: THREE.Vector3;
  worldPosition: THREE.Vector3;
}

interface MeasurementToolsProps {
  enabled: boolean;
  onMeasurement?: (distance: number) => void;
}

// ─── Distance Measurement Tool ───────────────────────────────
export function MeasurementTool({ enabled, onMeasurement }: MeasurementToolsProps) {
  const { scene, camera, raycaster, gl } = useThree();
  const [points, setPoints] = useState<THREE.Vector3[]>([]);
  const lineRef = useRef<THREE.Line>(null);
  const markerGroupRef = useRef<THREE.Group>(null);

  // Raycasting against point cloud
  const getIntersection = useCallback(
    (event: MouseEvent): THREE.Vector3 | null => {
      const rect = gl.domElement.getBoundingClientRect();
      const mouse = new THREE.Vector2(
        ((event.clientX - rect.left) / rect.width) * 2 - 1,
        -((event.clientY - rect.top) / rect.height) * 2 + 1
      );

      raycaster.setFromCamera(mouse, camera);
      raycaster.params.Points = { threshold: 0.5 };

      const pointClouds = scene.children.filter(
        (c) => c instanceof THREE.Points || c.type === 'Points'
      );

      for (const pc of pointClouds) {
        const intersects = raycaster.intersectObject(pc, true);
        if (intersects.length > 0) {
          return intersects[0].point.clone();
        }
      }

      // Fallback: intersect with ground plane
      const plane = new THREE.Plane(new THREE.Vector3(0, 1, 0), 0);
      const target = new THREE.Vector3();
      raycaster.ray.intersectPlane(plane, target);
      return target.lengthSq() > 0 ? target : null;
    },
    [camera, gl, raycaster, scene]
  );

  useEffect(() => {
    if (!enabled) {
      setPoints([]);
      return;
    }

    const handleClick = (event: MouseEvent) => {
      // Only handle left-click, not during orbit
      if (event.button !== 0) return;

      const point = getIntersection(event);
      if (!point) return;

      setPoints((prev) => {
        if (prev.length >= 2) {
          // Start a new measurement
          return [point];
        }
        const updated = [...prev, point];
        if (updated.length === 2) {
          const dist = updated[0].distanceTo(updated[1]);
          onMeasurement?.(dist);
        }
        return updated;
      });
    };

    const canvas = gl.domElement;
    canvas.addEventListener('click', handleClick);
    canvas.style.cursor = enabled ? 'crosshair' : 'default';

    return () => {
      canvas.removeEventListener('click', handleClick);
      canvas.style.cursor = 'default';
    };
  }, [enabled, getIntersection, gl, onMeasurement]);

  if (!enabled || points.length === 0) return null;

  const lineGeometry = new THREE.BufferGeometry();
  if (points.length === 2) {
    lineGeometry.setFromPoints(points);
  }

  return (
    <group ref={markerGroupRef}>
      {/* Measurement markers */}
      {points.map((pt, i) => (
        <mesh key={i} position={pt}>
          <sphereGeometry args={[0.15, 16, 16]} />
          <meshBasicMaterial color={i === 0 ? '#3b82f6' : '#ef4444'} />
        </mesh>
      ))}

      {/* Line between points */}
      {points.length === 2 && (
        <line>
          <bufferGeometry>
            <bufferAttribute
              attach="attributes-position"
              count={2}
              array={new Float32Array([
                points[0].x, points[0].y, points[0].z,
                points[1].x, points[1].y, points[1].z,
              ])}
              itemSize={3}
            />
          </bufferGeometry>
          <lineBasicMaterial color="#fbbf24" linewidth={2} />
        </line>
      )}

      {/* Distance label at midpoint */}
      {points.length === 2 && (
        <MidpointLabel a={points[0]} b={points[1]} />
      )}
    </group>
  );
}

/** Sprite-based label at the midpoint of a measurement.  */
function MidpointLabel({ a, b }: { a: THREE.Vector3; b: THREE.Vector3 }) {
  const spriteRef = useRef<THREE.Sprite>(null);
  const [texture, setTexture] = useState<THREE.CanvasTexture | null>(null);
  const distance = a.distanceTo(b);
  const mid = a.clone().add(b).multiplyScalar(0.5);
  mid.y += 0.5; // Offset above the line

  useFrame(({ camera }) => {
    if (spriteRef.current) {
      spriteRef.current.lookAt(camera.position);
    }
  });

  // Create a canvas-based text texture (with rounded rect fallback)
  useEffect(() => {
    const canvas = document.createElement('canvas');
    canvas.width = 256;
    canvas.height = 64;
    const ctx = canvas.getContext('2d');
    if (!ctx) return;
    ctx.clearRect(0, 0, 256, 64);
    ctx.fillStyle = 'rgba(0, 0, 0, 0.8)';
    // Draw rounded rectangle (manual fallback for ctx.roundRect)
    const r = 12;
    ctx.beginPath();
    ctx.moveTo(r, 0);
    ctx.lineTo(256 - r, 0);
    ctx.quadraticCurveTo(256, 0, 256, r);
    ctx.lineTo(256, 64 - r);
    ctx.quadraticCurveTo(256, 64, 256 - r, 64);
    ctx.lineTo(r, 64);
    ctx.quadraticCurveTo(0, 64, 0, 64 - r);
    ctx.lineTo(0, r);
    ctx.quadraticCurveTo(0, 0, r, 0);
    ctx.closePath();
    ctx.fill();
    ctx.font = 'bold 28px sans-serif';
    ctx.fillStyle = '#fbbf24';
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(`${distance.toFixed(2)} m`, 128, 32);
    const tex = new THREE.CanvasTexture(canvas);
    setTexture(tex);
    // Clean up texture on unmount
    return () => {
      tex.dispose();
    };
  }, [distance]);

  return (
    <sprite ref={spriteRef} position={mid} scale={[2, 0.5, 1]}>
      {/* 'attach="material"' is required for react-three-fiber spriteMaterial */}
      {texture && (
        <spriteMaterial attach="material" map={texture} transparent depthTest={false} />
      )}
    </sprite>
  );
}

// ─── Clipping Plane Controls ─────────────────────────────────
interface ClippingPlaneProps {
  enabled: boolean;
  axis: 'x' | 'y' | 'z';
  position: number;
  invert?: boolean;
}

export function ClippingPlane({ enabled, axis, position, invert = false }: ClippingPlaneProps) {
  const { gl } = useThree();

  useEffect(() => {
    if (!enabled) {
      gl.clippingPlanes = [];
      return;
    }

    const normal = new THREE.Vector3(
      axis === 'x' ? 1 : 0,
      axis === 'y' ? 1 : 0,
      axis === 'z' ? 1 : 0
    );
    if (invert) normal.negate();

    const plane = new THREE.Plane(normal, -position);
    gl.clippingPlanes = [plane];
    gl.localClippingEnabled = true;

    return () => {
      gl.clippingPlanes = [];
    };
  }, [enabled, axis, position, invert, gl]);

  return null;
}
