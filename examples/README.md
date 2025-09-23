# TurboSnail Example Files

This directory contains sample 3D models and configuration files for testing and demonstrating TurboSnail's capabilities.

## Files Included

### Test Models
- **test_cube.stl** - Simple 20mm cube for basic testing
- **test_cube_binary.stl** - Binary STL version of the cube
- **3dbenchy.stl** - The famous 3D printing benchmark boat (when available)
- **trophy-blank.stl** - Trophy blank model for testing complex geometries

### Configuration Examples
- **printer_profiles.json** - Sample printer configurations
- **material_profiles.json** - Common material settings
- **print_presets.json** - Quality and speed presets

## Usage

1. **Load a Model**: In TurboSnail, go to File → Open and select any STL file
2. **Slice the Model**: Use default settings or customize for your printer
3. **Generate G-code**: Click Slice to generate printer-ready G-code
4. **Export**: Save the G-code file to your SD card or send directly to printer

## Testing Recommendations

### Basic Functionality Test
1. Load `test_cube.stl`
2. Use default settings
3. Slice and verify G-code generation
4. Check estimated print time and material usage

### Advanced Features Test
1. Load `3dbenchy.stl`
2. Enable AI orientation optimization
3. Try different infill patterns
4. Test support generation settings

### Print Quality Test
1. Load `trophy-blank.stl`
2. Use different quality presets
3. Test layer height variations
4. Compare with slicer previews

## File Formats Supported

### Input Formats
- **STL** - Standard Tessellation Language (.stl)
- **OBJ** - Wavefront OBJ (.obj)
- **3MF** - 3D Manufacturing Format (.3mf)
- **PLY** - Polygon File Format (.ply)
- **STEP** - Standard for the Exchange of Product Data (.step, .stp)

### Output Formats
- **G-code** - Printer control files (.gcode, .gco)
- **3MF** - 3D Manufacturing Format with embedded settings

## Printer Profiles

### Pre-configured Printers
- **Generic FDM** - Basic FDM printer settings
- **Bambu Lab A1** - Bambu Lab A1 series
- **Bambu Lab X1C** - Bambu Lab X1 Carbon
- **Prusa MK4** - Prusa MK4 with MMU
- **Creality Ender 3** - Creality Ender 3 series

### Custom Profiles
You can create custom printer profiles by:
1. Going to Settings → Printer Profiles
2. Clicking "Add New Profile"
3. Entering your printer specifications
4. Saving the profile

## Material Profiles

### Common Materials
- **PLA** - Default settings for PLA filament
- **ABS** - High-temperature ABS settings
- **PETG** - PETG filament with moderate temps
- **TPU** - Flexible filament settings
- **Carbon Fiber** - Reinforced materials

## Print Presets

### Quality Levels
- **Draft** - Fast, low-quality prints
- **Standard** - Balanced speed and quality
- **Fine** - High-quality, detailed prints
- **Ultra Fine** - Maximum detail, slow speed

### Special Presets
- **Bridging** - Optimized for bridging gaps
- **Supports** - Support structure settings
- **Infill** - Infill density patterns
- **Vase Mode** - Spiral vase printing

## Troubleshooting

### Model Loading Issues
- Ensure files are not corrupted
- Check file permissions
- Try different file formats
- Verify mesh integrity

### Slicing Problems
- Check printer profile settings
- Verify material specifications
- Adjust model orientation
- Check for mesh errors

### G-code Issues
- Verify printer compatibility
- Check temperature settings
- Validate bed dimensions
- Test on scrap material first

## Community Support

For additional help and community examples:
- **GitHub**: https://github.com/turbosnail/turbosnail
- **Discord**: Join our community server
- **Documentation**: Check the docs/ directory
- **Forums**: Community support and discussions

## Contributing

We welcome contributions to the example files! Please:
1. Test your models thoroughly
2. Include proper attribution
3. Follow our file naming conventions
4. Update documentation accordingly

---

*These examples are provided for testing and educational purposes. Always verify settings before printing.*