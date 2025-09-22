# TurboSnail UI - Designer-Friendly 3D Slicing Interface

![TurboSnail UI](https://img.shields.io/badge/TurboSnail-UI-blue?style=for-the-badge&logo=3d-printing)
![React](https://img.shields.io/badge/React-18+-61DAFB?style=for-the-badge&logo=react)
![TypeScript](https://img.shields.io/badge/TypeScript-5.3+-3178C6?style=for-the-badge&logo=typescript)
![Three.js](https://img.shields.io/badge/Three.js-162-000000?style=for-the-badge&logo=three.js)

A modern, accessible React component library designed specifically for 3D printing and slicing operations. Built with designers in mind, providing beautiful, customizable components that work seamlessly with the TurboSnail backend.

## ✨ Features

### 🎨 Design System
- **Complete Design System**: Pre-built themes, typography, and spacing tokens
- **Dark/Light Mode**: Built-in theme switching with system preference detection
- **Responsive Design**: Mobile-first approach that works on all devices
- **Accessibility**: WCAG 2.1 compliant with ARIA labels and keyboard navigation

### 🚀 Core Components
- **File Uploader**: Drag-and-drop 3D model upload with validation and preview
- **3D Model Viewer**: Interactive Three.js-based 3D visualization
- **Progress Indicators**: Real-time slicing progress with detailed statistics
- **Settings Panels**: Intuitive configuration for print parameters
- **Card System**: Consistent layout containers with headers and content

### 🔧 Developer Experience
- **TypeScript Support**: Full type safety and IntelliSense
- **Zero Configuration**: Works out of the box with Vite
- **Storybook Integration**: Interactive component documentation
- **Customizable**: Easy theming and styling with Tailwind CSS

## 🏗️ Architecture

```
turbo-snail-ui/
├── src/
│   ├── components/           # React components
│   │   ├── design-system/   # Core design system
│   │   ├── file-upload/     # File upload components
│   │   ├── model-viewer/    # 3D visualization
│   │   └── TurboSnailApp.tsx # Main app component
│   ├── api/                # API client and types
│   ├── stores/             # State management (Zustand)
│   ├── types/              # TypeScript definitions
│   ├── utils/              # Utility functions
│   └── demo/               # Demo application
├── stories/                # Storybook stories
└── dist/                   # Built distribution files
```

## 🚀 Quick Start

### Installation

```bash
# Install the package
npm install turbo-snail-ui

# Install peer dependencies
npm install react react-dom @react-three/fiber @react-three/drei three zustand axios
```

### Basic Usage

```tsx
import React from 'react';
import { TurboSnailApp } from 'turbo-snail-ui';

function App() {
  return (
    <TurboSnailApp />
  );
}
```

### Custom Implementation

```tsx
import React, { useState } from 'react';
import {
  DesignSystemProvider,
  FileUploader,
  ModelViewer3D,
  SlicingProgress,
  Button,
  turboSnailClient
} from 'turbo-snail-ui';

function CustomSlicer() {
  const [modelPreview, setModelPreview] = useState(null);
  const [isSlicing, setIsSlicing] = useState(false);

  const handleFileUploaded = (preview) => {
    setModelPreview(preview);
  };

  const handleStartSlicing = async () => {
    setIsSlicing(true);
    try {
      const response = await turboSnailClient.startSlicing(
        'model.stl',
        settings
      );
      // Handle response
    } catch (error) {
      console.error('Slicing failed:', error);
    } finally {
      setIsSlicing(false);
    }
  };

  return (
    <DesignSystemProvider>
      <div className="max-w-6xl mx-auto p-6 space-y-6">
        {/* File Upload Section */}
        <FileUploader
          onFileUploaded={handleFileUploaded}
          onError={(error) => console.error(error)}
        />

        {/* 3D Viewer */}
        {modelPreview && (
          <div className="h-96">
            <ModelViewer3D
              preview={modelPreview}
              className="h-full"
            />
          </div>
        )}

        {/* Action Button */}
        <Button
          onClick={handleStartSlicing}
          disabled={!modelPreview || isSlicing}
        >
          {isSlicing ? 'Slicing...' : 'Start Slicing'}
        </Button>
      </div>
    </DesignSystemProvider>
  );
}
```

## 🎨 Theming

### Using Custom Themes

```tsx
import { DesignSystemProvider } from 'turbo-snail-ui';

function ThemedApp() {
  return (
    <DesignSystemProvider defaultTheme="dark">
      <YourApp />
    </DesignSystemProvider>
  );
}
```

### Custom Colors

```tsx
// Override theme colors using CSS variables
:root {
  --color-primary: #your-color;
  --color-secondary: #your-secondary-color;
  --color-background: #your-bg-color;
  --color-surface: #your-surface-color;
}
```

## 📱 Components

### FileUploader

Drag-and-drop file upload with validation and progress tracking.

```tsx
<FileUploader
  onFileUploaded={(preview) => console.log('File uploaded:', preview)}
  onError={(error) => console.error('Upload error:', error)}
  acceptedFormats={['.stl', '.obj', '.3mf']}
  maxSize={100} // 100MB
/>
```

**Props:**
- `onFileUploaded`: Callback when file is successfully uploaded
- `onError`: Callback for upload errors
- `acceptedFormats`: Array of supported file formats
- `maxSize`: Maximum file size in MB

### ModelViewer3D

Interactive 3D model visualization with controls.

```tsx
<ModelViewer3D
  modelUrl="/path/to/model.stl"
  preview={modelPreview}
  showGrid={true}
  showAxes={true}
  autoRotate={false}
  className="h-96"
/>
```

**Props:**
- `modelUrl`: URL to the 3D model file
- `preview`: Model preview data from upload
- `showGrid`: Show grid overlay
- `showAxes`: Show coordinate axes
- `autoRotate`: Enable auto-rotation
- `className`: Additional CSS classes

### SlicingProgress

Real-time progress display for slicing operations.

```tsx
<SlicingProgress
  progress={{
    job_id: 'job-123',
    progress: 75,
    message: 'Slicing layer 45/60...',
    stage: 'slicing',
    details: {
      current_layer: 45,
      total_layers: 60,
      estimated_time_remaining: 120
    }
  }}
/>
```

## 🔄 State Management

Built with Zustand for lightweight, type-safe state management:

```tsx
import { useSlicingStore } from 'turbo-snail-ui';

function SlicerComponent() {
  const {
    currentModel,
    settings,
    jobs,
    actions
  } = useSlicingStore();

  return (
    <div>
      <button onClick={() => actions.updateSettings({ layer_height: 0.2 })}>
        Update Layer Height
      </button>
    </div>
  );
}
```

## 🌐 API Integration

The included API client handles all communication with the TurboSnail backend:

```tsx
import { turboSnailClient } from 'turbo-snail-ui';

// Upload a model
const response = await turboSnailClient.uploadModel(file);

// Start slicing
const job = await turboSnailClient.startSlicing('model.stl', settings);

// Check job status
const status = await turboSnailClient.getJobStatus(job.job_id);

// Download G-code
const gcode = await turboSnailClient.downloadGcode(job.job_id);
```

## 🎯 Use Cases

### For Designers
- **Rapid Prototyping**: Quickly test UI layouts and interactions
- **Style Customization**: Easy theming and branding
- **Accessibility**: Built-in ARIA support and keyboard navigation
- **Responsive Design**: Works on all device sizes

### For Developers
- **TypeScript**: Full type safety and IntelliSense
- **Modular Architecture**: Use only the components you need
- **Customizable**: Easy to extend and modify
- **Well-Documented**: Comprehensive docs and examples

### For Product Teams
- **Consistent Design**: Design system ensures consistency
- **Fast Development**: Pre-built components speed up development
- **Easy Maintenance**: Centralized theming and state management
- **Scalable**: Works for small and large applications

## 🛠️ Development

### Setup Development Environment

```bash
# Clone the repository
git clone https://github.com/turbo-snail/turbo-snail-ui.git
cd turbo-snail-ui

# Install dependencies
npm install

# Start development server
npm run dev

# Build for production
npm run build

# Run Storybook
npm run storybook
```

### Building Components

```bash
# Build the component library
npm run build

# This creates:
# dist/turbo-snail-ui.esm.js    # ES modules
# dist/turbo-snail-ui.umd.js     # UMD bundle
# dist/index.d.ts              # TypeScript definitions
```

## 📚 Documentation

- **Component API**: Detailed prop documentation
- **Storybook**: Interactive component examples
- **Design System**: Tokens and guidelines
- **Integration Guide**: Backend connection setup
- **Accessibility**: ARIA and keyboard navigation guide

## 🤝 Contributing

We welcome contributions! Please see our [Contributing Guide](CONTRIBUTING.md) for details.

## 📄 License

MIT License - see [LICENSE](LICENSE) file for details.

## 🙏 Acknowledgments

- **React Team**: For the amazing React framework
- **Three.js**: For 3D visualization capabilities
- **Tailwind CSS**: For utility-first styling
- **Zustand**: For lightweight state management

---

**Built with ❤️ by the TurboSnail Team**

[Website](https://turbo-snail.com) • [Documentation](https://docs.turbo-snail.com) • [GitHub](https://github.com/turbo-snail)