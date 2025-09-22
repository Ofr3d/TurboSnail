# TurboSnail Troubleshooting Guide

## Table of Contents
1. [General Issues](#general-issues)
2. [Installation Problems](#installation-problems)
3. [File Loading Issues](#file-loading-issues)
4. [Slicing Problems](#slicing-problems)
5. [Performance Issues](#performance-issues)
6. [GPU Acceleration Problems](#gpu-acceleration-problems)
7. [Printer Connection Issues](#printer-connection-issues)
8. [Print Quality Problems](#print-quality-problems)
9. [Memory and Storage Issues](#memory-and-storage-issues)
10. [Advanced Diagnostics](#advanced-diagnostics)

## General Issues

### Application Won't Start

#### Symptom: TurboSnail crashes immediately on launch
**Possible Causes:**
- Missing Visual C++ Redistributable
- Outdated graphics drivers
- Corrupted installation files
- Insufficient system permissions

**Solutions:**
1. **Install Visual C++ Redistributable:**
   ```bash
   # Download and install Microsoft Visual C++ Redistributable 2022
   # Both x64 and x86 versions may be required
   ```

2. **Update Graphics Drivers:**
   - NVIDIA: Download from nvidia.com/drivers
   - AMD: Download from amd.com/support
   - Intel: Use Windows Update or intel.com

3. **Run as Administrator:**
   - Right-click TurboSnail shortcut
   - Select "Run as administrator"

4. **Reinstall Application:**
   - Uninstall TurboSnail completely
   - Delete remaining files in installation directory
   - Download fresh installer and reinstall

#### Symptom: "Entry point not found" error
**Cause:** Missing or incompatible system libraries
**Solutions:**
1. Update Windows to latest version
2. Install all Windows Updates
3. Install DirectX End-User Runtime
4. Run Windows System File Checker:
   ```bash
   sfc /scannow
   ```

### Application Freezes or Becomes Unresponsive

#### Symptom: GUI freezes during operation
**Possible Causes:**
- Large model processing without progress indication
- Insufficient memory
- Background antivirus scanning
- Hardware compatibility issues

**Solutions:**
1. **Wait for Processing:** Large models may take several minutes
2. **Close Other Applications:** Free up system memory
3. **Disable Antivirus Real-time Scanning** temporarily
4. **Check Task Manager:** Verify TurboSnail is still processing (CPU usage > 0%)
5. **Enable Verbose Logging:**
   ```bash
   # Add to environment variables
   set TURBOSNAIL_DEBUG=1
   ```

### Configuration Files Corrupted

#### Symptom: Settings reset every launch or invalid configuration errors
**Location of Config Files:**
- `%APPDATA%\TurboSnail\config.json`
- `%APPDATA%\TurboSnail\presets\`
- `%APPDATA%\TurboSnail\printers\`

**Solutions:**
1. **Reset Configuration:**
   ```bash
   # Backup current config
   xcopy "%APPDATA%\TurboSnail" "%APPDATA%\TurboSnail_backup" /E /I
   
   # Delete corrupted config
   rmdir /s "%APPDATA%\TurboSnail"
   
   # Launch TurboSnail to recreate defaults
   ```

2. **Repair Individual Files:**
   - Delete specific corrupted .json files
   - TurboSnail will recreate with defaults

## Installation Problems

### vcpkg Dependencies Missing

#### Symptom: Build fails with missing library errors
**For Source Builds:**
```bash
# Reinstall all dependencies
vcpkg remove --recurse assimp:x64-windows
vcpkg install assimp:x64-windows

# Verify integration
vcpkg integrate install

# Clean and rebuild
rmdir /s build
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake
```

### CMake Configuration Errors

#### Symptom: CMake cannot find packages or configure properly
**Solutions:**
1. **Verify Environment Variables:**
   ```bash
   echo %VCPKG_ROOT%
   echo %CMAKE_TOOLCHAIN_FILE%
   ```

2. **Update CMake:**
   ```bash
   winget install Kitware.CMake
   ```

3. **Clear CMake Cache:**
   ```bash
   # In build directory
   del CMakeCache.txt
   rmdir /s CMakeFiles
   ```

### Windows Defender/Antivirus Interference

#### Symptom: Installation files deleted or blocked
**Solutions:**
1. **Add Exclusions:**
   - Add TurboSnail installation directory to Windows Defender exclusions
   - Add vcpkg directory to exclusions
   - Add build directory to exclusions

2. **Temporary Disable Real-time Protection** during installation

3. **Download from Trusted Source** to avoid false positives

## File Loading Issues

### Supported File Format Problems

#### Symptom: "Unsupported file format" or loading fails
**Supported Formats:**
- STL (ASCII and Binary)
- OBJ (with MTL materials)
- 3MF (Microsoft 3D Manufacturing)
- PLY (Stanford Triangle Format)
- STEP (basic support)

**Solutions:**
1. **Verify File Extension:** Ensure correct extension (.stl, .obj, etc.)
2. **Try Different Format:** Convert using online tools or CAD software
3. **Check File Integrity:** Ensure file is not corrupted
4. **Manual Format Detection:**
   ```cpp
   MultiFormatLoader loader;
   FileFormat format = loader.detect_format("suspicious_file.dat");
   ```

### Large File Loading Issues

#### Symptom: Application crashes or runs out of memory with large models
**Memory Requirements:**
- 1M triangles ≈ 100-200 MB RAM
- 10M triangles ≈ 1-2 GB RAM

**Solutions:**
1. **Increase Virtual Memory:**
   - Windows Settings → System → About → Advanced system settings
   - Performance Settings → Advanced → Change virtual memory

2. **Enable Loading Optimization:**
   ```cpp
   LoadingParameters params;
   params.optimize_memory = true;
   params.max_triangles = 5000000; // Limit to 5M triangles
   params.use_parallel_loading = false; // Reduce memory usage
   ```

3. **Model Simplification:**
   - Use mesh decimation tools (Blender, MeshLab)
   - Reduce triangle count before loading

### File Path Issues

#### Symptom: "File not found" errors despite file existing
**Common Causes:**
- Unicode characters in path
- Path length exceeding Windows limits
- Special characters in filename
- Incorrect path separators

**Solutions:**
1. **Use Simple Paths:** Move files to C:\Temp or similar
2. **Avoid Unicode:** Use only ASCII characters in filenames
3. **Check Path Length:** Keep total path under 260 characters
4. **Use Forward Slashes:** `/` instead of `\` in code

### Mesh Validation Failures

#### Symptom: Model loads but shows validation errors
**Common Issues:**
- Non-manifold geometry
- Degenerate triangles
- Inverted normals
- Self-intersections

**Solutions:**
1. **Enable Automatic Repair:**
   ```cpp
   LoadingParameters params;
   params.repair_mesh = true;
   params.merge_duplicate_vertices = true;
   params.remove_degenerate_triangles = true;
   params.validate_normals = true;
   ```

2. **Use External Mesh Repair:**
   - Netfabb (free basic version)
   - MeshLab (open source)
   - Blender 3D Print Toolbox

3. **CAD Model Issues:**
   - Export with higher tessellation quality
   - Use STEP format instead of STL when possible

## Slicing Problems

### Slicing Engine Crashes

#### Symptom: Application crashes during slicing process
**Possible Causes:**
- Invalid mesh geometry
- Extreme parameter values
- Memory exhaustion
- GPU driver issues

**Solutions:**
1. **Validate Mesh First:**
   ```cpp
   if (!model.is_valid()) {
       auto repaired = loader.validate_model(model);
       if (!repaired.is_valid()) {
           // Model cannot be repaired
           return;
       }
   }
   ```

2. **Use Conservative Settings:**
   - Layer height: 0.2mm (standard)
   - Infill density: 10-20%
   - Perimeter count: 2-3
   - Print speed: 50 mm/s

3. **Disable GPU Acceleration** temporarily
4. **Check Available Memory** before slicing

### Extremely Long Slicing Times

#### Symptom: Slicing takes much longer than expected
**Expected Performance:**
- Simple models (< 100K triangles): < 10 seconds
- Complex models (1M triangles): 30-120 seconds
- Very complex models (10M triangles): 5-20 minutes

**Optimization Strategies:**
1. **Enable GPU Acceleration:**
   ```cpp
   gpu::GPUSlicer gpu_slicer;
   if (gpu_slicer.initialize()) {
       auto layers = gpu_slicer.slice_mesh_gpu(mesh, params);
   }
   ```

2. **Reduce Mesh Complexity:**
   - Simplify model in CAD software
   - Use appropriate tessellation quality

3. **Optimize Slicing Parameters:**
   - Increase layer height (0.3mm vs 0.1mm)
   - Reduce infill density
   - Disable unnecessary features (supports, variable width)

### Incorrect Layer Generation

#### Symptom: Missing layers, incorrect geometry, or empty layers
**Diagnostic Steps:**
1. **Check Model Bounds:**
   ```cpp
   std::cout << "Model bounds: " 
             << "X: " << mesh.bounds.min_point.x << " to " << mesh.bounds.max_point.x
             << "Y: " << mesh.bounds.min_point.y << " to " << mesh.bounds.max_point.y
             << "Z: " << mesh.bounds.min_point.z << " to " << mesh.bounds.max_point.z;
   ```

2. **Verify Layer Height:** Ensure layer height < model height

3. **Check for Mesh Issues:**
   - Non-manifold geometry
   - Self-intersecting triangles
   - Inverted normals

**Solutions:**
1. **Repair Mesh Geometry**
2. **Adjust Slicing Tolerance:**
   ```cpp
   SlicingParameters params;
   params.intersection_tolerance = 1e-6; // Increase if needed
   ```

3. **Use Different Slicing Algorithm** if available

## Performance Issues

### Slow GUI Response

#### Symptom: Interface lag, slow model rotation, delayed button clicks
**Possible Causes:**
- Large models in 3D viewer
- Insufficient graphics memory
- Background processing
- Windows graphics settings

**Solutions:**
1. **Reduce 3D Viewer Quality:**
   - Switch to wireframe mode for large models
   - Disable real-time rendering effects
   - Reduce viewport size

2. **Graphics Settings:**
   - Set graphics preference to "High Performance"
   - Disable Windows 10/11 transparency effects
   - Close other graphics-intensive applications

3. **Hardware Acceleration:**
   ```cpp
   ViewConfig config;
   config.enable_hardware_acceleration = true;
   config.render_quality = RenderQuality::PERFORMANCE;
   ```

### Memory Usage Issues

#### Symptom: Increasing memory usage, eventual crash
**Memory Monitoring:**
- Check Task Manager for memory usage patterns
- Watch for memory leaks (continuously increasing usage)

**Solutions:**
1. **Enable Memory Optimization:**
   ```cpp
   LoadingParameters params;
   params.optimize_memory = true;
   
   SlicingParameters slice_params;
   slice_params.enable_memory_pooling = true;
   ```

2. **Process Models in Batches:**
   ```cpp
   // Clear previous model before loading new one
   model_viewer.clear();
   mesh.clear();
   std::vector<Triangle>().swap(mesh.triangles); // Force deallocation
   ```

3. **Increase Virtual Memory** if physical RAM is limited

### Disk Space Issues

#### Symptom: Errors saving files, temporary file creation failures
**Space Requirements:**
- Temporary files: 2-5x model file size
- G-code output: 10-50MB for typical models
- Log files: 1-10MB per session

**Solutions:**
1. **Clean Temporary Files:**
   ```bash
   # Clean Windows temp directory
   cleanmgr /sagerun:1
   
   # Clean TurboSnail temp files
   del /s "%TEMP%\TurboSnail*"
   ```

2. **Change Temp Directory:**
   ```bash
   # Set environment variable
   set TURBOSNAIL_TEMP_DIR=D:\TurboSnail\Temp
   ```

3. **Monitor Disk Usage** during operations

## GPU Acceleration Problems

### GPU Not Detected

#### Symptom: "No compatible GPU found" message
**Diagnostic Commands:**
```bash
# Check for CUDA support
nvidia-smi

# Check for OpenCL support
clinfo

# TurboSnail GPU detection
turbo-snail.exe --list-gpu-devices
```

**Requirements:**
- **NVIDIA:** GTX 900 series or newer with CUDA 11+
- **AMD:** RX 400 series or newer with OpenCL 2.0+
- **Intel:** Arc series or Iris Xe with OpenCL 2.1+

**Solutions:**
1. **Update Graphics Drivers** to latest version
2. **Install CUDA Toolkit** (NVIDIA) or OpenCL SDK
3. **Verify GPU Compute Capability:**
   - NVIDIA: Check compute capability ≥ 3.5
   - AMD: Verify OpenCL 2.0 support

### GPU Memory Errors

#### Symptom: "Insufficient GPU memory" or CUDA/OpenCL errors
**Memory Requirements:**
- 2GB VRAM: Models up to 1M triangles
- 4GB VRAM: Models up to 5M triangles
- 8GB+ VRAM: Complex models 10M+ triangles

**Solutions:**
1. **Enable GPU Memory Optimization:**
   ```cpp
   GPUSlicingParams gpu_params;
   gpu_params.enable_memory_optimization = true;
   gpu_params.chunk_size = 500000; // Process in smaller chunks
   ```

2. **Close Other GPU Applications** (games, video editors)

3. **Reduce Model Complexity** or use CPU fallback

### GPU Driver Issues

#### Symptom: GPU crashes, display driver resets, compute errors
**Solutions:**
1. **Use DDU (Display Driver Uninstaller):**
   - Boot to Safe Mode
   - Run DDU to completely remove drivers
   - Install latest drivers from manufacturer

2. **Disable GPU Overclocking** if present

3. **Check GPU Temperature** and cooling

4. **Test GPU Stability:**
   - Run GPU stress tests (FurMark, OCCT)
   - Check for hardware issues

## Printer Connection Issues

### Bambu Lab Connection Problems

#### Symptom: Cannot discover or connect to Bambu printer
**Network Requirements:**
- Printer and computer on same network
- LAN printing enabled on printer
- Firewall allowing TurboSnail

**Diagnostic Steps:**
1. **Verify Network Connectivity:**
   ```bash
   ping [printer_ip_address]
   ```

2. **Check Printer Settings:**
   - Enable LAN printing in printer menu
   - Note access code displayed on screen
   - Verify IP address

3. **Firewall Configuration:**
   - Allow TurboSnail through Windows Firewall
   - Check router firewall settings
   - Ensure MQTT port 1883 is open

**Solutions:**
1. **Manual Connection:**
   ```cpp
   BambuPrinter printer;
   if (!printer.connect("192.168.1.100", "access_code_123456")) {
       // Try alternative connection methods
   }
   ```

2. **Reset Network Settings** on printer

3. **Use Ethernet Connection** instead of Wi-Fi for stability

### File Upload Failures

#### Symptom: G-code upload fails or times out
**Common Causes:**
- Network instability
- Large file size
- Printer storage full
- Connection timeout

**Solutions:**
1. **Enable Upload Resume:**
   ```cpp
   printer.set_upload_resume_enabled(true);
   printer.set_upload_timeout(300); // 5 minutes
   ```

2. **Check Available Storage** on printer

3. **Optimize G-code Size:**
   - Reduce precision in G-code output
   - Remove unnecessary comments
   - Use compression if supported

### Real-time Monitoring Issues

#### Symptom: Status updates not received or delayed
**Solutions:**
1. **Adjust Update Frequency:**
   ```cpp
   printer.set_status_update_interval(5); // 5 seconds
   printer.enable_live_monitoring(true);
   ```

2. **Check Network Latency** between computer and printer

3. **Restart MQTT Connection:**
   ```cpp
   printer.disconnect();
   std::this_thread::sleep_for(std::chrono::seconds(2));
   printer.connect(ip, access_code);
   ```

## Print Quality Problems

### Poor Surface Quality

#### Symptom: Rough surfaces, visible layer lines, poor detail
**Parameter Adjustments:**
1. **Reduce Layer Height:** 0.2mm → 0.1mm
2. **Increase Perimeter Count:** 2 → 3 or 4
3. **Adjust Print Speed:** Reduce for better quality
4. **Optimize Support Settings:** Better support for overhangs

#### Model Orientation Issues
**Use AI Optimization:**
```cpp
ai::OrientationOptimizer optimizer;
ai::OptimizationParams params;
params.mode = ai::OptimizationMode::QUALITY;

auto result = optimizer.optimize_orientation(mesh, params);
if (result.success) {
    mesh.rotate(result.rotation);
}
```

### Support Structure Problems

#### Symptom: Difficult to remove supports, poor surface where supports were
**Solutions:**
1. **Adjust Support Density:** 10-15% for most models
2. **Support Overhang Angle:** 45-60 degrees typical
3. **Support Interface Layers:** Enable for better surface quality
4. **Use Soluble Supports** when available (PVA, HIPS)

#### Support Generation Issues
```cpp
// Enable advanced support generation
SlicingParameters params;
params.support_enabled = true;
params.support_overhang_angle = 45.0;
params.support_density = 0.15;
params.support_interface_layers = 3;
params.support_xy_distance = 0.7; // mm clearance
```

### Dimensional Accuracy Problems

#### Symptom: Printed parts don't fit, incorrect dimensions
**Calibration Steps:**
1. **Print Calibration Cube:** 20x20x20mm test
2. **Measure with Calipers:** Check X, Y, Z dimensions
3. **Calculate Scaling Factor:** actual_size / expected_size
4. **Apply Correction:**
   ```cpp
   // In printer profile
   printer_profile.xy_compensation = -0.1; // mm (negative = smaller)
   printer_profile.z_compensation = 0.0;   // mm
   ```

### Filament Flow Issues

#### Symptom: Over-extrusion, under-extrusion, inconsistent flow
**Parameter Adjustments:**
1. **Extrusion Multiplier:** Start with 1.0, adjust ±0.05
2. **Print Temperature:** ±5°C from default
3. **Print Speed:** Reduce if flow is inconsistent

```cpp
// In material profile
material_profile.extrusion_multiplier = 0.95; // Reduce flow 5%
material_profile.print_temperature = 205;      // °C
```

## Memory and Storage Issues

### System Memory Exhaustion

#### Symptom: "Out of memory" errors, system slowdown
**Memory Usage by Operation:**
- Model Loading: 100-500 MB
- Slicing: 200-1000 MB
- GPU Operations: Additional 1-2 GB

**Solutions:**
1. **Increase Virtual Memory:**
   - Recommended: 2x physical RAM
   - Location: Non-system drive if possible

2. **Close Unnecessary Applications**

3. **Process Models Sequentially:**
   ```cpp
   for (const auto& filename : model_list) {
       // Process one model at a time
       auto model = loader.load_model(filename);
       process_model(model);
       model.clear(); // Free memory before next iteration
   }
   ```

### Disk Space Management

#### Symptom: "Insufficient disk space" errors
**Space Usage:**
- Installation: 500 MB
- Temp files: 1-5 GB during processing
- Log files: 10-100 MB
- Model cache: 100-500 MB

**Cleanup Procedures:**
1. **Automatic Cleanup:**
   ```cpp
   // Enable in settings
   config.auto_cleanup_temp_files = true;
   config.max_log_file_size_mb = 50;
   config.cleanup_interval_days = 7;
   ```

2. **Manual Cleanup:**
   ```bash
   # Clean temporary files
   del /s "%TEMP%\TurboSnail*"
   
   # Clean log files older than 30 days
   forfiles /p "%APPDATA%\TurboSnail\logs" /s /m *.log /d -30 /c "cmd /c del @path"
   ```

## Advanced Diagnostics

### Debugging with Verbose Logging

#### Enable Detailed Logging
```bash
# Environment variables
set TURBOSNAIL_DEBUG=1
set TURBOSNAIL_LOG_LEVEL=DEBUG
set TURBOSNAIL_LOG_FILE=turbosnail_debug.log

# Launch with verbose output
turbo-snail-modern-gui.exe --verbose --debug-output
```

#### Log Analysis
**Important Log Sections:**
- **Initialization:** Library loading, GPU detection
- **File Loading:** Format detection, mesh validation
- **Slicing:** Layer generation, toolpath calculation
- **GPU Operations:** Memory allocation, compute kernels
- **Network:** Printer discovery, connection status

### Performance Profiling

#### Built-in Performance Monitoring
```cpp
#include "utils/performance_monitor.hpp"

PerformanceMonitor::enable();

// Your code here
auto model = loader.load_model("model.stl");
auto layers = slicer.slice_mesh(model.mesh, params);

// Get timing results
auto stats = PerformanceMonitor::get_stats();
for (const auto& [operation, duration] : stats) {
    std::cout << operation << ": " << duration << "ms" << std::endl;
}
```

#### External Profiling Tools
- **Visual Studio Diagnostics Tools**
- **Intel VTune Profiler**
- **NVIDIA Nsight Systems** (for GPU profiling)

### Memory Leak Detection

#### Debug Build with Leak Detection
```cpp
#ifdef _DEBUG
#include <crtdbg.h>

int main() {
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
    
    // Your application code
    
    return 0;
}
#endif
```

#### Memory Usage Monitoring
```cpp
#include <psapi.h>

void monitor_memory_usage() {
    PROCESS_MEMORY_COUNTERS_EX pmc;
    GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS*)&pmc, sizeof(pmc));
    
    std::cout << "Physical memory: " << pmc.WorkingSetSize / (1024*1024) << " MB" << std::endl;
    std::cout << "Virtual memory: " << pmc.PrivateUsage / (1024*1024) << " MB" << std::endl;
}
```

### System Information Collection

#### Hardware Detection
```cpp
#include "utils/system_info.hpp"

SystemInfo info = SystemInfo::collect();
std::cout << "CPU: " << info.cpu_name << std::endl;
std::cout << "RAM: " << info.total_memory_gb << " GB" << std::endl;
std::cout << "GPU: " << info.gpu_name << std::endl;
std::cout << "GPU Memory: " << info.gpu_memory_mb << " MB" << std::endl;
```

#### Export Diagnostic Report
```cpp
DiagnosticReport report;
report.collect_system_info();
report.collect_performance_stats();
report.collect_recent_logs();
report.export_to_file("turbosnail_diagnostic_report.json");
```

### Network Diagnostics

#### Printer Network Testing
```bash
# Test basic connectivity
ping [printer_ip]

# Test MQTT port
telnet [printer_ip] 1883

# Test HTTP interface (if available)
curl http://[printer_ip]/status
```

#### Network Configuration Validation
```cpp
NetworkDiagnostics diag;
auto network_info = diag.analyze_network_configuration();

std::cout << "Local IP: " << network_info.local_ip << std::endl;
std::cout << "Subnet: " << network_info.subnet_mask << std::endl;
std::cout << "Gateway: " << network_info.gateway << std::endl;

auto reachable_printers = diag.scan_for_printers(network_info.subnet);
for (const auto& printer : reachable_printers) {
    std::cout << "Found printer: " << printer.name 
              << " at " << printer.ip_address << std::endl;
}
```

---

*For additional support not covered in this guide, please contact the TurboSnail support team with diagnostic logs and system information.*