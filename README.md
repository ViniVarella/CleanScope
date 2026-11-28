# CleanScope

ASI mod for Red Dead Redemption 2 (PC, story mode) whose goal is to hide **only** the redundant center dot of the HUD while the player looks through a weapon scope, keeping the scope crosshair and everything else intact. The full specification (source of truth) is in [SPEC.md](SPEC.md).

> **Current status: M1 — diagnostic build.** The plugin only observes the game and writes `CleanScope.log`. It does **not** change the HUD, controls, camera or weapons. Hiding will only be developed after scope detection has been validated in game.

## Requirements

- Windows x64; RDR2 PC with Script Hook RDR2 and an ASI loader already installed (not provided here).
- To build: Visual Studio Build Tools (MSVC x64) + Windows SDK, CMake ≥ 3.24, Ninja (the ones bundled with CLion work).
- Official Script Hook RDR2 SDK (https://www.dev-c.com/rdr2/scripthookrdr2/) extracted into `sdk/` (containing `inc/` and `lib/ScriptHookRDR2.lib`) or elsewhere, pointed to by `SCRIPT_HOOK_RDR2_SDK`. The SDK must not be redistributed and is listed in `.gitignore`.

## CMake options

| Option | Default | Purpose |
|---|---|---|
| `SCRIPT_HOOK_RDR2_SDK` | `<project>/sdk` | SDK root |
| `CLEANSCOPE_BUILD_PLUGIN` | ON on Windows | Builds `CleanScope.asi` |
| `CLEANSCOPE_BUILD_TESTS` | ON | Policy tests (no SDK/game) |
| `CLEANSCOPE_DIAGNOSTICS` | ON | Diagnostic log (prototypes only) |
| `CLEANSCOPE_ENABLE_EXPERIMENTAL_HUD` | OFF | Blocked until the M1 gate (configuration fails if ON) |

## Build

### CLion

Settings > Build, Execution, Deployment > Toolchains: **Visual Studio** (Build Tools 2026), architecture **amd64**. Under CMake, create a **Release** profile (Ninja generator). If the SDK is not in `sdk/`, add `-DSCRIPT_HOOK_RDR2_SDK=<path>` to the CMake options. Check in the CMake output that the compiler is `MSVC` (not MinGW). Targets: `CleanScope` (plugin) and `scope_policy_tests`.

### Command line (x64 Developer PowerShell / Command Prompt)

```bat
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Tests only, without the SDK:

```bat
cmake -S . -B build-tests -G Ninja -DCMAKE_BUILD_TYPE=Release -DCLEANSCOPE_BUILD_PLUGIN=OFF
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

Check the binary: `dumpbin /headers build\CleanScope.asi` (expected `8664 machine (x64)`, `DLL`) and `dumpbin /dependents build\CleanScope.asi` (expected only `ScriptHookRDR2.dll`, `VERSION.dll`, `KERNEL32.dll`; the VC++ runtime is linked statically, so no redistributable is needed).

## Installation (manual)

1. Close the game. Disable the old `WeaponScope.asi` (Scope and Reticle Upgrades) and, if present, its LML reticle add-on. Do not remove other mods or the loader.
2. Copy **only** `CleanScope.asi` into the folder that contains `RDR2.exe`.
3. Launch story mode only. `CleanScope.log` is created next to the `.asi` and overwritten every session (max. 2 MiB).

## Rollback

Close the game, delete `CleanScope.asi` and `CleanScope.log`, start again. The mod changes no save, setting or game file.

## Layout

```
src/scope_policy.*   pure decision (no SDK), tri-state values with "unknown"
src/signal_rules.*   pure rules deriving the scope/wheel/optic guards from raw signals (M1 evidence)
src/game_bridge.*    the only code that calls natives (SnapshotReader; read-only in M1)
src/diagnostics.*    StateChangeLogger (change-driven log, LineRateLimiter) and PerfReporter
src/entry.cpp        DllMain/ScriptMain following the SDK samples
tests/               CTest suite for the policy and diagnostics
docs/                PREFLIGHT, NATIVE_EVIDENCE, VALIDATION, PROMPT_CLAUDE_CODE (session prompt)
docs/evidence/       raw in-game logs referenced by VALIDATION
.clang-tidy          quality profile (picked up by CLion automatically)
```

Static analysis: CLion applies the repository `.clang-tidy`. From the command line: `clang-tidy -p <build dir configured with CMAKE_EXPORT_COMPILE_COMMANDS=ON> src/*.cpp tests/*.cpp`.

## Known limitations

- No visual effect yet (M1). Requirements FR-02/FR-05 are pending.
- Scope, weapon-wheel and binoculars/camera guards are derived from the first in-game run (see `docs/VALIDATION.md`); Dead Eye inside the scope, keyboard/mouse and cutscenes are still being validated. The policy blocks any mutation while a signal is unknown.
- Story mode only. Do not use in Red Dead Online/RedM.

## License

Original code is released under the MIT license — see [LICENSE](LICENSE). The Script Hook RDR2 SDK and runtime belong to their authors, have their own license (redistribution prohibited) and are **not** part of this repository: download the SDK from the official site and extract it into `sdk/`.
