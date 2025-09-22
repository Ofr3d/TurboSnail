/**
 * TurboSnail Main Application Component
 * Complete designer-friendly 3D slicing interface
 */

import React, { useEffect, useState } from 'react';
import { DesignSystemProvider, useDesignSystem } from './design-system/DesignSystemProvider';
import { Card, CardContent, CardDescription, CardHeader, CardTitle } from './design-system/Card';
import { Button } from './design-system/Button';
import { FileUploader } from './file-upload/FileUploader';
import { ModelViewer3D } from './model-viewer/ModelViewer3D';
import { SlicingProgress, Progress } from './design-system/Progress';
import { useSlicingStore } from '@/stores/slicing-store';
import { Settings, FileText, Download, RotateCcw, Palette } from 'lucide-react';
import { cn } from '@/utils/cn';

function TurboSnailAppContent() {
  const {
    currentModel,
    jobs,
    activeJobId,
    settings,
    ui,
    systemStatus,
    isConnected,
    isProcessing,
    actions
  } = useSlicingStore();

  const { theme, toggleTheme } = useDesignSystem();
  const activeJob = activeJobId ? jobs.get(activeJobId) : null;

  useEffect(() => {
    // Initialize the application
    actions.loadConfiguration();
    actions.checkSystemStatus();
    actions.connectWebSocket();

    return () => {
      actions.disconnectWebSocket();
    };
  }, []);

  const handleFileUploaded = async (preview: any) => {
    if (currentModel.file) {
      try {
        await actions.uploadModel(currentModel.file);
      } catch (error) {
        console.error('Failed to process uploaded file:', error);
      }
    }
  };

  const handleStartSlicing = async () => {
    try {
      await actions.startSlicing(settings);
    } catch (error) {
      console.error('Failed to start slicing:', error);
    }
  };

  const handleDownloadGcode = async () => {
    if (activeJobId) {
      try {
        await actions.downloadGcode(activeJobId);
      } catch (error) {
        console.error('Failed to download G-code:', error);
      }
    }
  };

  return (
    <div className="min-h-screen bg-background">
      {/* Header */}
      <header className="border-b bg-card">
        <div className="container mx-auto px-4 py-4">
          <div className="flex items-center justify-between">
            <div className="flex items-center space-x-3">
              <div className="w-8 h-8 bg-primary rounded-lg flex items-center justify-center">
                <span className="text-white font-bold text-sm">TS</span>
              </div>
              <div>
                <h1 className="text-xl font-bold">TurboSnail</h1>
                <p className="text-sm text-muted-foreground">Designer-Friendly 3D Slicer</p>
              </div>
            </div>

            <div className="flex items-center space-x-4">
              {/* Connection Status */}
              <div className={cn(
                'flex items-center space-x-2 px-3 py-1 rounded-full text-sm',
                isConnected ? 'bg-success/10 text-success' : 'bg-destructive/10 text-destructive'
              )}>
                <div className={cn(
                  'w-2 h-2 rounded-full',
                  isConnected ? 'bg-success' : 'bg-destructive'
                )} />
                <span>{isConnected ? 'Connected' : 'Disconnected'}</span>
              </div>

              {/* Theme Toggle */}
              <Button
                variant="outline"
                size="icon"
                onClick={toggleTheme}
              >
                {theme.mode === 'light' ? '🌙' : '☀️'}
              </Button>
            </div>
          </div>
        </div>
      </header>

      {/* Main Content */}
      <main className="container mx-auto px-4 py-6">
        <div className="grid grid-cols-1 lg:grid-cols-3 gap-6">
          {/* Left Panel - Model Upload & Settings */}
          <div className="lg:col-span-1 space-y-6">
            {/* File Upload */}
            <Card>
              <CardHeader>
                <CardTitle className="flex items-center space-x-2">
                  <FileText className="w-5 h-5" />
                  <span>Upload Model</span>
                </CardTitle>
                <CardDescription>
                  Upload your 3D model in STL, OBJ, 3MF, PLY, or STEP format
                </CardDescription>
              </CardHeader>
              <CardContent>
                <FileUploader
                  onFileUploaded={handleFileUploaded}
                  onError={(error) => console.error('Upload error:', error)}
                />
              </CardContent>
            </Card>

            {/* Quick Settings */}
            <Card>
              <CardHeader>
                <CardTitle className="flex items-center space-x-2">
                  <Settings className="w-5 h-5" />
                  <span>Quick Settings</span>
                </CardTitle>
              </CardHeader>
              <CardContent className="space-y-4">
                {/* Layer Height */}
                <div>
                  <label className="text-sm font-medium mb-2 block">
                    Layer Height: {settings.layer_height}mm
                  </label>
                  <input
                    type="range"
                    min="0.1"
                    max="0.4"
                    step="0.05"
                    value={settings.layer_height}
                    onChange={(e) => actions.updateSettings({ layer_height: parseFloat(e.target.value) })}
                    className="w-full"
                  />
                </div>

                {/* Infill Density */}
                <div>
                  <label className="text-sm font-medium mb-2 block">
                    Infill: {settings.infill_density}%
                  </label>
                  <input
                    type="range"
                    min="0"
                    max="100"
                    step="5"
                    value={settings.infill_density}
                    onChange={(e) => actions.updateSettings({ infill_density: parseFloat(e.target.value) })}
                    className="w-full"
                  />
                </div>

                {/* Print Speed */}
                <div>
                  <label className="text-sm font-medium mb-2 block">
                    Print Speed: {settings.print_speed}mm/s
                  </label>
                  <input
                    type="range"
                    min="20"
                    max="120"
                    step="10"
                    value={settings.print_speed}
                    onChange={(e) => actions.updateSettings({ print_speed: parseFloat(e.target.value) })}
                    className="w-full"
                  />
                </div>

                {/* Support Toggle */}
                <div className="flex items-center justify-between">
                  <label className="text-sm font-medium">Enable Supports</label>
                  <Button
                    variant={settings.enable_supports ? 'default' : 'outline'}
                    size="sm"
                    onClick={() => actions.updateSettings({ enable_supports: !settings.enable_supports })}
                  >
                    {settings.enable_supports ? 'On' : 'Off'}
                  </Button>
                </div>
              </CardContent>
            </Card>

            {/* Action Buttons */}
            <Card>
              <CardContent className="pt-6">
                <div className="space-y-3">
                  <Button
                    onClick={handleStartSlicing}
                    disabled={!currentModel.file || isProcessing || !!activeJob}
                    className="w-full"
                    size="lg"
                  >
                    {isProcessing ? (
                      <>
                        <RotateCcw className="w-4 h-4 mr-2 animate-spin" />
                        Processing...
                      </>
                    ) : (
                      'Start Slicing'
                    )}
                  </Button>

                  {activeJob && (
                    <Button
                      variant="outline"
                      onClick={handleDownloadGcode}
                      disabled={!activeJob.completed}
                      className="w-full"
                    >
                      <Download className="w-4 h-4 mr-2" />
                      Download G-code
                    </Button>
                  )}
                </div>
              </CardContent>
            </Card>
          </div>

          {/* Center Panel - 3D Viewer */}
          <div className="lg:col-span-1">
            <Card className="h-full">
              <CardHeader>
                <CardTitle className="flex items-center space-x-2">
                  <Palette className="w-5 h-5" />
                  <span>3D Preview</span>
                </CardTitle>
              </CardHeader>
              <CardContent className="p-0 h-[600px]">
                <ModelViewer3D
                  preview={currentModel.preview}
                  className="h-full"
                  showGrid={true}
                  showAxes={true}
                  autoRotate={false}
                />
              </CardContent>
            </Card>
          </div>

          {/* Right Panel - Progress & Status */}
          <div className="lg:col-span-1 space-y-6">
            {/* Active Job Progress */}
            {activeJob && (
              <Card>
                <CardHeader>
                  <CardTitle>Slicing Progress</CardTitle>
                  <CardDescription>
                    Job ID: {activeJob.id}
                  </CardDescription>
                </CardHeader>
                <CardContent>
                  <SlicingProgress
                    progress={{
                      job_id: activeJob.id,
                      progress: activeJob.progress,
                      message: activeJob.status_message,
                      timestamp: activeJob.start_time,
                      stage: activeJob.completed ? 'completed' : 'slicing',
                      details: {
                        estimated_time_remaining: activeJob.estimated_time_remaining,
                      },
                    }}
                  />
                </CardContent>
              </Card>
            )}

            {/* System Status */}
            {systemStatus && (
              <Card>
                <CardHeader>
                  <CardTitle>System Status</CardTitle>
                </CardHeader>
                <CardContent className="space-y-4">
                  <div className="grid grid-cols-2 gap-4 text-sm">
                    <div>
                      <span className="text-muted-foreground">Version:</span>
                      <div className="font-medium">{systemStatus.version}</div>
                    </div>
                    <div>
                      <span className="text-muted-foreground">Uptime:</span>
                      <div className="font-medium">{Math.round(systemStatus.uptime / 3600)}h</div>
                    </div>
                    <div>
                      <span className="text-muted-foreground">CPU Usage:</span>
                      <div className="font-medium">{systemStatus.cpu_usage.toFixed(1)}%</div>
                    </div>
                    <div>
                      <span className="text-muted-foreground">Memory:</span>
                      <div className="font-medium">{(systemStatus.memory_usage / 1024).toFixed(1)}GB</div>
                    </div>
                  </div>

                  <div>
                    <span className="text-muted-foreground text-sm">Capabilities:</span>
                    <div className="flex flex-wrap gap-2 mt-2">
                      {systemStatus.capabilities.gpu_acceleration && (
                        <span className="px-2 py-1 bg-primary/10 text-primary rounded text-xs">
                          GPU Acceleration
                        </span>
                      )}
                      {systemStatus.capabilities.multi_material && (
                        <span className="px-2 py-1 bg-primary/10 text-primary rounded text-xs">
                          Multi-Material
                        </span>
                      )}
                      {systemStatus.capabilities.ai_optimization && (
                        <span className="px-2 py-1 bg-primary/10 text-primary rounded text-xs">
                          AI Optimization
                        </span>
                      )}
                    </div>
                  </div>
                </CardContent>
              </Card>
            )}

            {/* Recent Jobs */}
            <Card>
              <CardHeader>
                <CardTitle>Recent Jobs</CardTitle>
              </CardHeader>
              <CardContent>
                {jobs.size === 0 ? (
                  <p className="text-muted-foreground text-sm">No jobs yet</p>
                ) : (
                  <div className="space-y-2">
                    {Array.from(jobs.values()).slice(-5).map((job) => (
                      <div key={job.id} className="flex items-center justify-between p-2 bg-muted rounded">
                        <div className="flex-1">
                          <div className="text-sm font-medium">{job.id.substring(0, 8)}</div>
                          <div className="text-xs text-muted-foreground">{job.status_message}</div>
                        </div>
                        <div className="text-right">
                          <div className="text-sm">{Math.round(job.progress)}%</div>
                          <div className="text-xs text-muted-foreground">
                            {job.completed ? '✅' : job.cancelled ? '❌' : '⏳'}
                          </div>
                        </div>
                      </div>
                    ))}
                  </div>
                )}
              </CardContent>
            </Card>
          </div>
        </div>
      </main>
    </div>
  );
}

export function TurboSnailApp() {
  return (
    <DesignSystemProvider>
      <TurboSnailAppContent />
    </DesignSystemProvider>
  );
}