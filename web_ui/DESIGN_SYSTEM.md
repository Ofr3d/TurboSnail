# TurboSnail Design System

A comprehensive design system for 3D slicing applications, built with designers and developers in mind.

## 🎨 Design Philosophy

Our design system is built on these core principles:

- **Accessibility First**: WCAG 2.1 compliant with keyboard navigation
- **Consistency**: Unified tokens and components across the application
- **Flexibility**: Easy to customize and extend
- **Performance**: Lightweight and fast
- **Developer Friendly**: Great TypeScript support and documentation

## 🎯 Core Values

### 1. Accessibility
- Full keyboard navigation support
- Screen reader compatibility
- High contrast modes
- Focus management
- ARIA labels and roles

### 2. Consistency
- Centralized design tokens
- Reusable components
- Predictable behavior
- Unified visual language

### 3. Flexibility
- Theme customization
- Component composition
- Extensible styles
- Responsive design

## 🎨 Design Tokens

### Colors

#### Primary Colors
```css
:root {
  --color-primary-50: #f0f9ff;
  --color-primary-100: #e0f2fe;
  --color-primary-200: #bae6fd;
  --color-primary-300: #7dd3fc;
  --color-primary-400: #38bdf8;
  --color-primary-500: #0ea5e9;  /* Main brand color */
  --color-primary-600: #0284c7;
  --color-primary-700: #0369a1;
  --color-primary-800: #075985;
  --color-primary-900: #0c4a6e;
}
```

#### Secondary Colors
```css
:root {
  --color-secondary-50: #fefce8;
  --color-secondary-100: #fef9c3;
  --color-secondary-200: #fef08a;
  --color-secondary-300: #fde047;
  --color-secondary-400: #facc15;
  --color-secondary-500: #eab308;  /* Main accent color */
  --color-secondary-600: #ca8a04;
  --color-secondary-700: #a16207;
  --color-secondary-800: #854d0e;
  --color-secondary-900: #713f12;
}
```

#### Semantic Colors
```css
:root {
  --color-success: #22c55e;
  --color-warning: #f59e0b;
  --color-error: #ef4444;
  --color-info: #3b82f6;
}
```

#### Dark Theme
```css
.dark {
  --color-background: #0f172a;
  --color-surface: #1e293b;
  --color-border: #334155;
  --color-text: #e2e8f0;
  --color-text-secondary: #94a3b8;
}
```

### Typography

#### Font Families
```css
:root {
  --font-sans: 'Inter', system-ui, -apple-system, sans-serif;
  --font-mono: 'JetBrains Mono', 'Consolas', monospace;
}
```

#### Font Sizes
```css
:root {
  --text-xs: 0.75rem;     /* 12px */
  --text-sm: 0.875rem;    /* 14px */
  --text-base: 1rem;      /* 16px */
  --text-lg: 1.125rem;    /* 18px */
  --text-xl: 1.25rem;     /* 20px */
  --text-2xl: 1.5rem;     /* 24px */
  --text-3xl: 1.875rem;   /* 30px */
  --text-4xl: 2.25rem;    /* 36px */
}
```

#### Font Weights
```css
:root {
  --font-light: 300;
  --font-normal: 400;
  --font-medium: 500;
  --font-semibold: 600;
  --font-bold: 700;
}
```

### Spacing

#### Base Scale
```css
:root {
  --spacing-xs: 0.25rem;   /* 4px */
  --spacing-sm: 0.5rem;    /* 8px */
  --spacing-md: 1rem;      /* 16px */
  --spacing-lg: 1.5rem;    /* 24px */
  --spacing-xl: 2rem;      /* 32px */
  --spacing-2xl: 3rem;     /* 48px */
  --spacing-3xl: 4rem;     /* 64px */
}
```

### Border Radius

```css
:root {
  --radius-sm: 0.25rem;    /* 4px */
  --radius-md: 0.375rem;   /* 6px */
  --radius-lg: 0.5rem;     /* 8px */
  --radius-full: 9999px;  /* Pill shape */
}
```

### Shadows

```css
:root {
  --shadow-sm: 0 1px 2px 0 rgba(0, 0, 0, 0.05);
  --shadow-md: 0 4px 6px -1px rgba(0, 0, 0, 0.1);
  --shadow-lg: 0 10px 15px -3px rgba(0, 0, 0, 0.1);
  --shadow-elevated: 0 4px 6px -1px rgba(0, 0, 0, 0.1);
  --shadow-card: 0 1px 3px 0 rgba(0, 0, 0, 0.1);
}
```

## 🧩 Components

### Button

The Button component is the foundation of user interactions.

```tsx
import { Button } from 'turbo-snail-ui';

// Basic usage
<Button onClick={handleClick}>Click me</Button>

// With variants
<Button variant="secondary">Secondary</Button>
<Button variant="outline">Outline</Button>
<Button variant="ghost">Ghost</Button>

// With icons
<Button leftIcon={<UploadIcon />}>Upload</Button>
<Button rightIcon={<ArrowIcon />}>Continue</Button>

// Loading state
<Button loading={true}>Processing...</Button>

// Disabled state
<Button disabled={true}>Disabled</Button>
```

#### Button Variants

| Variant | Use Case | Description |
|----------|----------|-------------|
| `default` | Primary actions | Main call-to-action buttons |
| `secondary` | Secondary actions | Less prominent actions |
| `outline` | Alternative actions | Bordered buttons without background |
| `ghost` | Minimal actions | No background or border |
| `destructive` | Destructive actions | Delete, cancel, or dangerous actions |
| `link` | Inline actions | Styled as links |

#### Button Sizes

| Size | Height | Padding | Font Size |
|------|--------|---------|-----------|
| `sm` | 2.25rem | 0.5rem 1rem | 0.875rem |
| `md` | 2.5rem | 0.5rem 1rem | 0.875rem |
| `lg` | 2.75rem | 1rem 1.5rem | 1rem |
| `icon` | 2.5rem | - | - |

### Card

Cards are flexible content containers with consistent styling.

```tsx
import { Card, CardHeader, CardContent, CardFooter } from 'turbo-snail-ui';

<Card>
  <CardHeader>
    <CardTitle>Card Title</CardTitle>
    <CardDescription>Card description text</CardDescription>
  </CardHeader>
  <CardContent>
    {/* Main content goes here */}
  </CardContent>
  <CardFooter>
    <Button>Action</Button>
  </CardFooter>
</Card>
```

### Progress

Progress indicators show the completion status of tasks.

```tsx
import { Progress, SlicingProgress } from 'turbo-snail-ui';

// Basic progress
<Progress value={75} max={100} />

// With label
<Progress value={75} label="Processing..." />

// Slicing progress with details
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

### FileUploader

Drag-and-drop file upload component with validation.

```tsx
import { FileUploader } from 'turbo-snail-ui';

<FileUploader
  onFileUploaded={(preview) => console.log('Uploaded:', preview)}
  onError={(error) => console.error('Error:', error)}
  acceptedFormats={['.stl', '.obj', '.3mf']}
  maxSize={100}
/>
```

### ModelViewer3D

Interactive 3D model visualization component.

```tsx
import { ModelViewer3D } from 'turbo-snail-ui';

<ModelViewer3D
  modelUrl="/path/to/model.stl"
  preview={modelPreview}
  showGrid={true}
  showAxes={true}
  autoRotate={false}
  className="h-96"
/>
```

## 🎭 Theming

### Using the Design System Provider

```tsx
import { DesignSystemProvider } from 'turbo-snail-ui';

function App() {
  return (
    <DesignSystemProvider defaultTheme="light">
      <YourComponents />
    </DesignSystemProvider>
  );
}
```

### Theme Customization

#### Custom Colors

```css
:root {
  --color-primary: #your-primary-color;
  --color-secondary: #your-secondary-color;
  --color-background: #your-background-color;
  --color-surface: #your-surface-color;
}
```

#### Custom Spacing

```css
:root {
  --spacing-md: 1.25rem; /* Override default */
  --spacing-lg: 2rem;    /* Override default */
}
```

### Dark Mode

The design system includes built-in dark mode support:

```tsx
function App() {
  const [theme, setTheme] = useState<'light' | 'dark'>('light');

  return (
    <DesignSystemProvider defaultTheme={theme}>
      <Button onClick={() => setTheme(theme === 'light' ? 'dark' : 'light')}>
        Toggle Theme
      </Button>
    </DesignSystemProvider>
  );
}
```

## 📱 Responsive Design

### Breakpoints

```css
:root {
  --breakpoint-sm: 640px;
  --breakpoint-md: 768px;
  --breakpoint-lg: 1024px;
  --breakpoint-xl: 1280px;
  --breakpoint-2xl: 1536px;
}
```

### Responsive Patterns

```tsx
// Stack on mobile, side-by-side on desktop
<div className="flex flex-col md:flex-row gap-4">
  <div className="flex-1">Content 1</div>
  <div className="flex-1">Content 2</div>
</div>

// Different sizes for different breakpoints
<div className="text-sm md:text-base lg:text-lg">
  Responsive text
</div>
```

## ♿ Accessibility

### Keyboard Navigation

All components support full keyboard navigation:

- **Tab**: Navigate between interactive elements
- **Enter/Space**: Activate buttons and controls
- **Arrow Keys**: Navigate within components
- **Escape**: Close modals and dropdowns

### Screen Reader Support

Components include proper ARIA attributes:

```tsx
// Example of accessible button
<button
  aria-label="Close dialog"
  aria-describedby="dialog-description"
  role="button"
>
  ×
</button>
```

### Focus Management

Visible focus indicators for keyboard navigation:

```css
:focus-visible {
  outline: 2px solid var(--color-primary);
  outline-offset: 2px;
}
```

## 🎨 Animation & Transitions

### Built-in Animations

```css
/* Spin animation */
@keyframes spin {
  from { transform: rotate(0deg); }
  to { transform: rotate(360deg); }
}

/* Pulse animation */
@keyframes pulse {
  0%, 100% { opacity: 1; }
  50% { opacity: 0.5; }
}

/* Slide up animation */
@keyframes slideUp {
  from {
    opacity: 0;
    transform: translateY(10px);
  }
  to {
    opacity: 1;
    transform: translateY(0);
  }
}
```

### Using Animations

```tsx
// Loading spinner
<div className="animate-spin">⚡</div>

// Pulse effect
<div className="animate-pulse">Loading...</div>

// Slide up entrance
<div className="animate-slide-up">Content</div>
```

## 🛠️ Best Practices

### 1. Use Semantic HTML

```tsx
// Good ✅
<button onClick={handleClick}>Click me</button>

// Avoid ❌
<div onClick={handleClick}>Click me</div>
```

### 2. Provide Alternative Text

```tsx
// Good ✅
<img src="logo.png" alt="TurboSnail Logo" />

// Avoid ❌
<img src="logo.png" alt="Logo" />
```

### 3. Use Proper Color Contrast

```css
/* Good ✅ */
.text-primary {
  color: var(--color-primary);
  background-color: var(--color-background);
}

/* Avoid ❌ */
.low-contrast {
  color: #cccccc;
  background-color: #eeeeee;
}
```

### 4. Test Without JavaScript

```tsx
// Good ✅
<noscript>
  <div>
    JavaScript is required for this application.
    Please enable JavaScript to continue.
  </div>
</noscript>
```

## 📚 Resources

- [Component Storybook](https://storybook.turbo-snail.com)
- [Figma Design Files](https://figma.com/turbo-snail)
- [Accessibility Guidelines](https://www.w3.org/WAI/WCAG21/quickref/)
- [React Documentation](https://react.dev)
- [Tailwind CSS Documentation](https://tailwindcss.com)

---

**Last Updated**: September 23, 2025

This design system is actively maintained by the TurboSnail team. Contributions and feedback are welcome!