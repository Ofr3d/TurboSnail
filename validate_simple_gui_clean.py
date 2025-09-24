#!/usr/bin/env python3
"""
Simple validation script for the SimpleGUI components
This script validates the structure and basic functionality without requiring compilation
"""

import os
import sys
import re
from pathlib import Path

def check_file_exists(filepath, description):
    """Check if a file exists and report the result"""
    if os.path.exists(filepath):
        print(f"[OK] {description}: {filepath}")
        return True
    else:
        print(f"[FAIL] {description}: {filepath} - MISSING")
        return False

def check_class_definition(filepath, classname):
    """Check if a class is defined in a file"""
    try:
        with open(filepath, 'r', encoding='utf-8') as f:
            content = f.read()
            if f"class {classname}" in content:
                print(f"[OK] {filepath}: Class {classname} found")
                return True
            else:
                print(f"[FAIL] {filepath}: Class {classname} NOT found")
                return False
    except Exception as e:
        print(f"[ERROR] Error reading {filepath}: {e}")
        return False

def check_method_definition(filepath, classname, methodname):
    """Check if a method is defined in a class"""
    try:
        with open(filepath, 'r', encoding='utf-8') as f:
            content = f.read()
            pattern = rf"class {classname}.*?\}}"
            class_match = re.search(pattern, content, re.DOTALL)
            if class_match:
                class_content = class_match.group(0)
                if methodname in class_content:
                    print(f"[OK] {filepath}: Method {classname}::{methodname} found")
                    return True
                else:
                    print(f"[FAIL] {filepath}: Method {classname}::{methodname} NOT found")
                    return False
            else:
                print(f"[FAIL] {filepath}: Class {classname} not found")
                return False
    except Exception as e:
        print(f"[ERROR] Error reading {filepath}: {e}")
        return False

def check_include(filepath, include_file):
    """Check if a file includes another file"""
    try:
        with open(filepath, 'r', encoding='utf-8') as f:
            content = f.read()
            if f'#include "{include_file}"' in content or f'#include <{include_file}>' in content:
                print(f"[OK] {filepath}: Includes {include_file}")
                return True
            else:
                print(f"[FAIL] {filepath}: Missing include {include_file}")
                return False
    except Exception as e:
        print(f"[ERROR] Error reading {filepath}: {e}")
        return False

def validate_simple_gui():
    """Main validation function"""
    print("Validating SimpleGUI Components")
    print("=" * 50)

    base_path = Path("D:\\TurboSnail")
    success_count = 0
    total_checks = 0

    # Check if all required files exist
    required_files = [
        ("simple_gui.hpp", "Main GUI header"),
        ("simple_gui.cpp", "Main GUI implementation"),
        ("model_viewer.hpp", "Model viewer header"),
        ("model_viewer.cpp", "Model viewer implementation"),
        ("settings_panel.hpp", "Settings panel header"),
        ("settings_panel.cpp", "Settings panel implementation"),
        ("file_dialog.hpp", "File dialog header"),
        ("file_dialog.cpp", "File dialog implementation"),
        ("progress_display.hpp", "Progress display header"),
        ("progress_display.cpp", "Progress display implementation"),
    ]

    print("\nFile Existence Checks:")
    for filename, description in required_files:
        total_checks += 1
        if check_file_exists(base_path / filename, description):
            success_count += 1

    # Check class definitions
    print("\nClass Definition Checks:")
    class_checks = [
        ("simple_gui.hpp", "SimpleGUI"),
        ("model_viewer.hpp", "ModelViewer"),
        ("settings_panel.hpp", "SettingsPanel"),
        ("file_dialog.hpp", "FileDialog"),
        ("progress_display.hpp", "ProgressDisplay"),
    ]

    for filename, classname in class_checks:
        total_checks += 1
        if check_class_definition(base_path / filename, classname):
            success_count += 1

    # Check key methods
    print("\nMethod Definition Checks:")
    method_checks = [
        ("simple_gui.hpp", "SimpleGUI", "initialize"),
        ("simple_gui.hpp", "SimpleGUI", "load_model"),
        ("simple_gui.hpp", "SimpleGUI", "slice_model"),
        ("simple_gui.hpp", "SimpleGUI", "export_gcode"),
        ("model_viewer.hpp", "ModelViewer", "render"),
        ("model_viewer.hpp", "ModelViewer", "handle_input"),
        ("settings_panel.hpp", "SettingsPanel", "render"),
        ("settings_panel.hpp", "SettingsPanel", "get_slice_settings"),
        ("file_dialog.hpp", "FileDialog", "show_open_model_dialog"),
        ("file_dialog.hpp", "FileDialog", "show_save_gcode_dialog"),
        ("progress_display.hpp", "ProgressDisplay", "render"),
        ("progress_display.hpp", "ProgressDisplay", "update_progress"),
    ]

    for filename, classname, methodname in method_checks:
        total_checks += 1
        if check_method_definition(base_path / filename, classname, methodname):
            success_count += 1

    # Check includes
    print("\nInclude Dependency Checks:")
    include_checks = [
        ("simple_gui.cpp", "simple_gui.hpp"),
        ("simple_gui.cpp", "model_viewer.hpp"),
        ("simple_gui.cpp", "settings_panel.hpp"),
        ("simple_gui.cpp", "file_dialog.hpp"),
        ("simple_gui.cpp", "progress_display.hpp"),
        ("model_viewer.cpp", "model_viewer.hpp"),
        ("model_viewer.cpp", "ui/imgui/d3d11_model_viewer.hpp"),
        ("settings_panel.cpp", "settings_panel.hpp"),
        ("file_dialog.cpp", "file_dialog.hpp"),
        ("progress_display.cpp", "progress_display.hpp"),
    ]

    for filename, include_file in include_checks:
        total_checks += 1
        if check_include(base_path / filename, include_file):
            success_count += 1

    # Check for existing dependencies
    print("\nExternal Dependency Checks:")
    dependency_checks = [
        ("ui/imgui/d3d11_model_viewer.hpp", "D3D11 Model Viewer"),
        ("input/multi_format_loader.hpp", "Multi-format Loader"),
        ("utils/logging.hpp", "Logging System"),
        ("engine/geometry/geometry_types.hpp", "Geometry Types"),
    ]

    for filename, description in dependency_checks:
        total_checks += 1
        if check_file_exists(base_path / filename, description):
            success_count += 1

    # Summary
    print("\n" + "=" * 50)
    print(f"Validation Summary:")
    print(f"   Total checks: {total_checks}")
    print(f"   Passed: {success_count}")
    print(f"   Failed: {total_checks - success_count}")
    print(f"   Success rate: {success_count/total_checks*100:.1f}%")

    if success_count == total_checks:
        print("SUCCESS: All validation checks passed!")
        return True
    else:
        print("WARNING: Some validation checks failed")
        return False

if __name__ == "__main__":
    success = validate_simple_gui()
    sys.exit(0 if success else 1)