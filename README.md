<div align="center">

# Scarlett Plus

**Native C++20 / Win32 utility for performance optimization on Windows**

*Releases local resources so that programs and scripts can use the largest possible share of the machine, with full restoration of the original system settings available at any time.*

<br>

![Platform](https://img.shields.io/badge/Platform-Windows%2010%2F11%20x64-0078D6?style=for-the-badge)
![Language](https://img.shields.io/badge/Language-C%2B%2B20%20Win32-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![Open Source](https://img.shields.io/badge/Open%20Source-Yes-success?style=for-the-badge&logo=opensourceinitiative&logoColor=white)
![Version](https://img.shields.io/badge/Version-0.1.4-orange?style=for-the-badge)

</div>

---

## Table of Contents

- [Overview](#overview)
- [Multi-Language Support](#multi-language-support)
- [Project Structure](#project-structure)
- [Building](#building)
- [Configuration and Process Whitelist](#configuration-and-process-whitelist)
- [Security and Warnings](#security-and-warnings)
- [Project Status](#project-status)
- [Open Source](#open-source)

---

## Overview

### Maximum Performance Mode

- Terminates processes of the current user session and background applications that consume RAM, CPU and VRAM, while preserving processes classified as critical.
- Closes `explorer.exe` in a controlled manner.
- Temporarily pauses non-essential Windows services, provided they are running.
- Activates the **Ultimate Performance** power plan, with **High Performance** as an alternative.
- Temporarily disables window animations.
- Performs memory management and release operations (Working Set trimming and NT Standby/Modified List purging).

### Revert Performance Mode

- Restores the original power plan.
- Re-enables Windows animations.
- Resumes the services that were paused.
- Restarts `explorer.exe`.
- Allows reopening user applications, according to the stored configuration.

### Start Scarlett

- Runs the configured script, with support for `series-s.cmd`.
- Offers an optional **automatic boost** before the script is started.
- Allows assigning **high priority** to the process.
- Disables **Power Throttling** when this option is enabled.

### Monitor Tab

- Monitors **CPU, RAM, disk and network** usage.
- Monitors **GPU and VRAM** usage.
- Lists open processes grouped by executable.
- Displays individual **PIDs** and their memory consumption.

### Interface

- Graphical interface built with **Win32/GDI** (`0% GPU/VRAM` when idle).
- Real-time telemetry.
- Multi-language UI (English default, Spanish, Portuguese BR, French) switchable in **Settings**.
- Settings persisted in the `scarlett-plus.ini` file.
- Custom selection of the script to be executed.

---

## Multi-Language Support

Scarlett Plus defaults to **English** and includes built-in language switching directly inside the **Settings** tab:

| Language | Option Label | INI Code |
|----------|--------------|----------|
| **English** *(Default)* | `English` | `en` |
| **Spanish** | `Español` | `es` |
| **Portuguese (Brazil)** | `Português (BR)` | `pt-br` |
| **French** | `Français` | `fr` |

### Performance-First Localization Design

- **Zero runtime overhead**: All translations are stored in a compile-time `constexpr` static lookup table (`src/i18n.h`) inside the binary's read-only `.rdata` section.
- **No extra RAM, CPU, or GPU cost**: No external locale files, no JSON/XML parsers, no hash maps, and zero per-frame heap allocations when rendering labels.
- **Instant preview & persistence**: Selecting a language in **Settings** previews it immediately; clicking **Save** writes `[language] code=<en|es|pt-br|fr>` to `scarlett-plus.ini`, and **Cancel** reverts without saving.
- **Native language labels**: Language buttons always display their native names (`English`, `Español`, `Português (BR)`, `Français`) so you can easily switch back from any locale.

---

## Project Structure

```text
ScarlettPlus/
  .github/workflows/build.yml   # Automated build on GitHub Actions
  docs/HANDOFF.md               # Technical project record
  src/
    app.manifest                # UAC and DPI manifest
    booster.cpp, booster.h      # Optimization and recovery engine
    common.h                    # Structures, config, and Win32 utilities
    i18n.h                      # Zero-overhead multi-language string table (EN, ES, PT-BR, FR)
    main.cpp                    # Program entry point and INI persistence
    monitor.cpp, monitor.h      # System monitoring
    nt_native.h                 # Native Windows NT functions
    resource.rc                 # Win32 resources (EN-US version info & icons)
    ui.cpp, ui.h                # Graphical interface
  CHANGES.md                    # GitHub commit messages and release notes template
  CMakeLists.txt                # CMake configuration
  README.md
```

---

## Building

The project can be built directly from the command line, without additional batch files.

### Requirements

| Requirement | Description |
|-------------|-------------|
| **System** | Windows 10 or Windows 11 (64-bit) |
| **Build Tools** | Visual Studio Build Tools with C++ tools (MSVC) or MinGW-w64 (GCC) |
| **SDK** | Windows SDK installed (included with MSVC or MinGW-w64) |
| **Compiler** | C++20 support enabled |

### Command Line (MSVC)

Open the **Developer Command Prompt for Visual Studio**, change to the project root directory and run the commands below:

```cmd
if not exist build mkdir build

rc /nologo /fo build\resource.res src\resource.rc

cl /nologo /std:c++20 /O2 /W4 /EHsc /utf-8 /DUNICODE /D_UNICODE /Febuild\ScarlettPlus.exe /Fobuild\ src\main.cpp src\booster.cpp src\monitor.cpp src\ui.cpp build\resource.res user32.lib gdi32.lib gdiplus.lib shell32.lib advapi32.lib psapi.lib powrprof.lib comdlg32.lib ole32.lib pdh.lib dxgi.lib /link /SUBSYSTEM:WINDOWS /MANIFEST:NO
```

### Command Line (MinGW-w64)

Make sure `g++` and `windres` (from MSYS2 / MinGW-w64) are in your system `PATH`, change to the project root directory and run the commands below:

```cmd
if not exist build mkdir build

windres src\resource.rc -O coff -o build\resource.res

g++ -std=c++20 -O2 -Wall -Wextra -municode -mwindows -static -static-libgcc -static-libstdc++ -DUNICODE -D_UNICODE src\main.cpp src\booster.cpp src\monitor.cpp src\ui.cpp build\resource.res -o build\ScarlettPlus.exe -luser32 -lgdi32 -lgdiplus -lshell32 -ladvapi32 -lpsapi -lpowrprof -lcomdlg32 -lole32 -lpdh -ldxgi
```

The executable is generated at:

```text
build\ScarlettPlus.exe
```

### CMake

The project can also be built with **CMake** and MSVC:

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

Or with **CMake** and MinGW-w64:

```powershell
cmake -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

### GitHub Actions

A build workflow is provided in `.github/workflows/build.yml`. Changes pushed to the repository trigger the workflow, which produces the executable and publishes it in the **Artifacts** section of the run.

---

## Configuration and Process Whitelist

Settings are stored in `scarlett-plus.ini` (UTF-16 LE) located in the same directory as the executable.

### Language Setting

```ini
[language]
code=en
```

Accepted values: `en` (default), `es`, `pt-br`, `fr`.

### Process Whitelist

To prevent a specific application from being terminated during the optimization process, add it under `[protected]` in `scarlett-plus.ini`:

```ini
[protected]
whitelist=obs64.exe|voicemeeter.exe
```

Multiple executables must be separated by the `|` (pipe) character.

> **Backward compatibility:** Existing `scarlett-plus.ini` and `scarlett-plus.state.ini` files created by earlier versions with Portuguese section/key names (such as `[protegidos]`) continue to be read automatically and are migrated to English keys on the next save.

---

## Security and Warnings

Read the following items before using the **Maximum Performance** mode.

- The application requests **Administrator** privileges to perform certain Windows management operations.
- Terminating processes may cause the loss of unsaved data.
- Some services and applications may behave unexpectedly after the optimization.
- Save all work before using the **Maximum Performance** mode.
- The restoration of settings depends on the operations the program was able to record and complete successfully.

---

## Project Status

![Status](https://img.shields.io/badge/Status-In%20Development-yellow?style=for-the-badge)
![Version](https://img.shields.io/badge/Current%20Version-0.1.4-orange?style=for-the-badge)

Scarlett Plus is still in testing and development. Bugs, failures and incompatibilities may occur. The project will continue to receive improvements, corrections and updates as issues are identified.

---

## Open Source

Scarlett Plus is fully open source. You may:

- Read the source code.
- Study how the program works.
- Propose improvements.
- Modify the code.
- Build your own version of the program.

No user data is collected.
