/**
 * TurboSnail UI Component Library Entry Point
 * Designer-friendly React components for 3D slicing operations
 */

// Design System Components
export { DesignSystemProvider, useDesignSystem } from './components/design-system/DesignSystemProvider';
export { Button, buttonVariants } from './components/design-system/Button';
export { Card, CardHeader, CardFooter, CardTitle, CardDescription, CardContent } from './components/design-system/Card';
export { Progress, SlicingProgress } from './components/design-system/Progress';

// Feature Components
export { FileUploader } from './components/file-upload/FileUploader';
export { ModelViewer3D } from './components/model-viewer/ModelViewer3D';
export { TurboSnailApp } from './components/TurboSnailApp';

// API Client
export { TurboSnailClient, turboSnailClient } from './api/turbo-snail-client';

// State Management
export { useSlicingStore } from './stores/slicing-store';

// Types
export * from './types/api';

// Utilities
export { cn } from './utils/cn';

// Version
export const version = '1.0.0';