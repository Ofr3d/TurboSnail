/**
 * TurboSnail Demo Application
 * Standalone demo showcasing the designer-friendly UI components
 */

import React from 'react';
import { createRoot } from 'react-dom/client';
import { TurboSnailApp } from '../components/TurboSnailApp';
import './demo.css';

function DemoApp() {
  return (
    <div className="demo-app">
      <div className="demo-header">
        <h1>TurboSnail UI Demo</h1>
        <p>Designer-Friendly 3D Slicing Interface</p>
      </div>

      <div className="demo-content">
        <TurboSnailApp />
      </div>

      <div className="demo-footer">
        <p>Powered by TurboSnail • Built with React & Three.js</p>
        <div className="demo-links">
          <a href="https://github.com/turbo-snail" target="_blank" rel="noopener noreferrer">
            GitHub
          </a>
          <a href="https://docs.turbo-snail.com" target="_blank" rel="noopener noreferrer">
            Documentation
          </a>
          <a href="https://storybook.turbo-snail.com" target="_blank" rel="noopener noreferrer">
            Storybook
          </a>
        </div>
      </div>
    </div>
  );
}

// Initialize the demo app
if (typeof window !== 'undefined') {
  const container = document.getElementById('root');
  if (container) {
    const root = createRoot(container);
    root.render(<DemoApp />);
  }
}

export default DemoApp;