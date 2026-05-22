# CMake Build and Install

Huayan uses one CMake build directory only: `build/`.

Developers should use the same configure, build, and install sequence on Windows and Linux:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
cmake --install build --config Release
```

Do not create alternate build directories such as `build-windows`, `build-linux`, `build-release`, `build-debug`, or `build-vs`.

If a clean rebuild is needed, delete `build/` and run the same three commands again. Do not keep parallel build directory variants in the repository workspace.

## Install Layout

The default install prefix is `build/install`.

After `cmake --install build --config Release`, run Designer and Runtime from the install directory:

```bash
build/install/bin/SCADADesigner
build/install/bin/SCADARuntime
```

On Windows, the executable names include `.exe`:

```powershell
build\install\bin\SCADADesigner.exe
build\install\bin\SCADARuntime.exe
```

The install step deploys Qt runtime dependencies through Qt's CMake deployment API. It must not copy runtime dependencies from VS Code, Trae, or other host application directories.

Expected install contents include:

- `bin/SCADADesigner` or `bin/SCADADesigner.exe`
- `bin/SCADARuntime` or `bin/SCADARuntime.exe`
- Qt runtime libraries
- Qt plugins, including `platforms/qwindows.dll` on Windows
- Qt QML/runtime deployment output where required by the platform
- `examples/projects/v1`
- `README_CN.md`

## CI Rule

CI must validate both build and install:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
cmake --install build --config Release
```

The install layout check must verify the two application executables, `examples/projects/v1`, and `README_CN.md`. Windows CI must also verify `platforms/qwindows.dll`.
