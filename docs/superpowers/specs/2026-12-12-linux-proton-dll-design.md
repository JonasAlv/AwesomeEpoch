# AwesomeEpoch Linux / Proton DLL Port Design

**Date:** 2026-12-12
**Status:** Approved 2026-12-12

## Intent & Why
AwesomeEpoch currently ships Windows `.exe` tools (`AwesomeEpoch.exe`, `AwesomeWotlkInjector.exe`, `AwesomeWotlkPatch.exe`) built with MSVC on Windows to launch `Wow.exe` and inject `AwesomeWotlkLib.dll`. On Linux, `Wow.exe` (3.3.5a) runs under Proton/Wine, where separate `.exe` injectors either fail across separate `wineserver` prefixes or require awkward prefix-bridging scripts.

This change turns AwesomeEpoch into a **pure DLL project** built for Linux/Proton:
- All Windows-only `.exe` launcher, injector, and patcher code is removed.
- `AwesomeWotlkLib.dll` is loaded automatically alongside `Wow.exe` under **any** Proton version via a lightweight `version.dll` proxy and `WINEDLLOVERRIDES="version=n,b"`.
- The DLL can be cross-compiled directly on Linux (e.g. CachyOS) using `clang-cl` + `lld-link` + `xwin` against the existing MSVC-ABI `deps/skia/skia.lib`.

## Goals, Non-Goals, and Anti-Goals
- **Goals:**
  - Remove `AwesomeEpochLauncher`, `AwesomeWotlkInjector`, `AwesomeWotlkPatch`, `src/Common`, `gameExeLocation.txt`, and `CMakeSettings.json`.
  - Add a `version.dll` proxy DLL target (`src/VersionProxy`) that forwards all standard `version.dll` exports to Wine's `System32\version.dll` and loads `AwesomeWotlkLib.dll` on a worker thread.
  - Add a Linux cross-compilation CMake toolchain (`cmake/toolchain-xwin-x86.cmake`) using `clang-cl`, `lld-link`, `llvm-rc`, and `xwin` (`i686-pc-windows-msvc`).
  - Update `CMakeLists.txt`, `README.md`, and `.github/workflows/` to build and package the DLL-only release (`version.dll`, `AwesomeWotlkLib.dll`, `skia.dll`, `Fonts_AwesomeWotLK`, and `addons/`).
  - Remove the anti-detection code from `AwesomeWotlkLib` (`AntiDetection.*`, `AdvancedEvasion.*`, and the module-hiding / thread-hiding / environment-check hooks in `Entry.cpp`). It is not one of the advertised features and is out of scope for this port.
- **Non-Goals:**
  - Supporting Windows `.exe` injection or `Wow.exe` binary patching.
  - Any anti-cheat / anti-detection behaviour.
  - Rewriting `AwesomeWotlkLib` (~15,240 lines of C++ + MSDF/Skia/Detours) in Rust or .NET.
  - Modifying WoW 3.3.5a game hooks, Lua APIs, CVars, or MSDF behavior.
- **Anti-Goals:**
  - Using `d3d9.dll` as the proxy DLL (conflicts with DXVK in Proton).
  - Calling `LoadLibraryW` directly inside `DllMain` (violates the Windows/Wine loader lock).
  - Breaking `AwesomeWotlkLib.dll`'s module name or `skia.dll` loading.

## Approaches Considered
1. **Native Linux `ptrace` or Proton-bridging injector binary:** Would require scanning `/proc` for `Wow.exe`, dealing with `yama.ptrace_scope` or matching `WINEPREFIX`/`wineserver`, and keeping `AwesomeWotlkInjector.exe` around. Rejected in favor of loading directly with `Wow.exe`.
2. **Rewrite `AwesomeWotlkLib` in Rust or .NET 10 NativeAOT:** Technically possible to emit a 32-bit Windows DLL, but requires rewriting ~15,240 lines of low-level `Wow.exe` struct/vtable/`__thiscall` hooks in `unsafe` code and wrapping MSVC-ABI `skia.lib`, `Detours`, `FreeType`, and `msdfgen`. High risk, no runtime benefit.
3. **Keep C++ `AwesomeWotlkLib`, strip `.exe` targets, add `version.dll` proxy + `clang-cl`/`xwin` Linux build (Chosen):** Preserves all existing WoW 3.3.5a functionality, loads cleanly on any Proton via `WINEDLLOVERRIDES="version=n,b"`, and cross-compiles natively on Linux.

## Architecture & Design

### 1. Repository Cleanup
Remove Windows-only executables and launcher config:
- `src/AwesomeEpochLauncher/`
- `src/AwesomeWotlkInjector/`
- `src/AwesomeWotlkPatch/`
- `src/Common/` (`GameExeConfig.h` and its tests)
- `gameExeLocation.txt`, `CMakeSettings.json`
- Update `src/CMakeLists.txt` to build only `AwesomeWotlkLib` and `VersionProxy`.

### 2. `version.dll` Proxy (`src/VersionProxy`)
- Verified: the reference client `/home/me/Downloads/Torrent/ChromieCraft_3.3.5a/Wow.exe` (3.3.5.12340, sha256 `aa63a575…8cb8`) statically imports `VERSION.dll` (`GetFileVersionInfoA`, `GetFileVersionInfoSizeA`, `VerQueryValueA`), so the proxy is loaded at process start.
- Builds a 32-bit `version.dll` (`OUTPUT_NAME "version"`).
- On `DLL_PROCESS_ATTACH`:
  - Calls `DisableThreadLibraryCalls(hModule)`.
  - Spawns a worker thread (`CreateThread`) that calls `LoadLibraryW(L"AwesomeWotlkLib.dll")` outside the loader lock.
- Forwards all standard `version.dll` exports (`GetFileVersionInfoA/W`, `GetFileVersionInfoExA/W`, `GetFileVersionInfoSizeA/W`, `GetFileVersionInfoSizeExA/W`, `GetFileVersionInfoByHandle`, `VerFindFileA/W`, `VerInstallFileA/W`, `VerLanguageNameA/W`, `VerQueryValueA/W`) to the real system DLL loaded from `GetSystemDirectoryW() + L"\\version.dll"`.
- **User deployment on Proton:** Place `version.dll`, `AwesomeWotlkLib.dll`, and `skia.dll` in the `Wow.exe` folder, install `addons/`, and set launch options to:
  ```
  WINEDLLOVERRIDES="version=n,b" %command%
  ```

### 3. Linux Cross-Compilation (`clang-cl` + `xwin`)
- Add `cmake/toolchain-xwin-x86.cmake`:
  - Sets `CMAKE_SYSTEM_NAME Windows`, `CMAKE_SYSTEM_PROCESSOR x86`.
  - Uses `clang-cl` (`--target=i686-pc-windows-msvc`), `lld-link`, `llvm-rc`.
  - Reads `XWIN_DIR` (CMake cache var or env var, defaulting to `$ENV{HOME}/.local/share/xwin`) and adds `${XWIN_DIR}/crt/include`, `${XWIN_DIR}/sdk/include/{ucrt,um,shared}` and corresponding `x86` lib paths.
- Update root `CMakeLists.txt`:
  - Support `Clang` (`clang-cl` / `MSVC` simulate) without MSVC-only `/GL` and `/LTCG` flags when linking with `lld-link`.
  - Define `NOWINBASEINTERLOCK` and `_WIN32_WINNT=0x0601` directly in `CMakeLists.txt` (or `Detours/CMakeLists.txt`) so `Detours` builds cleanly without CI-only file patching.

### 4. CI & Documentation
- Update `.github/workflows/` to build only `AwesomeWotlkLib` and `VersionProxy` (packaging `version.dll`, `AwesomeWotlkLib.dll`, `skia.dll`, `Fonts_AwesomeWotLK`, and `Addons.zip`).
- Update `README.md` with Linux/Proton installation (`WINEDLLOVERRIDES="version=n,b" %command%` for Steam, Lutris, Heroic, and standalone Proton/Wine) and Linux build instructions (`cmake` + `ninja` + `clang-cl` + `xwin`).

### 5. What's Left to the Builder
- Exact `.def` / export-stub implementation for `VersionProxy` and any minor `clang-cl` warning/header compatibility fixes in `deps/` or `src/AwesomeWotlkLib/`.
- Verifying the built `version.dll` and `AwesomeWotlkLib.dll` PE32 architecture, exports, and Wine load behavior.
