# Huayan SCADA

Huayan is an open-source industrial SCADA (Supervisory Control and Data Acquisition) / configuration platform based on Qt 6.

## Project Goals (V1.0.0.0)

- **Ready-to-use**: Out-of-the-box functionality with minimal setup
- **Runnable samples**: All sample projects can be loaded and run
- **Basic edit loop**: Complete Designer edit → save → Runtime load workflow
- **Project loading**: Runtime can load and display projects

## Core Capabilities

- **Designer**: Visual editor for creating and editing SCADA projects
- **Runtime**: Runtime engine for executing and displaying SCADA projects
- **ProjectDocument**: Central project data structure and serialization
- **RuntimeDataBridge**: Unified data bridge for runtime tag management
- **Shared Component Library**: Reusable QML components for industrial UI
- **Shared Resource Library**: Unified icons, images, and visual assets
- **V1 Main Sample**: Comprehensive baseline sample project
- **5 Industrial Scenario Samples**: Real-world industrial monitoring scenarios

## Quick Start

### Recommended: VSCode + CMake Tools
1. Install VSCode and CMake Tools extension
2. Press `Ctrl+Shift+P` and run:
   - `CMake: Clean`
   - `CMake: Configure`
   - `CMake: Build`
   - `CMake: Install`

### Alternative: Command Line
```powershell
# Unified build entry (recommended)
powershell -ExecutionPolicy Bypass -File tools/product/Invoke-V1Build.ps1

# Product pipeline (for validation and packaging)
powershell -ExecutionPolicy Bypass -File tools/product/Invoke-ProductPipeline.ps1 -BuildDir build -ProjectPath examples/projects/v1/huayan-v1-baseline.huayan.json
```

## Prohibited Build Commands

- ❌ `cmake ..`
- ❌ `make`
- ❌ `nmake`
- ❌ Visual Studio generator detection
- ❌ Sub-build directories

## Sample Projects

- **V1 Main Sample**: `examples/projects/v1/huayan-v1-baseline.huayan.json`
- **Scenario Samples**:
  - `examples/projects/v1/scenarios/conveyor-line-monitoring.huayan.json`
  - `examples/projects/v1/scenarios/pump-station-monitoring.huayan.json`
  - `examples/projects/v1/scenarios/silo-storage-monitoring.huayan.json`
  - `examples/projects/v1/scenarios/video-joint-monitoring.huayan.json`
  - `examples/projects/v1/scenarios/power-environment-monitoring.huayan.json`

## Starting from Package

After extracting the release package:

1. **Start Designer**:
   ```
   bin/SCADADesigner.exe
   ```

2. **Start Runtime with main sample**:
   ```
   bin/SCADARuntime.exe --project examples/projects/v1/huayan-v1-baseline.huayan.json
   ```

## Documentation Navigation

- **User Documentation**:
  - Quick Start from Package: `docs/user/quick-start-from-package-v1.md`
  - First Hour Experience: `docs/user/first-hour-experience-v1.md`
  - Sample Projects: `docs/user/sample-projects-v1.md`

- **Developer Documentation**:
  - Developer Quickstart: `docs/developer/developer-quickstart.md`
  - Model Execution Rules: `docs/developer/model-execution-rules.md`
  - Branch and PR Workflow: `docs/developer/branch-and-pr-workflow.md`

- **Product Documentation**:
  - Product Roadmap: `docs/product/product-roadmap.md`
  - V1 Feature List: `docs/product/v1-feature-list.md`

- **Design Documentation**:
  - Resource System: `docs/design/resource-system-v1.md`
  - Icon and Asset Guidelines: `docs/design/icon-and-asset-guidelines-v1.md`

## Development

### Environment Requirements
- Qt 6.8.3 (MinGW 13.1.0 kit)
- CMake 3.25+
- Ninja 1.11+
- MinGW 13.1.0

### Build Instructions
See `docs/developer/developer-quickstart.md` for detailed build instructions.

### Model Execution Rules
All model executors must follow the rules in `docs/developer/model-execution-rules.md`.

## Issue and Roadmap Management

- **Issues**: Use GitHub Issues for bug reports, feature requests, and questions
- **Roadmap**: See `docs/product/product-roadmap.md` for project roadmap
- **V1 Feature List**: See `docs/product/v1-feature-list.md` for V1.0.0.0 feature scope

## Contributing

Contributions are welcome! Please:
1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Submit a pull request

## License

Huayan is released under the Apache License 2.0.
