> Status: canonical-draft
> History: 2026-06-06 created for V0.8.1.0 documentation supplementation
> Language: EN
> Pair: docs/03-architecture/deployment/single-process-deployment.md

# Single-Process Deployment Guide

This guide explains how to build the Huayan Runtime from source and run it in single-process mode. This is the default V0.1 deployment mode for local validation, demos, and small standalone projects.

## 1. Prerequisites

| Dependency | Minimum Version | Notes |
|------------|----------------|-------|
| Qt | 6.8.3 | Qt Core, Quick, QuickControls2, QuickTemplates2, QuickLayouts, QuickDialogs2, Network, Sql |
| CMake | 3.27 | Build system |
| Ninja | 1.10 | Build tool (recommended) |
| C++ Compiler | GCC 11+ / Clang 14+ | C++20 support |
| Git | 2.30+ | Source control |

System dependency installation (Ubuntu 22.04):

```bash
# Install Qt 6.8.3 (via online installer or package manager)
# Install build tools
sudo apt install cmake ninja-build build-essential git
```

## 2. Building from Source

```bash
# Clone repository
git clone --recursive https://github.com/skawu/huayan.git
cd huayan

# Configure CMake (Release mode)
cmake -B build -G Ninja \
    -DCMAKE_PREFIX_PATH=/opt/Qt/6.8.3/gcc_64 \
    -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build build --parallel

# Run tests
ctest --test-dir build --output-on-failure
```

Build artifacts:
- Runtime executable: `build/bin/SCADARuntime`
- Shared library: `build/lib/libHuayanShared.so`

### 2.1 Debug Build

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Debug mode includes assertions and verbose logging, suitable for development.

## 3. Running the Runtime

```bash
# Run minimal demo project
./build/bin/SCADARuntime --project examples/runtime-minimal/minimal-demo.hy

# Run V0.1 validation project
./build/bin/SCADARuntime --project examples/v0.1/minimal-runtime-project/minimal-runtime-project.hy
```

## 4. Environment Variables Reference

| Variable | Default | Description |
|----------|---------|-------------|
| `QT_QPA_PLATFORM` | (auto) | Qt graphics platform (xcb, wayland, offscreen) |
| `QT_LOGGING_RULES` | (none) | Qt logging rule control |
| `HUAYAN_DATA_DIR` | `./data` | Data files directory |
| `HUAYAN_LOG_DIR` | `./logs` | Log files directory |
| `HUAYAN_CONFIG_DIR` | `./config` | Configuration files directory |

## 5. Directory Layout

Recommended directory structure for single-process deployment:

```
huayan/
├── build/                        # Build directory
│   ├── bin/
│   │   └── SCADARuntime          # Runtime executable
│   └── lib/
│       └── libHuayanShared.so    # Shared library
├── examples/                     # Example projects
├── data/                         # Runtime data
│   └── <project>/
│       ├── tags/                 # Tag data
│       └── events/               # Event history
├── logs/                         # Log output
│   └── runtime.log
├── config/                       # Runtime configuration
│   └── runtime.ini
└── projects/                     # .hy project files
    └── my-project.hy
```

## 6. Deployment Verification

Use the unified validation script to verify correct deployment:

```bash
python tools/validation/validate_v0_1.py --build-dir build
```

## 7. Known Limitations

- Single-process mode does not support cross-machine deployment
- Data persistence relies on JSON files (no external database)
- MQTT communication is local; network MQTT requires separated mode
- No horizontal scaling support for multiple instances
