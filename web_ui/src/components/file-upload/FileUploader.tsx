/**
 * TurboSnail File Uploader Component
 * Drag-and-drop file upload with validation and preview generation
 */

import React, { useCallback, useState, useRef } from 'react';
import { useDropzone } from 'react-dropzone';
import { Upload, File, X, CheckCircle, AlertCircle, Image as ImageIcon } from 'lucide-react';
import { cn } from '@/utils/cn';
import { Button } from '@/components/design-system/Button';
import { turboSnailClient } from '@/api/turbo-snail-client';
import { ModelPreview } from '@/types/api';

export interface FileUploadProps {
  onFileUploaded?: (preview: ModelPreview) => void;
  onError?: (error: string) => void;
  className?: string;
  acceptedFormats?: string[];
  maxSize?: number; // in MB
}

const SUPPORTED_FORMATS = ['.stl', '.obj', '.3mf', '.ply', '.step'];
const DEFAULT_MAX_SIZE = 100; // 100MB

export function FileUploader({
  onFileUploaded,
  onError,
  className,
  acceptedFormats = SUPPORTED_FORMATS,
  maxSize = DEFAULT_MAX_SIZE
}: FileUploadProps) {
  const [isUploading, setIsUploading] = useState(false);
  const [uploadProgress, setUploadProgress] = useState(0);
  const [uploadedFile, setUploadedFile] = useState<File | null>(null);
  const [preview, setPreview] = useState<ModelPreview | null>(null);
  const [error, setError] = useState<string | null>(null);
  const fileInputRef = useRef<HTMLInputElement>(null);

  const onDrop = useCallback(async (acceptedFiles: File[]) => {
    if (acceptedFiles.length === 0) return;

    const file = acceptedFiles[0];
    setUploadedFile(file);
    setError(null);
    setIsUploading(true);
    setUploadProgress(0);

    try {
      // Validate file
      const fileExtension = '.' + file.name.split('.').pop()?.toLowerCase();
      if (!acceptedFormats.includes(fileExtension)) {
        throw new Error(`Unsupported file format: ${fileExtension}`);
      }

      if (file.size > maxSize * 1024 * 1024) {
        throw new Error(`File too large. Maximum size: ${maxSize}MB`);
      }

      // Simulate upload progress
      const progressInterval = setInterval(() => {
        setUploadProgress(prev => {
          if (prev >= 90) {
            clearInterval(progressInterval);
            return 90;
          }
          return prev + 10;
        });
      }, 100);

      // Upload file to TurboSnail backend
      const response = await turboSnailClient.uploadModel(file);

      clearInterval(progressInterval);
      setUploadProgress(100);

      if (response.success) {
        // Extract preview from response if available
        const modelPreview: ModelPreview = response.data_json ?
          JSON.parse(response.data_json) : {
            bounds: { min: { x: 0, y: 0, z: 0 }, max: { x: 100, y: 100, z: 100 }, size: { x: 100, y: 100, z: 100 } },
            triangle_count: 0,
            volume: 0,
            surface_area: 0
          };

        setPreview(modelPreview);
        onFileUploaded?.(modelPreview);
      } else {
        throw new Error(response.message || 'Upload failed');
      }
    } catch (err) {
      const errorMessage = err instanceof Error ? err.message : 'Upload failed';
      setError(errorMessage);
      onError?.(errorMessage);
    } finally {
      setIsUploading(false);
      setTimeout(() => setUploadProgress(0), 1000);
    }
  }, [acceptedFormats, maxSize, onFileUploaded, onError]);

  const { getRootProps, getInputProps, isDragActive, isDragAccept, isDragReject } = useDropzone({
    onDrop,
    accept: {
      'model/stl': ['.stl'],
      'model/obj': ['.obj'],
      'model/3mf': ['.3mf'],
      'model/ply': ['.ply'],
      'model/step': ['.step']
    },
    multiple: false,
    disabled: isUploading
  });

  const clearFile = () => {
    setUploadedFile(null);
    setPreview(null);
    setError(null);
    if (fileInputRef.current) {
      fileInputRef.current.value = '';
    }
  };

  const formatFileSize = (bytes: number): string => {
    if (bytes === 0) return '0 Bytes';
    const k = 1024;
    const sizes = ['Bytes', 'KB', 'MB', 'GB'];
    const i = Math.floor(Math.log(bytes) / Math.log(k));
    return parseFloat((bytes / Math.pow(k, i)).toFixed(2)) + ' ' + sizes[i];
  };

  return (
    <div className={cn('space-y-4', className)}>
      {/* Upload Zone */}
      {!uploadedFile && (
        <div
          {...getRootProps()}
          className={cn(
            'border-2 border-dashed rounded-lg p-8 text-center cursor-pointer transition-colors',
            isDragActive && 'border-primary bg-primary/5',
            isDragAccept && 'border-success bg-success/5',
            isDragReject && 'border-destructive bg-destructive/5',
            isUploading && 'pointer-events-none opacity-50',
            error && 'border-destructive bg-destructive/5'
          )}
        >
          <input {...getInputProps()} ref={fileInputRef} />

          <div className="space-y-4">
            <div className="mx-auto w-12 h-12 bg-primary/10 rounded-full flex items-center justify-center">
              <Upload className="w-6 h-6 text-primary" />
            </div>

            <div>
              <p className="text-lg font-medium">
                {isDragActive ? 'Drop your 3D model here' : 'Upload 3D Model'}
              </p>
              <p className="text-sm text-muted-foreground mt-1">
                Drag and drop your STL, OBJ, 3MF, PLY, or STEP file here
              </p>
            </div>

            <div className="space-y-2">
              <Button type="button" variant="outline" disabled={isUploading}>
                {isUploading ? 'Uploading...' : 'Browse Files'}
              </Button>

              <p className="text-xs text-muted-foreground">
                Supported formats: {acceptedFormats.join(', ')} • Max size: {maxSize}MB
              </p>
            </div>
          </div>

          {/* Upload Progress */}
          {isUploading && (
            <div className="mt-4">
              <div className="flex justify-between text-sm mb-2">
                <span>Uploading...</span>
                <span>{uploadProgress}%</span>
              </div>
              <div className="w-full bg-secondary rounded-full h-2">
                <div
                  className="bg-primary h-2 rounded-full transition-all duration-300"
                  style={{ width: `${uploadProgress}%` }}
                />
              </div>
            </div>
          )}
        </div>
      )}

      {/* Uploaded File Info */}
      {uploadedFile && (
        <div className="border rounded-lg p-4 space-y-4">
          <div className="flex items-center justify-between">
            <div className="flex items-center space-x-3">
              <div className="w-10 h-10 bg-primary/10 rounded-lg flex items-center justify-center">
                <File className="w-5 h-5 text-primary" />
              </div>
              <div>
                <p className="font-medium">{uploadedFile.name}</p>
                <p className="text-sm text-muted-foreground">
                  {formatFileSize(uploadedFile.size)}
                </p>
              </div>
            </div>

            <div className="flex items-center space-x-2">
              {error ? (
                <AlertCircle className="w-5 h-5 text-destructive" />
              ) : preview ? (
                <CheckCircle className="w-5 h-5 text-success" />
              ) : (
                <div className="w-5 h-5 border-2 border-primary border-t-transparent rounded-full animate-spin" />
              )}

              <Button
                variant="ghost"
                size="icon"
                onClick={clearFile}
                className="h-8 w-8"
              >
                <X className="w-4 h-4" />
              </Button>
            </div>
          </div>

          {error && (
            <div className="bg-destructive/10 text-destructive p-3 rounded-lg text-sm">
              {error}
            </div>
          )}

          {/* Model Preview */}
          {preview && (
            <div className="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-4 gap-4 p-4 bg-muted rounded-lg">
              <div className="text-center">
                <div className="text-2xl font-bold text-primary">
                  {Math.round(preview.volume)} mm³
                </div>
                <div className="text-sm text-muted-foreground">Volume</div>
              </div>

              <div className="text-center">
                <div className="text-2xl font-bold text-primary">
                  {preview.triangle_count.toLocaleString()}
                </div>
                <div className="text-sm text-muted-foreground">Triangles</div>
              </div>

              <div className="text-center">
                <div className="text-2xl font-bold text-primary">
                  {Math.round(preview.surface_area)} mm²
                </div>
                <div className="text-sm text-muted-foreground">Surface Area</div>
              </div>

              <div className="text-center">
                <div className="text-lg font-bold text-primary">
                  {preview.bounds.size.x.toFixed(1)} × {preview.bounds.size.y.toFixed(1)} × {preview.bounds.size.z.toFixed(1)}
                </div>
                <div className="text-sm text-muted-foreground">Dimensions (mm)</div>
              </div>
            </div>
          )}
        </div>
      )}
    </div>
  );
}