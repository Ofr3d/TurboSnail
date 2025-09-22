/**
 * TurboSnail API Client
 * Designer-friendly HTTP client for 3D slicing operations
 */

import axios, { AxiosInstance, AxiosResponse } from 'axios';
import {
  ApiResponse,
  SlicerSettings,
  SlicingJob,
  FileUpload,
  ModelPreview,
  SystemStatus,
  PerformanceMetrics,
  PrinterProfile,
  MaterialProfile,
  QualityPreset,
  ProgressUpdate,
  WebSocketMessage
} from '@/types/api';

export class TurboSnailClient {
  private httpClient: AxiosInstance;
  private wsConnection: WebSocket | null = null;
  private progressCallbacks: Map<string, (progress: ProgressUpdate) => void> = new Map();

  constructor(baseUrl: string = 'http://localhost:8080') {
    this.httpClient = axios.create({
      baseURL: baseUrl,
      timeout: 30000,
      headers: {
        'Content-Type': 'application/json',
      },
    });

    // Add response interceptor for error handling
    this.httpClient.interceptors.response.use(
      (response) => response,
      (error) => {
        console.error('API Error:', error.response?.data || error.message);
        return Promise.reject(error);
      }
    );
  }

  // ========== CORE API METHODS ==========

  async uploadModel(file: File): Promise<ApiResponse & { preview?: ModelPreview }> {
    const formData = new FormData();
    formData.append('file', file);

    try {
      const response = await this.httpClient.post<ApiResponse>('/api/models/upload', formData, {
        headers: {
          'Content-Type': 'multipart/form-data',
        },
      });

      return response.data;
    } catch (error) {
      throw this.handleError(error, 'Failed to upload model');
    }
  }

  async startSlicing(modelPath: string, settings: SlicerSettings): Promise<ApiResponse & { job_id?: string }> {
    try {
      const response = await this.httpClient.post<ApiResponse>('/api/slicing/start', {
        model_path: modelPath,
        settings,
      });

      return response.data;
    } catch (error) {
      throw this.handleError(error, 'Failed to start slicing');
    }
  }

  async getJobStatus(jobId: string): Promise<ApiResponse & { job?: SlicingJob }> {
    try {
      const response = await this.httpClient.get<ApiResponse>(`/api/slicing/status/${jobId}`);
      return response.data;
    } catch (error) {
      throw this.handleError(error, 'Failed to get job status');
    }
  }

  async cancelJob(jobId: string): Promise<ApiResponse> {
    try {
      const response = await this.httpClient.post<ApiResponse>(`/api/slicing/cancel/${jobId}`);
      return response.data;
    } catch (error) {
      throw this.handleError(error, 'Failed to cancel job');
    }
  }

  async downloadGcode(jobId: string): Promise<Blob> {
    try {
      const response = await this.httpClient.get(`/api/slicing/download/${jobId}`, {
        responseType: 'blob',
      });
      return response.data;
    } catch (error) {
      throw this.handleError(error, 'Failed to download G-code');
    }
  }

  // ========== CONFIGURATION METHODS ==========

  async getQualityPresets(): Promise<ApiResponse & { presets?: QualityPreset[] }> {
    try {
      const response = await this.httpClient.get<ApiResponse>('/api/config/presets');
      return response.data;
    } catch (error) {
      throw this.handleError(error, 'Failed to get quality presets');
    }
  }

  async getMaterials(): Promise<ApiResponse & { materials?: MaterialProfile[] }> {
    try {
      const response = await this.httpClient.get<ApiResponse>('/api/config/materials');
      return response.data;
    } catch (error) {
      throw this.handleError(error, 'Failed to get materials');
    }
  }

  async getPrinterProfiles(): Promise<ApiResponse & { profiles?: PrinterProfile[] }> {
    try {
      const response = await this.httpClient.get<ApiResponse>('/api/config/printers');
      return response.data;
    } catch (error) {
      throw this.handleError(error, 'Failed to get printer profiles');
    }
  }

  async validateSettings(settings: SlicerSettings): Promise<ApiResponse & { validation?: any }> {
    try {
      const response = await this.httpClient.post<ApiResponse>('/api/config/validate', {
        settings,
      });
      return response.data;
    } catch (error) {
      throw this.handleError(error, 'Failed to validate settings');
    }
  }

  // ========== PREVIEW METHODS ==========

  async generatePreview(modelPath: string, size = { width: 256, height: 256 }): Promise<ApiResponse & { preview?: string }> {
    try {
      const response = await this.httpClient.post<ApiResponse>('/api/preview/generate', {
        model_path: modelPath,
        size,
      });
      return response.data;
    } catch (error) {
      throw this.handleError(error, 'Failed to generate preview');
    }
  }

  async getLayerPreviews(jobId: string, layerIndices: number[] = []): Promise<ApiResponse & { layers?: any[] }> {
    try {
      const response = await this.httpClient.post<ApiResponse>(`/api/preview/layers/${jobId}`, {
        layer_indices: layerIndices,
      });
      return response.data;
    } catch (error) {
      throw this.handleError(error, 'Failed to get layer previews');
    }
  }

  // ========== SYSTEM METHODS ==========

  async getSystemStatus(): Promise<ApiResponse & { status?: SystemStatus }> {
    try {
      const response = await this.httpClient.get<ApiResponse>('/api/system/status');
      return response.data;
    } catch (error) {
      throw this.handleError(error, 'Failed to get system status');
    }
  }

  async getPerformanceMetrics(): Promise<ApiResponse & { metrics?: PerformanceMetrics }> {
    try {
      const response = await this.httpClient.get<ApiResponse>('/api/system/performance');
      return response.data;
    } catch (error) {
      throw this.handleError(error, 'Failed to get performance metrics');
    }
  }

  async clearCache(): Promise<ApiResponse> {
    try {
      const response = await this.httpClient.post<ApiResponse>('/api/system/clear-cache');
      return response.data;
    } catch (error) {
      throw this.handleError(error, 'Failed to clear cache');
    }
  }

  // ========== WEBSOCKET METHODS ==========

  connectWebSocket(): Promise<void> {
    return new Promise((resolve, reject) => {
      try {
        const wsUrl = this.httpClient.defaults.baseURL?.replace('http', 'ws') + '/ws';
        this.wsConnection = new WebSocket(wsUrl);

        this.wsConnection.onopen = () => {
          console.log('WebSocket connected');
          resolve();
        };

        this.wsConnection.onerror = (error) => {
          console.error('WebSocket error:', error);
          reject(error);
        };

        this.wsConnection.onmessage = (event) => {
          try {
            const message: WebSocketMessage = JSON.parse(event.data);
            this.handleWebSocketMessage(message);
          } catch (error) {
            console.error('Failed to parse WebSocket message:', error);
          }
        };

        this.wsConnection.onclose = () => {
          console.log('WebSocket disconnected');
          this.wsConnection = null;
        };
      } catch (error) {
        reject(error);
      }
    });
  }

  disconnectWebSocket(): void {
    if (this.wsConnection) {
      this.wsConnection.close();
      this.wsConnection = null;
    }
  }

  subscribeToProgress(jobId: string, callback: (progress: ProgressUpdate) => void): void {
    this.progressCallbacks.set(jobId, callback);
  }

  unsubscribeFromProgress(jobId: string): void {
    this.progressCallbacks.delete(jobId);
  }

  // ========== PRIVATE METHODS ==========

  private handleWebSocketMessage(message: WebSocketMessage): void {
    switch (message.type) {
      case 'progress':
        const progress = message.data as ProgressUpdate;
        const callback = this.progressCallbacks.get(progress.job_id);
        if (callback) {
          callback(progress);
        }
        break;
      case 'error':
        console.error('WebSocket error:', message.data);
        break;
      case 'completion':
        console.log('Job completed:', message.data);
        break;
      case 'status':
        console.log('System status:', message.data);
        break;
    }
  }

  private handleError(error: any, defaultMessage: string): Error {
    if (error.response) {
      const message = error.response.data?.message || defaultMessage;
      return new Error(`${message} (Status: ${error.response.status})`);
    } else if (error.request) {
      return new Error('No response from server. Please check if the TurboSnail backend is running.');
    } else {
      return new Error(error.message || defaultMessage);
    }
  }
}

// Export singleton instance for easy usage
export const turboSnailClient = new TurboSnailClient();