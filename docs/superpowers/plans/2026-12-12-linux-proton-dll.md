# AwesomeEpoch Linux / Proton DLL Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Turn AwesomeEpoch into a DLL-only project that cross-compiles on Linux and loads into `Wow.exe` under Proton through a `version.dll` proxy.

**Architecture:** Keep the C++ `AwesomeWotlkLib` feature code, delete every `.exe` target and the anti-detection code, and add a small `version.dll` proxy. The proxy forwards the real `version.dll` API and loads `AwesomeWotlkLib.dll` on a worker thread. Everything builds with `clang-cl` + `lld-link` + `xwin` (MSVC ABI, needed by the prebuilt `deps/skia/skia.lib`).

**Tech Stack:** C++20, CMake ≥ 3.20, Ninja, clang-cl / lld-link / llvm-rc (LLVM), xwin (Windows SDK + MSVC CRT, x86), Detours, FreeType, msdfgen, Skia (prebuilt), Wine for smoke tests.

**Spec:** `docs/superpowers/specs/2026-12-12-linux-proton-dll-design.md`

## Global Constraints

- Target: 32-bit PE (`i686-pc-windows-msvc`), static CRT (`MultiThreaded`), the same as today.
- Build host: Linux only. The supported compiler is `clang-cl` in MSVC frontend mode; configure fails with a clear message otherwise.
- xwin root: CMake var / env `XWIN_DIR`, default `$HOME/.local/share/xwin`.
- Shipped files: `version.dll`, `AwesomeWotlkLib.dll`, `skia.dll`, `Fonts_AwesomeWotLK/`, and `Addons.zip` (`addons/AwesomeEpochManager`, `addons/Flash`).
- User launch option: `WINEDLLOVERRIDES="version=n,b" %command%`.
- Reference client for testing: `/home/me/Downloads/Torrent/ChromieCraft_3.3.5a/Wow.exe` (3.3.5.12340).
- Don't change game hooks, addresses, CVars, Lua APIs or MSDF behaviour.
- Don't add any anti-cheat / anti-detection behaviour.

## Review Focus

1. **Early load timing:** the DLL now loads before the client initialises, not 4 s after. The CVars (`MSDFMode`, `enableStancePatch`, `cameraIndirectVisibility`, …) must still exist, and the TOS/EULA auto-accept must still apply. Covered by the Task 5 smoke checks.
2. **Proxy is a real `version.dll`:** any `version.dll` export Wine or other DLLs call (not only the 3 `Wow.exe` imports) must work and must not recurse into the proxy. Covered by the Task 4 export check and the forwarding-to-system-dir rule.
3. **Missing `AwesomeWotlkLib.dll` or `skia.dll`:** the game must still start normally, with the proxy only forwarding. Covered by the Task 5 negative smoke run.
4. **Game folder paths with spaces/non-ASCII:** the proxy builds the DLL path with wide-char APIs from its own module path. Covered by Task 4 code rule, checked in the Task 5 smoke run.
5. **Override not set:** without `WINEDLLOVERRIDES`, Wine uses its builtin `version.dll` and the game runs unmodified (documented in README).

---

### Task 1: Remove Windows-only executables and launcher files

**Files:**
- Delete: `src/AwesomeEpochLauncher/`, `src/AwesomeWotlkInjector/`, `src/AwesomeWotlkPatch/`, `src/Common/`, `gameExeLocation.txt`, `CMakeSettings.json`, `.github/workflows/build-injector.yml`
- Modify: `src/CMakeLists.txt` (only `add_subdirectory( AwesomeWotlkLib )` remains; Task 4 adds `VersionProxy`)

**Interfaces:** Produces a source tree with no `.exe` targets.

- [ ] **Step 1:** Delete the paths listed above with `git rm -r`.
- [ ] **Step 2:** Verify nothing still references them:
  Run: `grep -rnE "AwesomeWotlkInjector|AwesomeEpochLauncher|AwesomeWotlkPatch|GameExeConfig|gameExeLocation" --exclude-dir=.git --exclude-dir=docs .`
  Expected: only hits in `README.md` and `.github/workflows/windows-release.yml` (both rewritten in Task 6).
- [ ] **Step 3:** Commit: `git commit -m "chore: remove Windows launcher, injector and patcher"`

### Task 2: Linux cross-build of `AwesomeWotlkLib.dll` with clang-cl + xwin

**Files:**
- Create: `cmake/toolchain-xwin-x86.cmake`
- Create: `scripts/build.sh`
- Create: `scripts/verify-build.sh`
- Move: `detours_fix.h` → `deps/Detours/detours_fix.h`
- Modify: `CMakeLists.txt` (compiler branch, flags)
- Modify: `deps/Detours/CMakeLists.txt` (forced include)
- Modify (only as needed for clang-cl errors): files under `src/AwesomeWotlkLib/`, `deps/`

**Interfaces:**
- Produces: `scripts/build.sh [Release|Debug]` → artifacts in `build/<Config>/`. `scripts/verify-build.sh <dir>` exits 0 only if all checks pass.

- [ ] **Step 1: Write `scripts/verify-build.sh <dir>` (the test).** Uses `file` and `llvm-objdump -p`. Asserts:
  - `<dir>/AwesomeWotlkLib.dll` is `PE32 … Intel i386 … (DLL)`.
  - `AwesomeWotlkLib.dll` imports `skia.dll` and does **not** import `MSVCR*.dll` / `VCRUNTIME*.dll` (static CRT).
  - `<dir>/skia.dll` exists.
  - Has a `--proxy` section that is skipped unless `<dir>/version.dll` exists (filled in by Task 4).
  Prints `PASS`/`FAIL: <reason>` and exits non-zero on failure.
- [ ] **Step 2: Run it to see it fail.** `scripts/verify-build.sh build/Release` → `FAIL: AwesomeWotlkLib.dll missing`.
- [ ] **Step 3: Write `cmake/toolchain-xwin-x86.cmake`:**
  - `CMAKE_SYSTEM_NAME Windows`, `CMAKE_SYSTEM_PROCESSOR X86`.
  - `CMAKE_C_COMPILER`/`CMAKE_CXX_COMPILER` = `clang-cl`, `CMAKE_LINKER` = `lld-link`, `CMAKE_RC_COMPILER` = `llvm-rc`, `CMAKE_MT` = `llvm-mt` if present.
  - Compile flags `--target=i686-pc-windows-msvc -fms-compatibility -fms-extensions /imsvc ${XWIN_DIR}/crt/include /imsvc ${XWIN_DIR}/sdk/include/{ucrt,um,shared}`.
  - Link dirs `/libpath:${XWIN_DIR}/crt/lib/x86 /libpath:${XWIN_DIR}/sdk/lib/{ucrt,um}/x86`.
  - Fail at configure with `Run: xwin --accept-license --arch x86 splat --output <dir>` if `${XWIN_DIR}/sdk/include/um/windows.h` is missing.
- [ ] **Step 4: Update root `CMakeLists.txt`:**
  - `cmake_minimum_required(VERSION 3.20)`.
  - Replace the compiler `if/elseif/else` with one rule: require `CMAKE_CXX_COMPILER_ID STREQUAL "Clang"` and `CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC"`, else `FATAL_ERROR "Build with cmake/toolchain-xwin-x86.cmake (clang-cl)"`.
  - Release: `/O2 /Gw /DNDEBUG`. Debug: `/Od /Z7 /DDEBUG`. No `/GL` / `/LTCG`.
  - After `project()`, set `CMAKE_CXX_FLAGS` to `/DWIN32 /D_WINDOWS /DNOWINBASEINTERLOCK /D_WIN32_WINNT=0x0601`. This is exactly what CI passed before; it drops CMake's default `/EHsc` so `Entry.cpp`'s `__try` compiles, and `AwesomeMSDF` re-adds `/EHsc` itself.
  - Drop the comment "Requires latest Windows10-SDK".
- [ ] **Step 5: Detours fix without editing vendored sources.** `git mv detours_fix.h deps/Detours/detours_fix.h`. In `deps/Detours/CMakeLists.txt`, add `/FI${CMAKE_CURRENT_SOURCE_DIR}/detours_fix.h` to `modules.cpp` only (`set_source_files_properties(... COMPILE_OPTIONS ...)`).
- [ ] **Step 6: Write `scripts/build.sh [Config]`:** `cmake -S . -B build/cmake-<Config> -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-xwin-x86.cmake -DCMAKE_BUILD_TYPE=<Config>`, then `cmake --build … --parallel`, then `scripts/verify-build.sh build/<Config>`. Default Config = Release. `set -euo pipefail`.
- [ ] **Step 7: Build and fix clang-cl errors.** Run `scripts/build.sh`. Fix errors with the smallest source change. Typical fixes are header case, missing `#include`, and MSVC-only pragmas/intrinsics; prefer `#ifdef __clang__` guards to rewrites. Don't touch game addresses or hook logic. Note each fix in the commit message.
- [ ] **Step 8: Run the test.** `scripts/verify-build.sh build/Release` → `PASS`.
- [ ] **Step 9:** Commit: `git commit -m "build: cross-compile AwesomeWotlkLib on Linux with clang-cl + xwin"`

### Task 3: Remove anti-detection code

**Files:**
- Delete: `src/AwesomeWotlkLib/AntiDetection.{h,cpp}`, `src/AwesomeWotlkLib/AdvancedEvasion.{h,cpp}`
- Modify: `src/AwesomeWotlkLib/CMakeLists.txt` (drop those sources)
- Modify: `src/AwesomeWotlkLib/Entry.cpp`

**Interfaces:** Entry keeps `DllMain`, `AttachThread`, `OnAttach`, `OnRealAttach`, `lua_openawesomewotlk` and the `MSDFMode` CVar handler with unchanged behaviour.

- [ ] **Step 1:** In `Entry.cpp`, delete:
  - the module-hiding hooks and their originals (`Hooked/OriginalGetModuleHandle{A,W}`, `GetModuleFileName{A,W}`, `Module32{First,Next}W`, `K32EnumProcessModules`, `K32GetModuleInformation`) and `OUR_DLL_NAME*`;
  - `ObfuscatePEHeader`, `InstallAntiCheatEvasion`, `IsEnvironmentSafe`;
  - `HookedCreateToolhelp32Snapshot`, `InstallAdvancedEvasion`, `g_ourThreadIds` (and its `push_back` calls);
  - `DelayedInitThread` / `DelayedInitialization` if they only serve the above;
  - the `AntiDetection.h` / `AdvancedEvasion.h` includes and any calls to the deleted functions.
  Keep `g_ourModule` only if something still uses it.
- [ ] **Step 2:** Confirm nothing is left:
  Run: `grep -rnE "AntiDetection|AdvancedEvasion|Hooked(GetModule|Module32|K32|CreateToolhelp)|ObfuscatePEHeader|IsEnvironmentSafe" src`
  Expected: no output.
- [ ] **Step 3:** `scripts/build.sh` → `PASS`.
- [ ] **Step 4:** Commit: `git commit -m "refactor: drop anti-detection code from AwesomeWotlkLib"`

### Task 4: `version.dll` proxy

**Files:**
- Create: `src/VersionProxy/CMakeLists.txt`, `src/VersionProxy/VersionProxy.cpp`, `src/VersionProxy/version.def`
- Modify: `src/CMakeLists.txt` (`add_subdirectory( VersionProxy )`)
- Modify: `scripts/verify-build.sh` (fill in the proxy checks)

**Interfaces:**
- Produces: `build/<Config>/version.dll`, which exports exactly these 17 names (undecorated): `GetFileVersionInfoA`, `GetFileVersionInfoByHandle`, `GetFileVersionInfoExA`, `GetFileVersionInfoExW`, `GetFileVersionInfoSizeA`, `GetFileVersionInfoSizeExA`, `GetFileVersionInfoSizeExW`, `GetFileVersionInfoSizeW`, `GetFileVersionInfoW`, `VerFindFileA`, `VerFindFileW`, `VerInstallFileA`, `VerInstallFileW`, `VerLanguageNameA`, `VerLanguageNameW`, `VerQueryValueA`, `VerQueryValueW`.

- [ ] **Step 1: Extend `verify-build.sh` (test).** When `version.dll` is present, assert it is PE32 i386 DLL, exports all 17 names above, imports nothing from `version.dll` / `AwesomeWotlkLib.dll` (no static link to either), and doesn't import `skia.dll`.
- [ ] **Step 2: Run to fail.** Create an empty `build/Release/version.dll` placeholder (`touch`), run `scripts/verify-build.sh build/Release` → `FAIL: version.dll …`, then delete the placeholder.
- [ ] **Step 3: Implement `VersionProxy.cpp`:**
  - `static FARPROC RealProc(const char* name)`: on first use, loads the real DLL once from `GetSystemDirectoryW()` + `L"\\version.dll"` (`LoadLibraryW`, guarded with `InitOnceExecuteOnce`), then `GetProcAddress`. Never load by bare name, because that would recurse into the proxy.
  - One `extern "C"` stub per export, named `Proxy_<Name>`, with the exact `WINAPI` signature from `<winver.h>`. Each one casts `RealProc("<Name>")` and tail-calls it. If the real function can't be resolved, return the documented failure value (`0`/`FALSE`) and `SetLastError(ERROR_PROC_NOT_FOUND)`.
  - `version.def`: `LIBRARY version` and `EXPORTS <Name>=Proxy_<Name>` for all 17.
  - `DllMain(DLL_PROCESS_ATTACH)`: `DisableThreadLibraryCalls`, then `CreateThread` a loader and close the handle. Do no loading inside `DllMain`.
  - Loader thread: build the path `<directory of this module (GetModuleFileNameW on our HMODULE)>\AwesomeWotlkLib.dll` (wide chars, `MAX_PATH`-safe via `std::wstring` growth loop) and `LoadLibraryW` it. On failure, `OutputDebugStringW(L"[AwesomeEpoch] failed to load AwesomeWotlkLib.dll, error N")` and return; the game keeps running.
- [ ] **Step 4: `src/VersionProxy/CMakeLists.txt`:** `add_library(VersionProxy SHARED VersionProxy.cpp version.def)` with `OUTPUT_NAME version`. Link nothing beyond the default kernel32.
- [ ] **Step 5:** `scripts/build.sh` → `PASS`.
- [ ] **Step 6:** Commit: `git commit -m "feat: add version.dll proxy that loads AwesomeWotlkLib.dll"`

### Task 5: Wine smoke test against the reference client

**Files:**
- Create: `scripts/smoke-wine.sh <game_dir>`

**Interfaces:** Consumes the `build/Release/` artifacts from Tasks 2–4.

- [ ] **Step 1: Write `scripts/smoke-wine.sh <game_dir> [--without-lib]`:**
  - Copies `version.dll`, `AwesomeWotlkLib.dll` and `skia.dll` into `<game_dir>`. With `--without-lib`, it copies only `version.dll` and removes the other two.
  - Uses a throwaway prefix `WINEPREFIX=build/smoke-prefix`.
  - Runs `WINEDEBUG=+loaddll WINEDLLOVERRIDES="version=n,b" timeout 60 wine Wow.exe` from `<game_dir>`, with stderr saved to `build/smoke-wine.log`.
  - Checks: the log has a `loaddll` line for `version.dll` marked `native`. Normal mode also needs a line for `AwesomeWotlkLib.dll` and `skia.dll`, and `<game_dir>/evasion_log.txt` must contain `OnAttach: Detour transaction committed (status=0)`. `--without-lib` checks that `Wow.exe` is still running at the timeout (exit code 124 from `timeout`).
  - Prints `SMOKE PASS` / `SMOKE FAIL: <reason>`.
- [ ] **Step 2: Run normal mode:** `scripts/smoke-wine.sh /home/me/Downloads/Torrent/ChromieCraft_3.3.5a` → `SMOKE PASS`. Ask the user to look at the login screen during the run. It should have no TOS/EULA prompt, and `/console MSDFMode` (after login, if they can) should be recognised.
- [ ] **Step 3: Run negative mode:** `scripts/smoke-wine.sh … --without-lib` → `SMOKE PASS`. Then re-copy all three DLLs (or remove them, whichever the user prefers).
- [ ] **Step 4:** Commit: `git commit -m "test: add Wine smoke test for the version.dll loader"`

### Task 6: Packaging, CI and README

**Files:**
- Create: `scripts/package.sh`
- Delete: `.github/workflows/windows-release.yml`; Create: `.github/workflows/release.yml`
- Modify: `README.md`, `.gitignore` (add `dist/`)

**Interfaces:** Consumes `scripts/build.sh`. Produces `dist/AwesomeEpoch.zip` (`version.dll`, `AwesomeWotlkLib.dll`, `skia.dll`, `Fonts_AwesomeWotLK/README.txt` with the existing text) and `dist/Addons.zip`.

- [ ] **Step 1: Write `scripts/package.sh`:** runs `scripts/build.sh Release`, stages and zips the files as above, then lists both zips' contents.
- [ ] **Step 2: Run it.** `scripts/package.sh` → both zips exist and their listings match the file sets above.
- [ ] **Step 3: `release.yml`:** `ubuntu-latest`, triggered on tag push + `workflow_dispatch`. It installs `clang lld llvm cmake ninja-build zip` via apt and fetches the `xwin` release binary (cached `~/.local/share/xwin` keyed on the xwin version). It runs `xwin --accept-license --arch x86 splat --output ~/.local/share/xwin` and then `scripts/package.sh`, uploads `dist/*.zip`, and on tags creates the GitHub release (`softprops/action-gh-release@v2`).
- [ ] **Step 4: README:** replace Installation/Usage/Troubleshooting/Notes with:
  - Linux/Proton install: drop the 3 DLLs next to `Wow.exe`, install addons, and set `WINEDLLOVERRIDES="version=n,b" %command%` (Steam). Also cover the equivalent env var in Lutris / Heroic / Bottles / plain `wine`.
  - Build-from-source (`pacman -S cmake ninja clang lld llvm`, `cargo install xwin`, the splat command, `scripts/build.sh`).
  - Troubleshooting: run with `WINEDEBUG=+loaddll` to see whether `version.dll` loaded as native; logging is enabled by default beside `Wow.exe` and can be disabled with `AWESOME_VERBOSE=0`.
  Remove every mention of `.exe` tools, `gameExeLocation.txt`, administrator rights, and "safer from bans". Keep Features (minus "Custom Game Path" and "Manual Injection Option") and Credits.
- [ ] **Step 5:** `grep -rnE "\.exe tools|AwesomeEpoch\.exe|Injector|gameExeLocation|Administrator" README.md` → no output.
- [ ] **Step 6:** Commit: `git commit -m "docs,ci: Linux build, packaging and Proton install instructions"`
