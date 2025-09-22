/**
 * TurboSnail Progress Component
 * Real-time progress indicators with detailed status information
 */

import React from 'react';
import { cn } from '@/utils/cn';
import { ProgressUpdate } from '@/types/api';

export interface ProgressProps {
  value: number;
  max?: number;
  size?: 'sm' | 'md' | 'lg';
  variant?: 'default' | 'secondary' | 'destructive' | 'warning';
  showLabel?: boolean;
  label?: string;
  className?: string;
}

const Progress = React.forwardRef<HTMLDivElement, ProgressProps>(
  ({
    value,
    max = 100,
    size = 'md',
    variant = 'default',
    showLabel = true,
    label,
    className
  }, ref) => {
    const percentage = Math.min(Math.max((value / max) * 100, 0), 100);

    const sizeClasses = {
      sm: 'h-1',
      md: 'h-2',
      lg: 'h-3',
    };

    const variantClasses = {
      default: 'bg-primary',
      secondary: 'bg-secondary',
      destructive: 'bg-destructive',
      warning: 'bg-warning',
    };

    return (
      <div ref={ref} className={cn('space-y-2', className)}>
        {showLabel && (
          <div className="flex justify-between text-sm">
            <span className="text-sm font-medium">{label || 'Progress'}</span>
            <span className="text-muted-foreground">{Math.round(percentage)}%</span>
          </div>
        )}
        <div className={cn(
          'w-full bg-secondary rounded-full overflow-hidden',
          sizeClasses[size]
        )}>
          <div
            className={cn(
              'h-full transition-all duration-300 ease-out rounded-full',
              variantClasses[variant]
            )}
            style={{ width: `${percentage}%` }}
          />
        </div>
      </div>
    );
  }
);

Progress.displayName = 'Progress';

export interface SlicingProgressProps {
  progress: ProgressUpdate;
  className?: string;
}

export function SlicingProgress({ progress, className }: SlicingProgressProps) {
  const getStageIcon = (stage: ProgressUpdate['stage']) => {
    switch (stage) {
      case 'uploading':
        return '📤';
      case 'slicing':
        return '🔪';
      case 'generating':
        return '⚡';
      case 'completed':
        return '✅';
      case 'error':
        return '❌';
      default:
        return '⏳';
    }
  };

  const getStageColor = (stage: ProgressUpdate['stage']) => {
    switch (stage) {
      case 'uploading':
        return 'text-blue-500';
      case 'slicing':
        return 'text-primary';
      case 'generating':
        return 'text-warning';
      case 'completed':
        return 'text-success';
      case 'error':
        return 'text-destructive';
      default:
        return 'text-muted-foreground';
    }
  };

  return (
    <div className={cn('space-y-4', className)}>
      {/* Main Progress Bar */}
      <Progress
        value={progress.progress}
        label={`${getStageIcon(progress.stage)} ${progress.message}`}
        variant={progress.stage === 'error' ? 'destructive' :
                progress.stage === 'completed' ? 'default' :
                progress.stage === 'generating' ? 'warning' : 'default'}
      />

      {/* Detailed Progress Information */}
      {progress.details && (
        <div className="grid grid-cols-2 md:grid-cols-4 gap-4 text-sm">
          {progress.details.current_layer !== undefined && progress.details.total_layers !== undefined && (
            <div className="text-center p-3 bg-muted rounded-lg">
              <div className="text-2xl font-bold text-primary">
                {progress.details.current_layer}/{progress.details.total_layers}
              </div>
              <div className="text-muted-foreground">Layers</div>
            </div>
          )}

          {progress.details.triangles_processed !== undefined && progress.details.total_triangles !== undefined && (
            <div className="text-center p-3 bg-muted rounded-lg">
              <div className="text-2xl font-bold text-primary">
                {Math.round((progress.details.triangles_processed / progress.details.total_triangles) * 100)}%
              </div>
              <div className="text-muted-foreground">Triangles</div>
            </div>
          )}

          {progress.details.estimated_time_remaining !== undefined && (
            <div className="text-center p-3 bg-muted rounded-lg">
              <div className="text-2xl font-bold text-primary">
                {formatTime(progress.details.estimated_time_remaining)}
              </div>
              <div className="text-muted-foreground">Time Left</div>
            </div>
          )}

          <div className="text-center p-3 bg-muted rounded-lg">
            <div className="text-2xl font-bold text-primary">
              {Math.round(progress.progress)}%
            </div>
            <div className="text-muted-foreground">Complete</div>
          </div>
        </div>
      )}

      {/* Status Message */}
      <div className={cn(
        'flex items-center space-x-2 p-3 rounded-lg',
        progress.stage === 'error' ? 'bg-destructive/10 text-destructive' :
        progress.stage === 'completed' ? 'bg-success/10 text-success' :
        'bg-primary/10 text-primary'
      )}>
        <span className={getStageColor(progress.stage)}>
          {getStageIcon(progress.stage)}
        </span>
        <span className="font-medium">{progress.message}</span>
      </div>
    </div>
  );
}

function formatTime(seconds: number): string {
  const hours = Math.floor(seconds / 3600);
  const minutes = Math.floor((seconds % 3600) / 60);
  const secs = Math.floor(seconds % 60);

  if (hours > 0) {
    return `${hours}h ${minutes}m`;
  } else if (minutes > 0) {
    return `${minutes}m ${secs}s`;
  } else {
    return `${secs}s`;
  }
}

export { Progress };