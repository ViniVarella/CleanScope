# CleanScope — Preflight (Stage 0 / M0)

**Date:** 2026-11-27 · **Run by:** Claude Code (Opus 5.5) in the local workspace · **Spec:** SPEC.md v1.0

Legend: `PASS` verified locally · `FAIL` verified and broken · `NOT RUN` not executed · `BLOCKED` prevented by an external dependency.

## 1. Results per item

| # | Item | Observed evidence | Status | Corrective action |
|---|---|---|---|---|
| 1 | Project root | `<CLionProjects>\CleanScope`; contains `SPEC.md` (27,720 B) and `PROMPT_CLAUDE_CODE.md` (15,134 B), both read in full | PASS | Prompt moved to `docs/PROMPT_CLAUDE_CODE.md` during the 2026-11-27 reorganization |
| 2 | CLion template | `CMakeLists.txt` (`cmake_minimum_required(VERSION 4.4)`, C++17, `add_library(CleanScope SHARED library.cpp)`), `library.cpp`/`library.h` (hello world) | PASS | `CMakeLists.txt` rewritten per SPEC §7. `library.cpp/.h` removed on 2026-11-27 at the user's request (dead code, not built) |
| 3 | Duplicates / local configs | `.idea/` (CLion), `cmake-build-debug/` (CLion cache, with the template's `CleanScope.dll`). No duplicated directories | PASS | Both ignored by Git; the CLion cache was not modified |
| 4 | Git | `git version 2.55.0.windows.3`; before: `fatal: not a git repository` (no parent repository) | PASS (fixed) | `git init` run; toplevel = CleanScope root; branch `master`, **no commits** at preflight time (awaiting authorization) |
| 5 | `.gitignore` | `git check-ignore -v` confirms `sdk/`, `build/`, `build-*/`, `cmake-build-*/`, `.idea/`, `*.asi`, `*.log` are ignored; `git ls-files` = 0 (nothing tracked) | PASS (created) | — |
| 6 | Script Hook RDR2 SDK | `sdk/` extracted without an intermediate directory: `inc/{main.h,natives.h,nativeCaller.h,types.h,enums.h}`, `lib/ScriptHookRDR2.lib`, `samples/{NativeTrainer,Pools}`, `readme.txt` (**SDK v1.0.1207.73**, 2019) | PASS | `SCRIPT_HOOK_RDR2_SDK` default = `${CMAKE_SOURCE_DIR}/sdk` (relative, no personal path) |
| 7 | Import library architecture | `dumpbin /headers sdk\lib\ScriptHookRDR2.lib` → `8664 machine (x64)`; exports match `main.h` (`scriptRegister`, `scriptUnregister`, `scriptWait`, `nativeInit/Push64/Call`, `getGameVersion`, …) | PASS | — |
| 8 | SDK license | `readme.txt`: redistribution of the archive prohibited; use only for offline scripts; do not redistribute `ScriptHookRDR2.dll`. No separate LICENSE file | PASS (recorded) | SDK kept out of Git and of the package |
| 9 | Sample lifecycle | `samples/Pools/main.cpp`: `DllMain` → `scriptRegister(hInstance, ScriptMain)` / `scriptUnregister(hInstance)`; loop `update(); WAIT(0);`. vcxproj: x64, `.asi`, `/MT` | PASS | Pattern reproduced in `src/entry.cpp` (no keyboard handler) |
| 10 | Windows x64 | Windows 11 Pro 10.0.26300; `Is64BitOperatingSystem = True` | PASS | — |
| 11 | MSVC | `vswhere`: **Visual Studio Build Tools 2026** 18.12.12412.261 at `C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools`; MSVC 14.52.37025; `cl` 19.52.37029 Hostx64/x64. (VS Community 2022 17.14 is also installed — **not** used) | PASS | `cl.exe` is not on the terminal PATH; environment obtained per process with the Build Tools 18 `vcvars64.bat`, without changing global variables |
| 12 | Windows SDK | `Windows Kits\10\Include\10.0.26100.0` | PASS | — |
| 13 | CMake / Ninja | From CLion 2026.3.0.2: CMake **4.4.2**, Ninja **1.13.2** (not on PATH) | PASS | Used via the CLion path |
| 14 | Template baseline | Release build in a separate temporary directory: `[2/2] Linking CXX shared library CleanScope.dll`; `dumpbin /headers` → `8664 machine (x64)` | PASS | — |
| 15 | CLion toolchain | `cmake-build-debug/CMakeCache.txt`: Build Tools 18 `cl.exe` Hostx64/x64, Ninja generator, Debug — **MSVC, not MinGW** | PASS | — |
| 16 | Tests without SDK (M0) | `build-tests` (`CLEANSCOPE_BUILD_PLUGIN=OFF`, Release): `63 checks, 0 failures`; `100% tests passed out of 1` | PASS | — |
| 17 | Plugin build | `build` (Release, `/W4 /WX`): `Linking CXX shared library CleanScope.asi`; also Debug in a temporary directory | PASS | — |
| 18 | Binary | `File Type: DLL`, `8664 machine (x64)`; dependencies: `ScriptHookRDR2.dll`, `VERSION.dll`, `KERNEL32.dll` (no VC++ runtime: static CRT) | PASS | — |
| 19 | Runtime installed in the game (RDR2.exe, ScriptHookRDR2.dll, loader, enRAGE) | Game path not provided | NOT RUN | `CleanScope.log` itself records `host_exe_version` and `scripthook_version` on first run |
| 20 | In-game tests (M1) | Run by the user | NOT RUN | See `docs/VALIDATION.md` |

## 2. Blockers and warnings

**Real blockers:** none for local M0/M1.

**Warnings:**

- **Old SDK (1.0.1207.73, 2019).** Several natives only appear as hashes (`_0x…`) and `CAM::IS_AIM_CAM_ACTIVE` (`0x698F456FB909E077`) does **not** exist in the header. The loader ABI (exports) is stable, but the installed runtime must match the current game version — check `scripthook_version` in the log.
- The SDK's `getGameVersion()` only knows 1207.x builds; on newer builds `-1` (`VER_UNK`) is expected. It is only logged, never used in the decision.
- `vcvars64.bat` prints "`vswhere.exe` is not recognized" (the installer folder is not on PATH); harmless, the x64 environment is set up correctly.
- `cmake_minimum_required` lowered from 4.4 to 3.24 (SPEC §7); the CMake actually used is still 4.4.2.
- The CLion `cmake-build-debug` cache held the old template; CLion reconfigures automatically when the project is opened. For Release, create a Release profile in CLion (see README).

## 3. Commands run (summary)

```bat
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
set PATH=C:\Program Files\JetBrains\CLion 2026.3.0.2\bin\cmake\win\x64\bin;C:\Program Files\JetBrains\CLion 2026.3.0.2\bin\ninja\win\x64;%PATH%

cmake -S . -B build-tests -G Ninja -DCMAKE_BUILD_TYPE=Release -DCLEANSCOPE_BUILD_PLUGIN=OFF
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure

dumpbin /headers build\CleanScope.asi
dumpbin /dependents build\CleanScope.asi
```

Extra check: byte scan of `CleanScope.asi` — hashes `0xC9CAEAEEC1256E54` (`_ENABLE_HUD_CONTEXT_THIS_FRAME`), `0x4CC5F2FC1332577F` and `0x8BC7C1F929D07BF3` are **absent**; `0x04D7F33640662FA2` (`_IS_PLAYER_IN_SCOPE`) is present. In other words, the M1 binary contains no HUD-mutating native.

## 4. M0 gate

- Test build: **PASS**.
- Plugin build (SDK and toolchain present): **PASS**.
- Game baseline: **NOT RUN** (user).
