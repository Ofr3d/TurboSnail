// MakoSlicer Professional - Interactive JavaScript

document.addEventListener('DOMContentLoaded', function() {
    initializeApp();
});

function initializeApp() {
    setupThemeToggle();
    setupParameterTabs();
    setupSliders();
    setupButtons();
    setupViewportControls();
    setupLayerControls();
}

// Theme System
function setupThemeToggle() {
    const themeToggle = document.getElementById('themeToggle');
    const body = document.body;
    
    themeToggle.addEventListener('click', function() {
        const currentTheme = body.getAttribute('data-theme');
        const newTheme = currentTheme === 'light' ? 'dark' : 'light';
        
        body.setAttribute('data-theme', newTheme);
        themeToggle.textContent = newTheme === 'light' ? '🌙' : '☀️';
        
        // Smooth transition
        body.style.transition = 'all 0.3s ease';
        setTimeout(() => {
            body.style.transition = '';
        }, 300);
    });
}

// Parameter Tabs
function setupParameterTabs() {
    const tabs = document.querySelectorAll('.tab');
    const groups = document.querySelectorAll('.parameter-group');
    
    tabs.forEach(tab => {
        tab.addEventListener('click', function() {
            const targetTab = this.getAttribute('data-tab');
            
            // Remove active class from all tabs and groups
            tabs.forEach(t => t.classList.remove('active'));
            groups.forEach(g => g.classList.remove('active'));
            
            // Add active class to clicked tab
            this.classList.add('active');
            
            // Show corresponding group
            const targetGroup = document.querySelector(`[data-group="${targetTab}"]`);
            if (targetGroup) {
                targetGroup.classList.add('active');
            }
        });
    });
}

// Parameter Sliders
function setupSliders() {
    const sliders = document.querySelectorAll('.slider');
    
    sliders.forEach(slider => {
        const valueDisplay = slider.parentElement.querySelector('.param-value');
        
        slider.addEventListener('input', function() {
            const value = this.value;
            const min = this.min;
            const max = this.max;
            
            // Update display value
            if (this.step && this.step.includes('.')) {
                valueDisplay.textContent = `${parseFloat(value).toFixed(2)} mm`;
            } else {
                valueDisplay.textContent = value;
            }
            
            // Update slider color based on value
            const percentage = ((value - min) / (max - min)) * 100;
            this.style.background = `linear-gradient(to right, var(--accent-color) 0%, var(--accent-color) ${percentage}%, var(--tertiary-bg) ${percentage}%, var(--tertiary-bg) 100%)`;
        });
        
        // Initialize slider appearance
        slider.dispatchEvent(new Event('input'));
    });
}

// Action Buttons
function setupButtons() {
    const loadModelBtn = document.getElementById('loadModel');
    const aiSliceBtn = document.getElementById('aiSlice');
    
    loadModelBtn.addEventListener('click', function() {
        showNotification('📁 Loading 3D model...', 'info');
        
        // Simulate loading process
        setTimeout(() => {
            showNotification('✅ Model loaded successfully!\n2.1M triangles • 45.7 cm³\nAnalysis complete', 'success');
            updateModelInfo();
        }, 1500);
    });
    
    aiSliceBtn.addEventListener('click', function() {
        showNotification('🚀 Starting AI optimization...', 'info');
        startSlicingProcess();
    });
}

// Viewport Controls
function setupViewportControls() {
    const viewButtons = document.querySelectorAll('.view-btn');
    
    viewButtons.forEach(btn => {
        btn.addEventListener('click', function() {
            viewButtons.forEach(b => b.classList.remove('active'));
            this.classList.add('active');
            
            const viewType = this.getAttribute('data-view');
            updateViewport(viewType);
        });
    });
}

// Layer Controls
function setupLayerControls() {
    const prevBtn = document.getElementById('prevLayer');
    const nextBtn = document.getElementById('nextLayer');
    const layerCurrent = document.querySelector('.layer-current');
    let currentLayer = 145;
    const totalLayers = 320;
    
    prevBtn.addEventListener('click', function() {
        if (currentLayer > 1) {
            currentLayer--;
            layerCurrent.textContent = currentLayer;
            updateProgressBar();
        }
    });
    
    nextBtn.addEventListener('click', function() {
        if (currentLayer < totalLayers) {
            currentLayer++;
            layerCurrent.textContent = currentLayer;
            updateProgressBar();
        }
    });
    
    function updateProgressBar() {
        const percentage = (currentLayer / totalLayers) * 100;
        const progressFill = document.querySelector('.progress-fill');
        progressFill.style.width = `${percentage}%`;
        
        // Update time estimate
        const remainingLayers = totalLayers - currentLayer;
        const timePerLayer = (4 * 60 + 23) / totalLayers; // 4h 23m total
        const remainingMinutes = Math.round(remainingLayers * timePerLayer);
        const hours = Math.floor(remainingMinutes / 60);
        const minutes = remainingMinutes % 60;
        
        document.querySelector('.progress-info').textContent = 
            `${Math.round(percentage)}% • ${hours}h ${minutes}m remaining`;
    }
}

// Utility Functions
function showNotification(message, type = 'info') {
    // Create notification element
    const notification = document.createElement('div');
    notification.className = `notification notification-${type}`;
    notification.style.cssText = `
        position: fixed;
        top: 20px;
        right: 20px;
        background: var(--glass-bg);
        backdrop-filter: var(--blur);
        border: 1px solid var(--glass-border);
        border-radius: 12px;
        padding: 16px 20px;
        color: var(--text-primary);
        font-weight: 500;
        z-index: 1000;
        transform: translateX(100%);
        transition: all 0.3s ease;
        max-width: 300px;
        white-space: pre-line;
        box-shadow: var(--shadow-xl);
    `;
    
    if (type === 'success') {
        notification.style.borderLeft = '4px solid var(--success-color)';
    } else if (type === 'warning') {
        notification.style.borderLeft = '4px solid var(--warning-color)';
    } else if (type === 'error') {
        notification.style.borderLeft = '4px solid var(--error-color)';
    } else {
        notification.style.borderLeft = '4px solid var(--accent-color)';
    }
    
    notification.textContent = message;
    document.body.appendChild(notification);
    
    // Animate in
    setTimeout(() => {
        notification.style.transform = 'translateX(0)';
    }, 100);
    
    // Auto remove
    setTimeout(() => {
        notification.style.transform = 'translateX(100%)';
        setTimeout(() => {
            if (notification.parentNode) {
                notification.parentNode.removeChild(notification);
            }
        }, 300);
    }, 3000);
}

function updateViewport(viewType) {
    const viewport = document.getElementById('viewport');
    const modelPlaceholder = viewport.querySelector('.model-placeholder');
    
    // Add visual feedback
    viewport.style.opacity = '0.5';
    
    setTimeout(() => {
        switch(viewType) {
            case 'solid':
                modelPlaceholder.querySelector('h3').textContent = '3D Model Preview';
                modelPlaceholder.querySelector('p').textContent = 'Solid view with realistic shading';
                break;
            case 'wireframe':
                modelPlaceholder.querySelector('h3').textContent = 'Wireframe View';
                modelPlaceholder.querySelector('p').textContent = 'Wireframe outline of model geometry';
                break;
            case 'layers':
                modelPlaceholder.querySelector('h3').textContent = 'Layer Preview';
                modelPlaceholder.querySelector('p').textContent = 'Color-coded layer visualization';
                break;
        }
        
        viewport.style.opacity = '1';
        showNotification(`📋 Switched to ${viewType} view`, 'info');
    }, 150);
}

function updateModelInfo() {
    // Update file info
    document.querySelector('.filename').textContent = 'awesome_model.stl';
    document.querySelector('.file-status').textContent = 'Loaded & analyzed';
    
    // Update analysis
    const estimates = document.querySelectorAll('.estimate-value');
    estimates[0].textContent = '3h 47m';
    estimates[1].textContent = '22.3g';
    
    // Update progress
    document.querySelector('.progress-info').textContent = '0% • Ready to slice';
    document.querySelector('.progress-fill').style.width = '0%';
}

function startSlicingProcess() {
    const progressFill = document.querySelector('.progress-fill');
    const progressInfo = document.querySelector('.progress-info');
    const aiSliceBtn = document.getElementById('aiSlice');
    
    // Disable button during slicing
    aiSliceBtn.disabled = true;
    aiSliceBtn.style.opacity = '0.5';
    
    const stages = [
        { text: 'Analyzing geometry...', progress: 15 },
        { text: 'AI width optimization...', progress: 30 },
        { text: 'Pathfinding optimization...', progress: 45 },
        { text: 'Critical zone enhancement...', progress: 60 },
        { text: 'Smart support generation...', progress: 75 },
        { text: 'Seam scarf calculation...', progress: 90 },
        { text: 'G-code generation complete!', progress: 100 }
    ];
    
    let currentStage = 0;
    
    function nextStage() {
        if (currentStage < stages.length) {
            const stage = stages[currentStage];
            progressFill.style.width = `${stage.progress}%`;
            progressInfo.textContent = stage.text;
            
            currentStage++;
            setTimeout(nextStage, 800 + Math.random() * 400);
        } else {
            // Slicing complete
            setTimeout(() => {
                showNotification('🎉 AI Slicing Complete!\n\n22% faster print time\n28% stronger structure\nOptimal support placement', 'success');
                
                // Re-enable button
                aiSliceBtn.disabled = false;
                aiSliceBtn.style.opacity = '1';
                aiSliceBtn.innerHTML = '<span class="btn-icon">📤</span><span class="btn-text">Export G-code</span>';
                
                progressInfo.textContent = 'Ready for printing!';
            }, 500);
        }
    }
    
    nextStage();
}

// Add some visual polish on load
window.addEventListener('load', function() {
    document.body.style.opacity = '1';
    
    // Stagger panel animations
    const panels = document.querySelectorAll('.panel');
    panels.forEach((panel, index) => {
        panel.style.animationDelay = `${index * 0.1}s`;
    });
});