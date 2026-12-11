# RobRun ESP C++ — supplied offsets for RobRun 1.1.0.5

Native Windows C++20 external overlay, built as x64 with MSVC. It reads the target process using `ReadProcessMemory`, projects the supplied world coordinates with the supplied 4x4 matrix, and draws boxes, names, health bars, and distance labels in a click-through Win32 overlay.

## Project layout

```text
RobRunESP_CPP_v1105/
├── .github/workflows/build.yml
├── include/
│   ├── config.hpp
│   ├── game_reader.hpp
│   └── overlay.hpp
├── src/
│   ├── game_reader.cpp
│   ├── main.cpp
│   └── overlay.cpp
└── CMakeLists.txt
```

## Configuration

All target-specific values are centralized in `include/config.hpp`.

The values were transcribed from the user-supplied source for RobRun 1.1.0.5:
- module-relative player-list, player-count, and camera-matrix offsets
- player field offsets
- entry stride `0x54`
- 32-bit target pointers, matching the source's `pymem.read_int()` calls

The supplied source treats each player-list entry as a 32-bit pointer at `list + i * 0x54`. That unusual layout is preserved as written, not independently confirmed. The offsets and structure layout have not been validated against a live 1.1.0.5 process. If the game uses a different pointer width or list layout, update the named configuration only after measuring the target build.

The source computes distance as `sqrt(x*x + y*y + z*z)` (distance from world origin); this implementation preserves that calculation.

## Local build (Windows 10 x64)

Requirements:
- Visual Studio 2022 Build Tools with **Desktop development with C++**
- CMake 3.25 or newer
- Windows 10 x64

From a Developer PowerShell:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --parallel
```

Executable:

```text
build\Release\RobRunESP.exe
```

Start RobRun first, then run `RobRunESP.exe`. The program locates a top-level window titled exactly `RobRun` and a module named `RobRun.exe`.

## GitHub Actions build

1. Create a GitHub repository and upload the contents of this folder.
2. Open **Actions**.
3. Run **Build RobRun ESP (Windows x64)**, or push a commit.
4. Open the completed workflow run.
5. Download artifact **RobRunESP-Windows10-x64**.

The workflow compiles the project on `windows-2022` using the Visual Studio toolchain and uploads the Release executable.

## Hotkeys

- F1 — toggle boxes
- F2 — toggle names
- F3 — toggle health bars
- F4 — toggle distance
- F5 — toggle humans-only filter
- Q — exit

## Verification status

This environment does not provide the Windows/MSVC toolchain or the RobRun 1.1.0.5 process. The source and workflow are prepared, but an MSVC build and live target test must be confirmed by the GitHub Actions run and on the target machine. A successful CI compile does not prove that the supplied offsets match the live game build.
