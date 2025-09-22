/**
 * TurboSnail Design System Provider
 * Provides consistent theming and design tokens for all components
 */

import React, { createContext, useContext, useEffect, useState } from 'react';
import { cn } from '@/utils/cn';

interface Theme {
  mode: 'light' | 'dark';
  colors: {
    primary: string;
    secondary: string;
    background: string;
    surface: string;
    border: string;
    text: string;
    textSecondary: string;
    success: string;
    warning: string;
    error: string;
  };
  spacing: {
    xs: string;
    sm: string;
    md: string;
    lg: string;
    xl: string;
    '2xl': string;
    '3xl': string;
  };
  borderRadius: {
    sm: string;
    md: string;
    lg: string;
    full: string;
  };
  shadows: {
    sm: string;
    md: string;
    lg: string;
  };
}

const lightTheme: Theme = {
  mode: 'light',
  colors: {
    primary: '#0ea5e9',
    secondary: '#eab308',
    background: '#ffffff',
    surface: '#f8fafc',
    border: '#e2e8f0',
    text: '#0f172a',
    textSecondary: '#64748b',
    success: '#22c55e',
    warning: '#f59e0b',
    error: '#ef4444',
  },
  spacing: {
    xs: '0.25rem',
    sm: '0.5rem',
    md: '1rem',
    lg: '1.5rem',
    xl: '2rem',
    '2xl': '3rem',
    '3xl': '4rem',
  },
  borderRadius: {
    sm: '0.25rem',
    md: '0.375rem',
    lg: '0.5rem',
    full: '9999px',
  },
  shadows: {
    sm: '0 1px 2px 0 rgba(0, 0, 0, 0.05)',
    md: '0 4px 6px -1px rgba(0, 0, 0, 0.1)',
    lg: '0 10px 15px -3px rgba(0, 0, 0, 0.1)',
  },
};

const darkTheme: Theme = {
  mode: 'dark',
  colors: {
    primary: '#38bdf8',
    secondary: '#facc15',
    background: '#0f172a',
    surface: '#1e293b',
    border: '#334155',
    text: '#e2e8f0',
    textSecondary: '#94a3b8',
    success: '#22c55e',
    warning: '#f59e0b',
    error: '#ef4444',
  },
  spacing: lightTheme.spacing,
  borderRadius: lightTheme.borderRadius,
  shadows: {
    sm: '0 1px 2px 0 rgba(0, 0, 0, 0.3)',
    md: '0 4px 6px -1px rgba(0, 0, 0, 0.4)',
    lg: '0 10px 15px -3px rgba(0, 0, 0, 0.4)',
  },
};

interface DesignSystemContextType {
  theme: Theme;
  toggleTheme: () => void;
  setTheme: (mode: 'light' | 'dark') => void;
}

const DesignSystemContext = createContext<DesignSystemContextType | undefined>(undefined);

interface DesignSystemProviderProps {
  children: React.ReactNode;
  defaultTheme?: 'light' | 'dark';
}

export function DesignSystemProvider({ children, defaultTheme = 'light' }: DesignSystemProviderProps) {
  const [theme, setThemeState] = useState<Theme>(defaultTheme === 'dark' ? darkTheme : lightTheme);

  useEffect(() => {
    // Apply theme classes to document
    document.documentElement.classList.toggle('dark', theme.mode === 'dark');

    // Set CSS custom properties
    const root = document.documentElement;
    root.style.setProperty('--color-primary', theme.colors.primary);
    root.style.setProperty('--color-secondary', theme.colors.secondary);
    root.style.setProperty('--color-background', theme.colors.background);
    root.style.setProperty('--color-surface', theme.colors.surface);
    root.style.setProperty('--color-border', theme.colors.border);
    root.style.setProperty('--color-text', theme.colors.text);
    root.style.setProperty('--color-text-secondary', theme.colors.textSecondary);
    root.style.setProperty('--color-success', theme.colors.success);
    root.style.setProperty('--color-warning', theme.colors.warning);
    root.style.setProperty('--color-error', theme.colors.error);
  }, [theme]);

  const toggleTheme = () => {
    setThemeState(theme.mode === 'light' ? darkTheme : lightTheme);
  };

  const setTheme = (mode: 'light' | 'dark') => {
    setThemeState(mode === 'light' ? lightTheme : darkTheme);
  };

  const value = {
    theme,
    toggleTheme,
    setTheme,
  };

  return (
    <DesignSystemContext.Provider value={value}>
      <div className={cn(
        'min-h-screen bg-background text-text transition-colors duration-200',
        theme.mode === 'dark' && 'dark'
      )}>
        {children}
      </div>
    </DesignSystemContext.Provider>
  );
}

export function useDesignSystem() {
  const context = useContext(DesignSystemContext);
  if (context === undefined) {
    throw new Error('useDesignSystem must be used within a DesignSystemProvider');
  }
  return context;
}