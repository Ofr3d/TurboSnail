/**
 * TurboSnail Web API Types
 * Designer-friendly type definitions for 3D slicing operations
 */

export interface ApiResponse {
  success: boolean;
  message: string;
  status_code: number;
  data_json?: string;
  operation_id?: string;
  is_async?: boolean;
  progress?: number;
  timestamp: string;
}

export interface SlicerSettings {
  // Basic settings
  layer_height: number;
  line_width: number;
  wall_thickness: number;
  infill_density: number;

  // Print settings
  print_speed: number;
  travel_speed: number;
  retraction_speed: number;
  retraction_distance: number;

  // Temperature settings
  nozzle_temperature: number;
  bed_temperature: number;

  // Support settings
  enable_supports: boolean;
  support_density: number;
  support_angle: number;

  // Adhesion settings
  adhesion_type: 'skirt' | 'brim' | 'raft';
  skirt_layers: number;
  skirt_distance: number;

  // Quality presets
  quality_preset?: string;
  material_profile?: string;
  printer_profile?: string;
}

export interface SlicingJob {
  id: string;
  settings: SlicerSettings;
  progress: number;
  completed: boolean;
  cancelled: boolean;
  status_message: string;
  start_time: string;
  end_time?: string;
  estimated_time_remaining?: number;
}

export interface FileUpload {
  filename: string;
  original_name: string;
  content_type: string;
  file_size: number;
  temp_path: string;
  file_hash: string;
}

export interface ModelPreview {
  thumbnail_url?: string;
  bounds: {
    min: { x: number; y: number; z: number };
    max: { x: number; y: number; z: number };
    size: { x: number; y: number; z: number };
  };
  triangle_count: number;
  volume: number;
  surface_area: number;
}

export interface LayerPreview {
  layer_index: number;
  height: number;
  thickness: number;
  perimeter_paths: Array<Array<{ x: number; y: number }>>;
  infill_paths: Array<Array<{ x: number; y: number }>>;
  support_paths: Array<Array<{ x: number; y: number }>>;
  print_time: number;
  filament_usage: number;
}

export interface SystemStatus {
  version: string;
  uptime: number;
  memory_usage: number;
  cpu_usage: number;
  active_jobs: number;
  total_jobs_processed: number;
  capabilities: {
    file_formats: string[];
    gpu_acceleration: boolean;
    multi_material: boolean;
    ai_optimization: boolean;
  };
}

export interface PerformanceMetrics {
  bvh_queries: number;
  linear_checks_avoided: number;
  bvh_build_time: number;
  total_bvh_query_time: number;
  triangles_tested_bvh: number;
  triangles_tested_linear: number;
  average_reduction_percent: number;
  speedup_factor: number;
}

export interface PrinterProfile {
  id: string;
  name: string;
  manufacturer: string;
  model: string;
  build_volume: {
    x: number;
    y: number;
    z: number;
  };
  nozzle_diameter: number;
  max_temperature: number;
  heated_bed: boolean;
  supports_multi_material: boolean;
  default_settings: Partial<SlicerSettings>;
}

export interface MaterialProfile {
  id: string;
  name: string;
  type: 'PLA' | 'ABS' | 'PETG' | 'TPU' | 'NYLON' | 'PC';
  diameter: number;
  density: number;
  temperature_range: {
    min: number;
    max: number;
  };
  bed_temperature_range: {
    min: number;
    max: number;
  };
  recommended_speeds: {
    min: number;
    max: number;
  };
  color?: string;
  default_settings: Partial<SlicerSettings>;
}

export interface QualityPreset {
  id: string;
  name: string;
  description: string;
  settings: SlicerSettings;
  estimated_time_multiplier: number;
  quality_score: number;
}

export interface ProgressUpdate {
  job_id: string;
  progress: number;
  message: string;
  timestamp: string;
  stage: 'uploading' | 'slicing' | 'generating' | 'completed' | 'error';
  details?: {
    current_layer?: number;
    total_layers?: number;
    triangles_processed?: number;
    total_triangles?: number;
    estimated_time_remaining?: number;
  };
}

// WebSocket message types
export interface WebSocketMessage {
  type: 'progress' | 'status' | 'error' | 'completion';
  data: ProgressUpdate | SystemStatus | string;
  timestamp: string;
}