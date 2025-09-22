/**
 * TurboSnail 3D Model Viewer
 * Interactive 3D model visualization using React Three Fiber
 */

import React, { useRef, useMemo, useEffect, useState } from 'react';
import { Canvas, useFrame, useThree } from '@react-three/fiber';
import { OrbitControls, Grid, Text } from '@react-three/drei';
import * as THREE from 'three';
import { cn } from '@/utils/cn';
import { ModelPreview } from '@/types/api';

interface ModelViewer3DProps {
  modelUrl?: string;
  preview?: ModelPreview;
  className?: string;
  showGrid?: boolean;
  showAxes?: boolean;
  autoRotate?: boolean;
  backgroundColor?: string;
}

function Model({ url }: { url?: string }) {
  const meshRef = useRef<THREE.Mesh>(null);
  const [geometry, setGeometry] = useState<THREE.BufferGeometry | null>(null);

  useEffect(() => {
    if (!url) return;

    // Placeholder geometry - in a real implementation, you'd load the actual model
    // This creates a simple placeholder box to represent the model
    const boxGeometry = new THREE.BoxGeometry(10, 10, 10);
    setGeometry(boxGeometry);

    return () => {
      if (geometry) geometry.dispose();
    };
  }, [url]);

  if (!geometry) return null;

  return (
    <mesh ref={meshRef} geometry={geometry}>
      <meshStandardMaterial color="#0ea5e9" wireframe={false} />
      <meshStandardMaterial color="#0ea5e9" wireframe transparent opacity={0.1} />
    </mesh>
  );
}

function BuildVolume({ size }: { size: { x: number; y: number; z: number } }) {
  return (
    <mesh>
      <boxGeometry args={[size.x, size.y, size.z]} />
      <meshStandardMaterial color="#ffffff" transparent opacity={0.1} wireframe />
    </mesh>
  );
}

function CameraController({ bounds }: { bounds?: ModelPreview['bounds'] }) {
  const { camera } = useThree();
  const controlsRef = useRef<any>();

  useEffect(() => {
    if (bounds && controlsRef.current) {
      // Calculate optimal camera position based on model bounds
      const maxDimension = Math.max(
        bounds.size.x,
        bounds.size.y,
        bounds.size.z
      );

      const distance = maxDimension * 2;
      camera.position.set(distance, distance, distance);
      camera.lookAt(0, 0, 0);

      controlsRef.current.target.set(0, 0, 0);
      controlsRef.current.update();
    }
  }, [bounds, camera]);

  return (
    <OrbitControls
      ref={controlsRef}
      enablePan={true}
      enableZoom={true}
      enableRotate={true}
      minDistance={10}
      maxDistance={500}
      dampingFactor={0.1}
      enableDamping
    />
  );
}

function StatsDisplay({ preview }: { preview?: ModelPreview }) {
  if (!preview) return null;

  return (
    <group position={[0, 15, 0]}>
      <Text
        position={[0, 0, 0]}
        fontSize={1}
        color="#0ea5e9"
        anchorX="center"
        anchorY="middle"
      >
        {`${preview.triangle_count.toLocaleString()} triangles`}
      </Text>
      <Text
        position={[0, -1.5, 0]}
        fontSize={0.8}
        color="#64748b"
        anchorX="center"
        anchorY="middle"
      >
        {`${Math.round(preview.volume)} mm³ volume`}
      </Text>
    </group>
  );
}

export function ModelViewer3D({
  modelUrl,
  preview,
  className,
  showGrid = true,
  showAxes = true,
  autoRotate = false,
  backgroundColor = '#f8fafc'
}: ModelViewer3DProps) {
  const buildVolumeSize = useMemo(() => ({
    x: 220, // Standard build plate size
    y: 220,
    z: 250
  }), []);

  const sceneStyle = useMemo(() => ({
    background: backgroundColor,
  }), [backgroundColor]);

  return (
    <div className={cn('relative w-full h-full min-h-[400px]', className)}>
      <Canvas
        style={sceneStyle}
        camera={{ position: [100, 100, 100], fov: 50 }}
        shadows
      >
        {/* Lighting */}
        <ambientLight intensity={0.6} />
        <directionalLight
          position={[50, 50, 50]}
          intensity={0.8}
          castShadow
          shadow-mapSize-width={2048}
          shadow-mapSize-height={2048}
        />
        <directionalLight
          position={[-50, -50, -50]}
          intensity={0.3}
        />

        {/* Build Volume */}
        <BuildVolume size={buildVolumeSize} />

        {/* Grid */}
        {showGrid && (
          <Grid
            args={[buildVolumeSize.x, buildVolumeSize.y]}
            position={[0, -buildVolumeSize.y / 2 - 0.1, 0]}
            cellSize={10}
            cellThickness={0.5}
            cellColor="#64748b"
            sectionSize={50}
            sectionThickness={1}
            sectionColor="#334155"
            fadeDistance={100}
            fadeStrength={1}
            followCamera={false}
            infiniteGrid={false}
          />
        )}

        {/* Model */}
        <Model url={modelUrl} />

        {/* Camera Controls */}
        <CameraController bounds={preview?.bounds} />

        {/* Stats Display */}
        <StatsDisplay preview={preview} />

        {/* Axes Helper */}
        {showAxes && (
          <group>
            <axesHelper args={[50]} />
            <Text position={[55, 0, 0]} fontSize={2} color="#ef4444">X</Text>
            <Text position={[0, 55, 0]} fontSize={2} color="#22c55e">Y</Text>
            <Text position={[0, 0, 55]} fontSize={2} color="#3b82f6">Z</Text>
          </group>
        )}
      </Canvas>

      {/* View Controls Overlay */}
      <div className="absolute top-4 right-4 bg-background/80 backdrop-blur-sm rounded-lg p-2 space-y-2">
        <button
          onClick={() => {
            // Reset view
            const canvas = document.querySelector('canvas');
            if (canvas) {
              canvas.dispatchEvent(new KeyboardEvent('keydown', { key: 'r' }));
            }
          }}
          className="w-8 h-8 bg-primary/10 hover:bg-primary/20 rounded flex items-center justify-center text-primary"
          title="Reset View"
        >
          🔄
        </button>
        <button
          onClick={() => {
            // Toggle wireframe
            const canvas = document.querySelector('canvas');
            if (canvas) {
              canvas.dispatchEvent(new KeyboardEvent('keydown', { key: 'w' }));
            }
          }}
          className="w-8 h-8 bg-primary/10 hover:bg-primary/20 rounded flex items-center justify-center text-primary"
          title="Toggle Wireframe"
        >
          🔲
        </button>
      </div>

      {/* Loading State */}
      {!modelUrl && !preview && (
        <div className="absolute inset-0 flex items-center justify-center bg-background/50 backdrop-blur-sm">
          <div className="text-center space-y-2">
            <div className="w-12 h-12 border-4 border-primary border-t-transparent rounded-full animate-spin mx-auto" />
            <p className="text-muted-foreground">No model loaded</p>
          </div>
        </div>
      )}
    </div>
  );
}