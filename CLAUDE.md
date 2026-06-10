# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

**dlt-viewer** is a cross-platform Qt-based GUI and CLI application for viewing, filtering, analyzing, and converting Diagnostic Log and Trace (DLT) files. The project also includes a plugin system for extensibility and CLI tools for batch processing.

- **Repository**: https://github.com/COVESA/dlt-viewer
- **License**: Mozilla Public License 2.0 (MPL-2.0)
- **Language**: C++17 (Qt5/Qt6), CMake build system
- **Platforms**: Windows, Linux, macOS

## Build System & Commands

### CMake Configuration

The project uses **CMake 3.15+** with Ninja as the default generator. Key CMake variables:

- `CMAKE_BUILD_TYPE`: Debug, Release, RelWithDebInfo, MinSizeRel (default: Release)
- `DLT_PARSER`: Build the parser GUI tool (OFF by default)
- `DLT_DUMMY_PLUGINS`: Build example dummy plugins (OFF by default)
- `DLT_NON_FUNCTIONAL_PLUGINS`: Build deprecated plugins (OFF by default)
- `DLT_USE_QT_RPATH`: Use RPATH for Qt libraries (ON for non-Windows)
- `DLT_INSTALL_SDK`: Install SDK headers and libraries (ON by default)
- `QT_PREFIX`: Set to Qt5 or Qt6 (detected automatically)

### Windows Build

**Requirements**: Qt5 (5.15.2+) or Qt6 (6.7.3+), MSVC 2017/2019+, CMake, Ninja

```batch
# Basic build via batch script (interactive)
build_sdk_windows_qt6_MSVC_cmake_interactive.bat

# Manual CMake build (x86_64)
mkdir build
cd build
cmake -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:\Qt\Qt6.7.3\msvc2019_64\lib\cmake ..
cmake --build .

# Manual build for ARM
cmake -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:\Qt\Qt6.7.3\msvc2019_arm64\lib\cmake ..
cmake --build .

# Install
cmake --install . --prefix C:\DltViewerSDK

# Package (requires 7z and NSIS)
cpack -G 7Z -v
cpack -G NSIS -v
```

### Linux Build

**Requirements**: Qt 5.15.13+, build-essential, libqt5serialport5-dev, CMake, Ninja

```bash
# Install dependencies (Ubuntu 22.04 / 24.04)
sudo apt install build-essential cmake ninja-build qtbase5-dev libqt5serialport5-dev

# Build
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build .

# Install system-wide
sudo cmake --install . --prefix /usr/local

# Or local install (to avoid sudo)
cmake -DCMAKE_BUILD_TYPE=Release -DDLT_USE_STANDARD_INSTALLATION_LOCATION=OFF ..
cmake --install . --prefix ./install
```

### macOS Build

**Requirements**: Qt5/Qt6 (via Homebrew or official installer), CMake, Ninja, Xcode Command Line Tools

```bash
# Using Homebrew Qt
brew install qt@5

# Build (arm64)
mkdir build && cd build
Qt5_DIR="/opt/homebrew/opt/qt5" cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build .

# Or x86
Qt5_DIR="/usr/local/opt/qt" cmake -DCMAKE_BUILD_TYPE=Release ..

# Install
cmake --install . --prefix install
# App bundle: open -a $(pwd)/install/DLTViewer.app
```

### Using CMake Presets

Presets are defined in `CMakePresets.json` for common configurations:

```bash
# List available presets
cmake --list-presets

# Configure with preset (e.g., debug-gcc)
cmake --preset debug-gcc

# Build with preset
cmake --build --preset release-gcc
```

## Testing

### Running All Tests

Tests require **Google Test (GTest)** to be installed. The CMake configuration automatically discovers GTest.

```bash
# Build and run all tests
cd build
ctest

# Run tests with verbose output
ctest --verbose

# Run a specific test
ctest -R test_qdlt -V
```

### Test Executables

Located in `qdlt/tests/`:

- `test_qdlt`: Core qdlt library tests (message matching, control messages, arguments)
- `test_dltoptmanager`: Option manager singleton tests
- `test_dltv2fileraw`: Raw DLT file parsing tests (requires test data in source dir)

### Example: Running a Single Test

```bash
# Directly run the test executable
./build/qdlt/tests/test_qdlt

# Or via ctest with regex filter
ctest -R "test_qdlt" -V
```

## Code Style & Formatting

### Clang Format

The project uses **clang-format** for code formatting. Config is in `.clang-format`:

```yaml
BasedOnStyle: LLVM
ColumnLimit: 100
IndentWidth: 4
PointerAlignment: Left
```

### Formatting Commands

```bash
# Format a single file
clang-format -i src/mainwindow.cpp

# Format all C++ files in the project
find . -name "*.cpp" -o -name "*.h" | xargs clang-format -i

# Check formatting without modifying
clang-format --dry-run -Werror src/mainwindow.cpp
```

### Code Standards

- **C++ Standard**: C++17 (set in top-level CMakeLists.txt)
- **Qt Versions**: Qt5 (5.14+) with Qt6 compatibility mode; Qt6 fully supported
- **Compiler**: GCC, Clang, MSVC 2017+

## High-Level Architecture

### Core Components

**qdlt/ (Shared Library)**
- **Purpose**: Core DLT file parsing, filtering, decoding, and plugin interface
- **Key Classes**:
  - `QDltFile`: File I/O, indexing, block-level access
  - `QDltMessage`: In-memory representation of a DLT message (timestamp, ECU, context, payload)
  - `QDltMessageDecoder`: Converts raw frames to QDltMessage objects; handles fragmentation and validation
  - `QDltFilter*`: Filter expressions (AND/OR/NOT predicates); `QDltFilterIndex` for fast evaluation
  - `QDltPluginManager`: Plugin discovery, loading, lifecycle management
  - `QDltSettingsManager`: Configuration persistence (INI format, ~/.dlt/config/config.ini)
  - `QDltExporter`, `QDltImporter`: File format conversion (DLT, text, CSV, MF4, PCAP)
- **Public API**: Headers in `qdlt/` are exported; main entry points are `qdlt.h`, `plugininterface.h`

**src/ (Qt GUI - dlt-viewer executable)**
- **Purpose**: Main GUI application for interactive DLT log viewing and filtering
- **Key Classes**:
  - `MainWindow`: Primary UI controller; manages file open/close, menu actions, project persistence
  - `TableModel`: Qt model for displaying decoded messages; integrates with filter proxy
  - `DltFileIndexer`: Background worker that reads files, decodes messages, applies default filters
  - `DltFileIndexerThread`: Worker thread for indexing; emits signals for batch updates
  - `DltMsgQueue`: Thread-safe message queue for batching decoded messages
  - `FilterDialog`: UI for creating/editing filters
  - `PluginDialog`: Plugin management UI
  - `SettingsDialog`: Global settings and plugin configuration
  - `Project`: Project file persistence (.dlp format) for filters, plugin list, window state
- **Threading Model**:
  - Indexing and decoding run in `DltFileIndexerThread` (worker thread pool)
  - All UI updates on Qt main thread via queued signals/slots
  - Message batches pushed to TableModel via `DltMsgQueue`

**plugin/ (Plugin System)**
- **Purpose**: Extensible decoder and viewer plugins
- **Plugin Types**:
  - **Viewer Plugins** (extend UI): add custom panels, visualizations
  - **Decoder Plugins** (post-process messages): non-verbose mode decoding, custom payload interpretation
  - **Command Plugins**: batch operations (export, filtering)
- **Key Built-in Plugins**:
  - `dltviewerplugin`: Extended UI views
  - `nonverboseplugin`: Decode non-verbose DLT messages with FIBEX files
  - `filetransferplugin`: File transfer message visualization
  - `dltdbusplugin`: D-Bus signal decoding
  - `dlttestrobotplugin`: Test automation integration
  - Dummy plugins (examples for SDK): `dummyviewerplugin`, `dummydecoderplugin`, `dummycommandplugin`, `dummycontrolplugin`
- **Plugin Interface**: `qdlt/plugininterface.h`
  - Plugins inherit `QDLTPluginInterface`
  - Implement hooks: `initPlugin()`, `deInitPlugin()`, `executeCommand()`, `handleMessage()`, `getWidget()`
  - Thread safety: plugins may be called from worker threads; must dispatch to main thread for UI operations
  - Configuration: per-plugin INI files in `~/.dlt/plugins/`, plus project-level settings in .dlp file

**commander/ (CLI Tool - dlt-commander)**
- **Purpose**: Batch command-line conversion and filtering of DLT files
- **Reuses**: qdlt library for parsing, decoding, filtering
- **Key Capabilities**:
  - Convert DLT files to text, CSV, or re-encoded DLT
  - Apply filters during conversion
  - Execute plugin commands in batch mode
  - Multi-filter export (one file per filter)

**parser/ (Optional GUI Tool - dlt-parser)**
- **Purpose**: Standalone parser UI tool (conditionally built with `DLT_PARSER=ON`)
- **Current Status**: Example tool for demonstrating core functionality; full development deferred

### Data Flow: File Open → Display

1. **User opens .dlt file** (MainWindow)
2. **QDltFile indexes file** (reads headers, builds message offset table)
3. **DltFileIndexer spawns worker thread** (DltFileIndexerThread)
4. **Worker reads segments** from file, **decodes frames** via QDltMessageDecoder
5. **PluginManager invokes hooks** on decoded messages (e.g., annotation, decoding)
6. **Messages batched** into DltMsgQueue (typically 100–500 at a time)
7. **TableModel updated** on main thread via queued signal; view reflects proxy filter
8. **Indexer reports progress** and completion; user can apply filters, search, export

### Concurrency Model

- **Worker threads**: QDltFileIndexerThread, optional thread pool for concurrent indexing
- **Main thread**: Qt event loop; all UI updates via queued signals/slots
- **Plugin callbacks**: May be invoked on worker threads; plugins must be reentrant or dispatch UI to main thread
- **LRU cache**: Decoded payloads cached in-memory with eviction; see `qdltlrucache.hpp`
- **Message queue**: `DltMsgQueue` is thread-safe; uses mutexes and condition variables

### Plugin Architecture

**Plugin Discovery & Loading**
- Plugins searched in: `${CMAKE_INSTALL_PREFIX}/plugins/` (Windows), `./plugins/` (relative), or configured search paths
- Project file stores per-project plugin list and execution order
- Plugin settings: global (config.ini) + per-project (.dlp)

**Plugin Hook Invocation**
- `loadConfig()`: Load plugin-specific config file
- `initPlugin()`: Initialize; return error if init fails
- `deInitPlugin()`: Clean up on unload
- `executeCommand()`: Handle batch commands (e.g., "export|type|path")
- `handleMessage()`: Decode or annotate a message (may be called on worker thread)
- `getWidget()`: Return UI panel for docking (only called on main thread)

### File Format Support

- **DLT (.dlt)**: Binary Diagnostic Log and Trace format (native)
- **Project (.dlp)**: XML; stores filters, plugins, window state
- **Filter (.dlf)**: Text; reusable filter definitions
- **Export formats**: Text, CSV (configurable delimiter), re-encoded DLT, decoded DLT, PCAP, MF4

### Settings & Configuration

- **Global Config**: `~/.dlt/config/config.ini` (QDltSettingsManager)
  - Window geometry, dock state
  - Plugin search paths
  - Recent files, UI preferences
- **Project File**: `.dlp` (XML via Project class)
  - Filter list
  - Plugin instance list and execution order
  - Plugin-specific settings per project
  - Window layout snapshot
- **Plugin Config**: Plugin-managed; typically in `~/.dlt/plugins/<pluginname>.ini` or per-project

## Workflow Tips

### CI/CD & Packaging

The project uses **GitHub Actions** (.github/workflows/BuildPR.yml) to:
- Build on Windows (x86_64, ARM), Ubuntu (22.04, 24.04), macOS (14, 15, 15-intel)
- Run unit tests
- Generate installers (NSIS, 7z for Windows; .deb for Linux; DMG for macOS)
- Create releases with multi-platform artifacts

### Common Workflow: Adding a Feature

1. **Modify qdlt library**: Add functionality to qdlt/ (e.g., new filter type, message field)
   - Update `qdlt.h` public interface if needed
   - Add unit tests in `qdlt/tests/`
2. **Update UI** (src/): Integrate new qdlt feature into MainWindow, dialogs, etc.
3. **Test locally**:
   ```bash
   cmake --preset release-gcc && cmake --build --preset release-gcc
   ctest --test-dir build/release-gcc/qdlt -V
   ./build/release-gcc/bin/dlt-viewer <test.dlt>
   ```
4. **Format code**:
   ```bash
   clang-format -i src/mainwindow.cpp qdlt/qdltfile.cpp
   ```
5. **Run full CI locally** (optional): Use the same steps as GitHub Actions

### Common Workflow: Creating a Plugin

1. Copy an example plugin from `plugin/dummyviewerplugin/` or `plugin/nonverboseplugin/`
2. Implement `QDLTPluginInterface` methods in your plugin class
3. Add `add_subdirectory(yourplugin)` to `plugin/CMakeLists.txt`
4. Build and test:
   ```bash
   cmake -DDLT_DUMMY_PLUGINS=ON ..
   cmake --build .
   ```
5. Plugin will appear in bin/plugins/ after build
6. Distribute as a compiled .dll/.so/.dylib; users can place in plugin search path

## Key Files & Directories

| Path | Purpose |
|------|---------|
| `CMakeLists.txt` | Top-level build config; includes src/, qdlt/, plugin/, commander/, parser/ |
| `CMakePresets.json` | Build presets for common configurations (debug-gcc, release-gcc, etc.) |
| `.clang-format` | Code formatting rules (LLVM-based, 100-col limit) |
| `qdlt/` | Shared library: file I/O, message decoding, filtering, plugin API |
| `src/` | Qt GUI (dlt-viewer executable); depends on qdlt library |
| `plugin/` | Plugin implementations and examples |
| `commander/` | CLI tool for batch file conversion |
| `parser/` | Optional GUI parser tool |
| `scripts/` | Build and packaging scripts per platform (windows/, linux/, darwin/) |
| `doc/` | HLD.md, LLD.md, architecture diagrams, user manual, plugin guide |
| `.github/workflows/` | GitHub Actions CI/CD (BuildPR.yml) |
| `filters/` | Example filter files (.dlf) |

## Documentation References

- **README.md**: Project overview, command-line usage, software/hardware requirements
- **INSTALL.md**: Detailed install instructions per platform, doxygen documentation generation
- **doc/HLD.md**: High-level design; architecture, components, data flows, concurrency
- **doc/LLD.md**: Low-level design; implementation detail, threading rules, interfaces, test strategies
- **ReleaseNotes_Viewer.txt**: Version history and feature changelog

## Debugging & Troubleshooting

### Common Build Issues

- **Qt not found**: Set `QT_PREFIX` or `CMAKE_PREFIX_PATH` explicitly
  ```bash
  cmake -DCMAKE_PREFIX_PATH=/opt/homebrew/opt/qt5/lib/cmake ..
  ```
- **Plugin not loaded**: Check `~/.dlt/config/config.ini` for plugin search path; verify .dll/.so exists in bin/plugins/
- **Linker errors on macOS**: Use `DLT_USE_QT_RPATH=ON` if Qt is in non-standard location

### Debug Builds

```bash
cmake -DCMAKE_BUILD_TYPE=Debug ..
cmake --build .
# Run with debugger: gdb ./build/bin/dlt-viewer or use IDE
```

### Message Indexing Performance

For very large files (>1GB), consider:
- Increase batch size in `DltFileIndexerThread::run()` if needed
- LRU cache may need tuning in `qdlt/qdltlrucache.hpp` (default: 100 decoded payloads)
