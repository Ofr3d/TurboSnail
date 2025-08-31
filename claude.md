This is MakoSlicer project. It is about improving slicing efficiency, improve print strength, quality of 3d prints and cut down printing times.
First think through the problem, read the codebase for relevant files.
The plan should have a list of todo items that you can check off as you complete them
Before you begin working, check in with me and I will verify the plan.
Then, begin working on the todo items, marking them as complete as you go.
Please every step of the way just give me a high level explanation of what changes you made
Make every task and code change you do as simple as possible. We want to avoid making any massive or complex changes. 
Every change should impact as little code as possible. Everything is about simplicity.
Create a file where you document all the features we create, its stage of development and read it before moving forward in order not to work on something we solved already.

# Mako Intelligent Slicer Implementation Roadmap for Claude Code

## Critical Technical Foundation
*Architecture Decision*: Abandon OrcaSlicer integration approach. Build on proven production stack:
- *CGAL*: Robust computational geometry (manifold checks, self-intersection repair, AABB_tree for ray queries)
- *Manifold*: Guaranteed-manifold Boolean operations (adopted by OpenSCAD, Blender)
- *Intel Embree*: Fast ray-casting for overhang detection (1.5-6x speedup over naive CPU)
- *lib3mf*: Modern file I/O with metadata support

*Performance Benchmarks* (1M triangle STL on modern CPU):
- Overhang detection with Embree: <1 second
- Mesh-to-SDF conversion: 1-3 seconds
- Boolean operations with Manifold: 2-10 seconds
- Per-layer slicing/offsetting: few hundred milliseconds

## Phase 1: Core Geometry Engine (8-12 weeks)
*Objective*: Build robust geometric foundation using battle-tested libraries

*Implementation Tasks*:
1. *Mesh Analysis Module* (CGAL-based)
   cpp
   // Implement using CGAL::Polygon_mesh_processing
   - Manifold validation and repair
   - Self-intersection detection/removal
   - Wall thickness analysis via offsets
   - Sharp feature detection
   

2. *Ray-Casting Engine* (Embree integration)
   cpp
   // Fast visibility and overhang analysis
   - Build BVH acceleration structures
   - Hemisphere visibility queries for support detection
   - Wall-to-wall distance calculations
   

3. *File I/O System* (lib3mf integration)
   cpp
   // Support 3MF custom resources for caching analysis data
   - Per-triangle risk scores
   - Thickness maps
   - Visibility heatmaps
   - Support span data
   

*Validation Criteria*: Process Thingi10K dataset without crashes, achieve benchmark performance targets

## Phase 2: Smart Width Distribution (4-6 weeks)
*Critical Insight*: Learn from Arachne's proven adaptive line width approach rather than replacing it

*Implementation Strategy*:
1. *Study libArachne* codebase for thin-wall handling
2. *Enhance existing logic* with visibility-based error prioritization
3. *Integrate CGAL offset calculations* for robust width analysis
4. *Add physics constraints* (30-150% nozzle diameter limits)

*Key Algorithm*:
cpp
// Vector-based width distribution using CGAL primitives
- Use CGAL::straight_skeleton for medial axis analysis
- Apply visibility-weighted error distribution
- Validate printability constraints before application


## Phase 3: Intelligent Toolpath Optimization 
*Objective*: Implement Tsinghua O(m·log^(2/3) n) algorithm with smart crossing strategies

*Implementation Tasks*:
1. *Advanced pathfinding algorithms*
2. *Segment chaining for continuous paths*
3. *Grid-structure intelligent crossing* (eliminate unnecessary retractions)
4. *Material flow optimization* during crossings

*Performance Target*: 15-25% print time reduction on complex geometries

## Phase 4: Orientation Intelligence 
*Warning*: Pure ML approaches don't generalize well. Use rule-based foundation with ML enhancement.

*Implementation Strategy*:
1. *Geometric feature extraction*:
   - Support volume calculations
   - Overhang surface area analysis
   - Center of gravity positioning
   - Wall thickness histograms

2. *Multi-objective optimization*:
   - Speed priority: Minimize Z-height
   - Quality priority: Minimize overhangs on visible surfaces
   - Material priority: Minimize support volume

3. *ML Integration* (use Slice-100K dataset for training):
   - Gradient boosting for printability scoring
   - Validate on Thingi10K benchmark
   - Implement fallback to rule-based scoring

4. *Printer-specific branching*:
   - Bed-slinger optimizations (Y-axis limitations)
   - Stationary bed optimizations (all-axis equal capability)

## Phase 5: Critical Zone Enhancement
*Objective*: Improve adhesion at infill start points using proven techniques

*Implementation*:
- Ray-cast analysis to detect infill-to-wall transitions
- Apply 1.5x width multiplier for first 2-3mm of critical paths
- Mat