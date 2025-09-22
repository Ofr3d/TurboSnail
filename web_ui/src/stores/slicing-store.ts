/**
 * TurboSnail Slicing Store
 * Zustand-based state management for 3D slicing operations
 */

import { create } from 'zustand';
import { devtools, subscribeWithSelector } from 'zustand/middleware';
import { turboSnailClient } from '@/api/turbo-snail-client';
import {
  SlicerSettings,
  SlicingJob,
  ModelPreview,
  ProgressUpdate,
  PrinterProfile,
  MaterialProfile,
  QualityPreset,
  SystemStatus
} from '@/types/api';

interface SlicingState {
  // Model and file state
  currentModel: {
    file: File | null;
    preview: ModelPreview | null;
    modelPath: string;
  };

  // Slicing jobs
  jobs: Map<string, SlicingJob>;
  activeJobId: string | null;

  // Settings
  settings: SlicerSettings;
  availableProfiles: {
    printers: PrinterProfile[];
    materials: MaterialProfile[];
    qualityPresets: QualityPreset[];
  };

  // System state
  systemStatus: SystemStatus | null;
  isConnected: boolean;
  isProcessing: boolean;

  // UI state
  ui: {
    showAdvancedSettings: boolean;
    selectedTab: 'basic' | 'advanced' | 'material' | 'support';
    theme: 'light' | 'dark';
  };

  // Actions
  actions: {
    // Model management
    uploadModel: (file: File) => Promise<void>;
    clearModel: () => void;

    // Slicing operations
    startSlicing: (settings: SlicerSettings) => Promise<string>;
    cancelJob: (jobId: string) => Promise<void>;
    downloadGcode: (jobId: string) => Promise<void>;

    // Settings management
    updateSettings: (settings: Partial<SlicerSettings>) => void;
    loadProfile: (type: 'printer' | 'material' | 'quality', id: string) => void;
    loadConfiguration: () => Promise<void>;

    // WebSocket and real-time updates
    connectWebSocket: () => Promise<void>;
    disconnectWebSocket: () => void;

    // System management
    checkSystemStatus: () => Promise<void>;
    clearCache: () => Promise<void>;

    // UI actions
    toggleAdvancedSettings: () => void;
    setSelectedTab: (tab: 'basic' | 'advanced' | 'material' | 'support') => void;
    setTheme: (theme: 'light' | 'dark') => void;

    // Progress handling
    updateJobProgress: (progress: ProgressUpdate) => void;
    completeJob: (jobId: string, success: boolean) => void;
  };
}

const defaultSettings: SlicerSettings = {
  layer_height: 0.2,
  line_width: 0.4,
  wall_thickness: 0.8,
  infill_density: 20,
  print_speed: 50,
  travel_speed: 150,
  retraction_speed: 40,
  retraction_distance: 6,
  nozzle_temperature: 200,
  bed_temperature: 60,
  enable_supports: false,
  support_density: 15,
  support_angle: 45,
  adhesion_type: 'skirt',
  skirt_layers: 1,
  skirt_distance: 6,
};

export const useSlicingStore = create<SlicingState>()(
  devtools(
    subscribeWithSelector(
      (set, get) => ({
        // Initial state
        currentModel: {
          file: null,
          preview: null,
          modelPath: '',
        },
        jobs: new Map(),
        activeJobId: null,
        settings: defaultSettings,
        availableProfiles: {
          printers: [],
          materials: [],
          qualityPresets: [],
        },
        systemStatus: null,
        isConnected: false,
        isProcessing: false,
        ui: {
          showAdvancedSettings: false,
          selectedTab: 'basic',
          theme: 'light',
        },

        // Actions
        actions: {
          // Model management
          uploadModel: async (file: File) => {
            try {
              set({ isProcessing: true });

              const response = await turboSnailClient.uploadModel(file);

              if (response.success) {
                const preview = response.data_json ?
                  JSON.parse(response.data_json) as ModelPreview : null;

                set((state) => ({
                  currentModel: {
                    file,
                    preview,
                    modelPath: file.name,
                  },
                  isProcessing: false,
                }));
              } else {
                throw new Error(response.message);
              }
            } catch (error) {
              set({ isProcessing: false });
              throw error;
            }
          },

          clearModel: () => {
            set({
              currentModel: {
                file: null,
                preview: null,
                modelPath: '',
              },
            });
          },

          // Slicing operations
          startSlicing: async (settings: SlicerSettings) => {
            const state = get();
            if (!state.currentModel.modelPath) {
              throw new Error('No model loaded');
            }

            try {
              set({ isProcessing: true });

              const response = await turboSnailClient.startSlicing(
                state.currentModel.modelPath,
                settings
              );

              if (response.success && response.operation_id) {
                const jobId = response.operation_id;
                const newJob: SlicingJob = {
                  id: jobId,
                  settings,
                  progress: 0,
                  completed: false,
                  cancelled: false,
                  status_message: 'Job started',
                  start_time: new Date().toISOString(),
                };

                set((state) => {
                  const newJobs = new Map(state.jobs);
                  newJobs.set(jobId, newJob);
                  return {
                    jobs: newJobs,
                    activeJobId: jobId,
                    isProcessing: false,
                  };
                });

                return jobId;
              } else {
                throw new Error(response.message || 'Failed to start slicing');
              }
            } catch (error) {
              set({ isProcessing: false });
              throw error;
            }
          },

          cancelJob: async (jobId: string) => {
            try {
              await turboSnailClient.cancelJob(jobId);

              set((state) => {
                const newJobs = new Map(state.jobs);
                const job = newJobs.get(jobId);
                if (job) {
                  job.cancelled = true;
                  job.status_message = 'Job cancelled';
                }
                return {
                  jobs: newJobs,
                  activeJobId: state.activeJobId === jobId ? null : state.activeJobId,
                };
              });
            } catch (error) {
              console.error('Failed to cancel job:', error);
              throw error;
            }
          },

          downloadGcode: async (jobId: string) => {
            try {
              const blob = await turboSnailClient.downloadGcode(jobId);

              // Create download link
              const url = URL.createObjectURL(blob);
              const link = document.createElement('a');
              link.href = url;
              link.download = `${jobId}.gcode`;
              document.body.appendChild(link);
              link.click();
              document.body.removeChild(link);
              URL.revokeObjectURL(url);
            } catch (error) {
              console.error('Failed to download G-code:', error);
              throw error;
            }
          },

          // Settings management
          updateSettings: (newSettings: Partial<SlicerSettings>) => {
            set((state) => ({
              settings: { ...state.settings, ...newSettings },
            }));
          },

          loadProfile: async (type: 'printer' | 'material' | 'quality', id: string) => {
            const state = get();
            let profile: PrinterProfile | MaterialProfile | QualityPreset | undefined;

            switch (type) {
              case 'printer':
                profile = state.availableProfiles.printers.find(p => p.id === id);
                break;
              case 'material':
                profile = state.availableProfiles.materials.find(m => m.id === id);
                break;
              case 'quality':
                profile = state.availableProfiles.qualityPresets.find(q => q.id === id);
                break;
            }

            if (profile) {
              set((state) => ({
                settings: { ...state.settings, ...profile.default_settings },
              }));
            }
          },

          loadConfiguration: async () => {
            try {
              const [printers, materials, presets] = await Promise.all([
                turboSnailClient.getPrinterProfiles(),
                turboSnailClient.getMaterials(),
                turboSnailClient.getQualityPresets(),
              ]);

              set({
                availableProfiles: {
                  printers: printers.profiles || [],
                  materials: materials.materials || [],
                  qualityPresets: presets.presets || [],
                },
                isConnected: true,
              });
            } catch (error) {
              console.error('Failed to load configuration:', error);
              set({ isConnected: false });
            }
          },

          // WebSocket and real-time updates
          connectWebSocket: async () => {
            try {
              await turboSnailClient.connectWebSocket();
              set({ isConnected: true });
            } catch (error) {
              console.error('Failed to connect WebSocket:', error);
              set({ isConnected: false });
            }
          },

          disconnectWebSocket: () => {
            turboSnailClient.disconnectWebSocket();
            set({ isConnected: false });
          },

          // System management
          checkSystemStatus: async () => {
            try {
              const response = await turboSnailClient.getSystemStatus();
              if (response.success) {
                set({ systemStatus: response.status as SystemStatus });
              }
            } catch (error) {
              console.error('Failed to check system status:', error);
            }
          },

          clearCache: async () => {
            try {
              await turboSnailClient.clearCache();
            } catch (error) {
              console.error('Failed to clear cache:', error);
            }
          },

          // UI actions
          toggleAdvancedSettings: () => {
            set((state) => ({
              ui: {
                ...state.ui,
                showAdvancedSettings: !state.ui.showAdvancedSettings,
              },
            }));
          },

          setSelectedTab: (tab: 'basic' | 'advanced' | 'material' | 'support') => {
            set((state) => ({
              ui: {
                ...state.ui,
                selectedTab: tab,
              },
            }));
          },

          setTheme: (theme: 'light' | 'dark') => {
            set((state) => ({
              ui: {
                ...state.ui,
                theme,
              },
            }));
          },

          // Progress handling
          updateJobProgress: (progress: ProgressUpdate) => {
            set((state) => {
              const newJobs = new Map(state.jobs);
              const job = newJobs.get(progress.job_id);

              if (job) {
                job.progress = progress.progress;
                job.status_message = progress.message;

                if (progress.stage === 'completed') {
                  job.completed = true;
                  job.end_time = new Date().toISOString();
                }

                newJobs.set(progress.job_id, job);
              }

              return { jobs: newJobs };
            });
          },

          completeJob: (jobId: string, success: boolean) => {
            set((state) => {
              const newJobs = new Map(state.jobs);
              const job = newJobs.get(jobId);

              if (job) {
                job.completed = true;
                job.status_message = success ? 'Completed successfully' : 'Failed';
                job.end_time = new Date().toISOString();
                newJobs.set(jobId, job);
              }

              return {
                jobs: newJobs,
                activeJobId: state.activeJobId === jobId ? null : state.activeJobId,
              };
            });
          },
        },
      })
    ),
    {
      name: 'turbo-snail-slicing-store',
    }
  )
);