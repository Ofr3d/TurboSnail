# TurboSnail Designer Integration Guide

This guide helps designers understand how to work with the TurboSnail UI components and create beautiful, functional 3D slicing interfaces.

## 🎨 Getting Started as a Designer

### What You'll Need

1. **Basic Web Knowledge**: Understanding of HTML/CSS concepts
2. **Design Tools**: Figma, Sketch, or Adobe XD (Figma recommended)
3. **React Basics**: Understanding of component-based UI (helpful but not required)
4. **TurboSnail Backend**: Access to a running TurboSnail instance for testing

### Design Philosophy

TurboSnail UI is built around these principles:

- **Progressive Disclosure**: Show simple options first, reveal advanced options when needed
- **Visual Feedback**: Immediate response to user actions
- **Consistency**: Unified design language across all components
- **Accessibility**: Usable by everyone, regardless of ability

## 🎯 Core User Journeys

### 1. Model Upload Flow

```
User visits app → Sees upload area → Drags/drops file → Sees preview → Adjusts settings → Starts slicing
```

**Design Considerations:**
- Large, obvious upload area
- Clear file format support indication
- Visual feedback during upload
- Immediate preview generation
- Smooth transition to settings

### 2. Settings Configuration Flow

```
User has model → Sees basic settings → Adjusts layer height/infill → Expands advanced options → Toggles supports → Starts slicing
```

**Design Considerations:**
- Progressive disclosure of complexity
- Group related settings together
- Provide sensible defaults
- Visual indicators for active settings
- Real-time preview updates

### 3. Slicing & Monitoring Flow

```
User starts job → Sees progress bar → Views detailed statistics → Monitors layer-by-layer progress → Downloads completed file
```

**Design Considerations:**
- Clear progress indication
- Detailed breakdown of current operation
- Estimated time remaining
- Ability to cancel operations
- Success/error states

## 🎨 Design System in Practice

### Color Usage

#### Primary Colors (TurboSnail Brand)
- **Main Blue (#0ea5e9)**: Primary actions, important elements
- **Light Blue (#38bdf8)**: Hover states, secondary actions
- **Dark Blue (#0284c7)**: Active states, focused elements

#### Accent Colors
- **Yellow (#eab308)**: Warning states, attention-grabbing elements
- **Green (#22c55e)**: Success states, completed operations
- **Red (#ef4444)**: Error states, destructive actions

#### Neutral Colors
- **Backgrounds**: Light (#f8fafc) / Dark (#0f172a)
- **Surfaces**: Light (#ffffff) / Dark (#1e293b)
- **Borders**: Light (#e2e8f0) / Dark (#334155)
- **Text**: Primary (#0f172a) / Secondary (#64748b)

### Typography Hierarchy

```typescript
// Heading levels
Heading 1: 2.25rem (36px) - Bold - Page titles
Heading 2: 1.875rem (30px) - Semibold - Section headers
Heading 3: 1.5rem (24px) - Semibold - Card titles
Heading 4: 1.25rem (20px) - Medium - Subsection headers

// Body text
Body Large: 1.125rem (18px) - Lead paragraphs
Body: 1rem (16px) - Regular content
Body Small: 0.875rem (14px) - Captions, labels
Body X-Small: 0.75rem (12px) - Fine print
```

### Spacing System

Use the 8-point grid system for consistency:

- **4px** (0.25rem): Tiny gaps, icon padding
- **8px** (0.5rem): Small padding, button spacing
- **16px** (1rem): Card padding, element spacing
- **24px** (1.5rem): Section spacing
- **32px** (2rem): Major section breaks
- **48px** (3rem): Page margins

## 🧩 Component Library

### 1. Buttons

#### Usage Guidelines
- **Primary Buttons**: Use for main actions like "Start Slicing", "Upload Model"
- **Secondary Buttons**: Use for secondary actions like "Reset Settings", "View Details"
- **Ghost Buttons**: Use for less important actions or in dense interfaces
- **Icon Buttons**: Use for actions where space is limited

#### Design Specifications
```
Height: 40px (large), 36px (medium), 32px (small)
Padding: 16px horizontal (medium)
Border Radius: 6px
Font Weight: 500 (Medium)
Font Size: 14px
```

#### States
- **Default**: Ready for interaction
- **Hover**: Slightly darker background
- **Active**: Depressed appearance
- **Disabled**: 50% opacity, no interaction
- **Loading**: Show spinner, disable button

### 2. Cards

#### Usage Guidelines
- Use cards to group related content
- Each card should have a clear purpose
- Include descriptive titles and subtitles
- Use consistent padding and spacing

#### Design Specifications
```
Padding: 24px (Header/Footer), 0 (Content - inherits from parent)
Border Radius: 8px
Border: 1px solid
Shadow: Subtle elevation shadow
Background: Surface color
```

### 3. Progress Indicators

#### Usage Guidelines
- Always show percentage complete
- Include descriptive labels
- For slicing, show detailed breakdown (current layer, triangles processed)
- Use different colors for different stages

#### Design Specifications
```
Height: 8px (large), 6px (medium), 4px (small)
Border Radius: Full (rounded)
Colors: Primary (normal), Warning (generating), Success (complete)
Animation: Smooth transitions
```

### 4. File Upload Area

#### Usage Guidelines
- Make the upload area large and obvious
- Show supported file formats clearly
- Provide visual feedback during drag-over
- Show upload progress for large files
- Display file information after upload

#### Design Specifications
```
Min Height: 200px
Border: 2px dashed (default), 2px solid (drag-over)
Border Radius: 8px
Background: Subtle overlay color
Text: Large, centered instructions
Icon: 48px upload icon
```

### 5. 3D Viewer

#### Usage Guidelines
- Maintain aspect ratio of 3D models
- Provide viewer controls (rotate, zoom, pan)
- Show grid and axes for spatial reference
- Include model statistics (dimensions, triangle count)
- Support both light and dark themes

#### Design Specifications
```
Min Height: 400px
Background: Scene background color
Controls: Floating overlay buttons
Stats: Overlay or side panel
Responsive: Scales to container
```

## 🎨 Design Patterns

### 1. Progressive Disclosure

**Pattern**: Hide advanced options behind a toggle or "Advanced" button

**When to Use**:
- Settings panels
- Configuration forms
- Preference dialogs

**Example**:
```
Basic Settings (always visible)
├── Layer Height
├── Infill Density
├── Print Speed
└── [Advanced ▼] (click to expand)

Advanced Settings (revealed on click)
├── Support Settings
├── Adhesion Settings
├── Temperature Settings
└── [Advanced ▲] (click to hide)
```

### 2. Status Indicators

**Pattern**: Use color-coded badges and icons to show system status

**When to Use**:
- Connection status
- Job completion status
- Error states
- System health indicators

**Color Meanings**:
- **Green**: Connected, completed, success
- **Yellow**: Warning, in progress, attention needed
- **Red**: Disconnected, error, critical issue
- **Blue**: Information, neutral state

### 3. Action Confirmation

**Pattern**: Require confirmation for destructive actions

**When to Use**:
- Canceling jobs
- Deleting files
- Resetting settings
- Logout actions

**Example Flow**:
```
User clicks "Cancel Job" → Modal appears with confirmation → User confirms → Action executes
```

## 📱 Responsive Design

### Breakpoints

- **Mobile**: < 768px
- **Tablet**: 768px - 1024px
- **Desktop**: > 1024px

### Mobile Considerations

- Stack layouts vertically
- Increase touch target sizes (minimum 44px)
- Simplify navigation
- Use bottom-anchored action buttons
- Optimize form inputs for mobile keyboards

### Desktop Considerations

- Use multi-column layouts
- Show additional information in sidebars
- Implement keyboard shortcuts
- Use hover states and tooltips
- Optimize for mouse/trackpad interaction

## 🎨 Working with Developers

### Design Handoff Process

1. **Design Review**: Walk through designs with development team
2. **Specification**: Provide detailed measurements and interaction notes
3. **Asset Export**: Export icons, images, and other assets
4. **Implementation Review**: Review implemented components against designs
5. **Polish**: Address any visual or interaction discrepancies

### Communication Tips

- Use Figma comments for specific feedback
- Provide context for design decisions
- Be open to technical constraints
- Prioritize accessibility requirements
- Consider edge cases and error states

### Design Files

- **Figma Components**: Pre-built components for consistent design
- **Style Guide**: Color, typography, and spacing tokens
- **Icon Library**: Consistent icon set in multiple formats
- **Mockups**: High-fidelity designs for key screens
- **Prototype**: Interactive prototype for user flow testing

## 🛠️ Testing Your Designs

### User Testing Scenarios

1. **First-Time User**:
   - Can they upload a model without guidance?
   - Do they understand the basic settings?
   - Can they start and monitor a slicing job?

2. **Experienced User**:
   - Can they find and use advanced settings?
   - Do they understand all status indicators?
   - Can they efficiently manage multiple jobs?

3. **Mobile User**:
   - Is the interface usable on small screens?
   - Are touch targets large enough?
   - Does the layout adapt properly?

### Accessibility Testing

- Test with keyboard navigation only
- Use screen readers (VoiceOver, NVDA)
- Check color contrast ratios
- Verify focus indicators are visible
- Test with high contrast mode enabled

## 🚀 Best Practices

### 1. Keep It Simple

- Don't overwhelm users with options
- Use progressive disclosure for complexity
- Provide clear visual hierarchy
- Use consistent interaction patterns

### 2. Provide Feedback

- Show immediate response to user actions
- Use loading states for async operations
- Display success/error messages clearly
- Animate transitions smoothly

### 3. Be Forgiving

- Provide undo capabilities for destructive actions
- Validate input before processing
- Save user preferences when possible
- Allow recovery from error states

### 4. Consider Performance

- Optimize images and assets
- Use lazy loading for large components
- Minimize animations on low-end devices
- Test on real devices, not just emulators

## 📚 Resources

### Design Tools
- [Figma Community](https://figma.com/community) - UI kits and plugins
- [Contrast Checker](https://webaim.org/resources/contrastchecker/) - Color contrast testing
- [Accessibility Insights](https://accessibilityinsights.io/) - Accessibility testing tool

### Documentation
- [TurboSnail UI Components](./README.md) - Component documentation
- [Design System](./DESIGN_SYSTEM.md) - Complete design tokens
- [Web API Reference](../web_api/README.md) - Backend integration

### Support
- **Design Questions**: Contact the design team
- **Implementation Issues**: File a GitHub issue
- **Feature Requests**: Use the feature request template
- **Bug Reports**: Include screenshots and steps to reproduce

---

**Happy designing!** 🎨

This guide is maintained by the TurboSnail design team. Last updated: September 23, 2025