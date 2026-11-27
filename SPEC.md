# CleanScope — Technical specification

**Spec version:** 1.0 | **Date:** 2026-11-27 | **Status:** proposal; implementation and in-game validation pending

> English translation of the original Portuguese (pt-BR) v1.0 specification. Requirements, IDs and references are unchanged.

## 1. Goal

Build a native, minimal and standalone mod for Red Dead Redemption 2 (PC, Windows, story mode) that removes exclusively the additional center dot of the HUD while the player is actually looking through a weapon scope. The scope's original crosshair must remain intact. Outside the scope, the game must behave exactly as before.

The problem to solve is visual, not ballistic. Do not change accuracy, spread, recoil, damage, aim assist, controls, animations, weapons or camera.

### 1.1 Context and known regression

The user tested Scope and Reticle Upgrades, with `DisableReticleInScope=1` and `EnableScopeToggle=0`, and observed other aiming dots disappearing and intermittent failures when selecting weapons through the wheel. Similar reports exist on the mod's page [R1]. The exact technical cause is unknown. CleanScope will be an independent implementation; do not reuse, decompile or redistribute the previous mod's binary, code or assets.

The user already has Script Hook RDR2, an ASI loader and enRAGE working. The chosen environment is CLion + MSVC x64 + CMake, assisted by Claude Code (or Codex).

## 2. Functional contract

| ID | Mandatory requirement |
|---|---|
| FR-01 | Detect actual use of a weapon scope, not merely a weapon equipped, zoom, first person or the aim button being pressed. |
| FR-02 | While looking through the scope, hide the redundant center dot, keeping the crosshair, mask, zoom and all other original information. |
| FR-03 | When leaving the scope, stop intervening on the first eligible frame; preserve the conventional reticle, its size, color, animation, sway and original behavior. |
| FR-04 | Preserve the weapon wheel, item wheel, inventory, weapon switching and drawing, minimap, ammo, prompts, notifications, subtitles and menus. |
| FR-05 | Preserve Dead Eye, including original marks, indicators and feedback. Outside the scope, no change. Inside the scope, remove only the redundant dot if it can be isolated without losing other elements. |
| FR-06 | Do not act with binoculars, photo camera, iron sights, bow or any other state without a weapon scope. |
| FR-07 | During loading, pause, cutscene, death, weapon switch, open wheel, loss of control or any unidentified state, do not intervene; never force the visibility of elements the game has hidden. |
| FR-08 | Work automatically, with keyboard/mouse and controller, without requiring shortcuts, a menu or user configuration in the stable release. |
| FR-09 | Respect the game's display preferences, including when the original reticle is disabled. |
| FR-10 | Support story mode only; do not run in Red Dead Online, RedM or other multiplayer environments. Do not start any action if the session is not positively recognized as suitable. |

**Excluded scope:** toggling the physical installation of scopes; creating a custom crosshair; redesigning the HUD; key configuration; changing saves; modifying global settings; replacing game files; installing another Script Hook, LML or loader; additional combat features.

**Dead Eye:** if a hiding mechanism removes marks or other elements, reject it for that state. A prototype may keep the entire original HUD during Dead Eye with a scope (safe fallback), but this must be documented as FR-05/FR-02 requirement still unresolved, not as a complete release.

## 3. Platform and dependencies

- Windows x64, RDR2 PC story mode, the version actually installed by the user (record the executable version, distribution and runtime before testing; do not assume the latest build).
- C++17, MSVC x64 from Visual Studio Build Tools 2026, Windows 11 SDK, CMake, CLion. Ninja bundled with CLion or available in the environment.
- Official Script Hook RDR2 SDK [R2], import library and headers provided by the user. Confirm the SDK's actual layout and symbols before configuring the build.
- Script Hook runtime and ASI loader already present in the game; do not swap versions automatically. If the installed runtime is a fork, confirm ABI and SDK compatibility.
- No additional runtime dependencies: no LML, .NET, vcpkg, graphics libraries, overlays, custom injectors or network access.
- Original code under MIT (project decision; confirm before publishing). Third-party SDKs, binaries and assets remain under their own licenses; do not include them in the repository or package without permission.

## 4. Technical evidence and investigation strategy

### 4.1 Natives for diagnosis (reference, not a proven contract)

The RDR3/RDR2 community databases are discovery sources, not official behavior documentation. Verify names, hashes, types and argument counts in the local SDK and in two independent references whenever possible. Do not import whole headers from random projects, do not use GTA V hashes, do not invent wrappers.

| Native / RDR2 hash | Catalogued signature | Role |
|---|---|---|
| `PLAYER::_IS_PLAYER_IN_SCOPE` / `0x04D7F33640662FA2` | `BOOL(Player player)` | Primary candidate signal. Verify in every state, including binoculars and transitions. |
| `CAM::IS_AIM_CAM_ACTIVE` / `0x698F456FB909E077` | `BOOL()` | Auxiliary signal; not sufficient on its own. |
| `CAM::IS_FIRST_PERSON_AIM_CAM_ACTIVE` / `0xF63134C54B6EC212` | `BOOL()` | Auxiliary diagnosis; do not confuse normal first person with a scope. |
| `CAM::GET_FIRST_PERSON_AIM_CAM_ZOOM_FACTOR` / `0xB4132CA1B0EE1365` | `float()` (confirm SDK/database) | Optional telemetry; do not use an arbitrary threshold to define a scope. |
| `CAM::GET_FINAL_RENDERED_CAM_FOV` / `0x04AF77971E508F6A` | `float()` | Optional telemetry; useful to investigate transitions, not sufficient on its own. |
| `PLAYER::_IS_SPECIAL_ABILITY_ACTIVE` / `0xB16223CB7DA965F0` | `BOOL(Player player)` | Candidate to identify Dead Eye; validate and distinguish from Eagle Eye. |

References [R3–R6]. Also identify read functions for session, valid player/ped, gameplay/cutscene/pause, current weapon and weapon wheel. Do not assume that the wheel input alone means the wheel is open; remappable keyboard/controller input, other wheels and transitions must be handled. Use a reliable UI-state signal, or a set of signals validated in game. Query camera functions only in valid states and with verified signatures. Do not use generic `Any` types or unknown parameters by random trial.

### 4.2 Selective hiding — lowest-risk hypothesis

First investigate whether there is a dedicated, proven native to hide only the HUD dot. If there is none, evaluate **a temporary HUD context**:

- `HUD::_ENABLE_HUD_CONTEXT_THIS_FRAME(Hash component)` — `0xC9CAEAEEC1256E54` [R6]. The name suggests a one-frame duration; prove the duration and effects in game.
- Community documentation [R7] lists `HUD_CTX_MINIGAME_SHOOTING` and `HUD_CTX_FIREFIGHT_CUTSCENE` with the `RETICLE` slot hidden, with no other slots listed as modified. They are experimental candidates, not guarantees of hiding the dot or of having no internal side effects. Prioritize the first; test one at a time, in an experimental build, with a one-frame duration and only in a confirmed scope context. Verify the hash of the context name (JOAAT per the documented RDR2 convention); do not guess constants.
- `HUD::_ENABLE_HUD_CONTEXT` (`0x4CC5F2FC1332577F`, formerly `_HIDE_HUD_COMPONENT`) and `_DISABLE_HUD_CONTEXT` (`0x8BC7C1F929D07BF3`, formerly `_DISPLAY_HUD_COMPONENT`) are context APIs, not generic hide/show commands for an element by ID. Do not use them for the main solution; they may interfere with persistent or shared states.
- The context may hide the scope crosshair, aiming feedback or other information. In that case, reject the strategy. The slot listing does not prove that the crosshair and the dot are independent.

**Forbidden in the initial implementation:** `HIDE_HUD_AND_RADAR_THIS_FRAME`, global HUD/reticle disabling, forcing the HUD visible every frame, blocking controls, switching the camera, replacing the vanilla reticle with an overlay, changing `system.xml` or player options, manipulating fixed addresses/offsets, memory patches, rendering hooks, sweeping hashes or calling unknown natives. Do not use the old mod as a dependency.

If no isolated native/context satisfies the requirements, record `BLOCKED` with evidence and keep the plugin in diagnostic mode. A possible future research path is the `hud_reticle.gfx` HUD layer and its rendering properties [R8]; this does not prove that a scope signal exists in that layer. It would require an architecture/license review, compatibility checks and user approval before introducing LML, modified files or hooks. Do not improvise a fallback that hides the whole HUD.

## 5. Minimal architecture

Separate the minimum needed to test the rules without the game, keeping the native integration in a single adapter.

```text
CleanScope/
  SPEC.md                    # source of truth
  README.md                  # setup, build, usage, rollback and limitations
  CMakeLists.txt
  CMakePresets.json          # optional; must not contain personal paths
  .gitignore
  src/
    entry.cpp                # DllMain and ScriptMain per the SDK
    scope_policy.h           # state and pure decision function
    scope_policy.cpp
    game_bridge.h            # snapshot, minimal observation/effect interface
    game_bridge.cpp          # natives and validated backend
    diagnostics.h/.cpp       # optional; diagnostics only in test builds
  tests/
    scope_policy_tests.cpp   # CTest, no SDK or game
  docs/
    NATIVE_EVIDENCE.md       # references and observations for each native/context
    VALIDATION.md            # test script and real results per build
  sdk/                      # provided locally; ignored by Git
  build/                    # ignored by Git
```

Illustrative layout; it does not require creating empty files or unnecessary layers. `game_bridge` wraps the game calls; `scope_policy` does not include SDK headers. Simple types, standard C++, no per-frame allocation, no complex singletons, frameworks or general-purpose DI.

### 5.1 Integration and lifecycle

1. Reproduce the registration/unregistration pattern of the installed SDK's official sample (`scriptRegister`, `scriptUnregister`, `ScriptMain`, `WAIT(0)` or a verified equivalent) [R2, R9]. Follow the loader's restrictions; do not do I/O, create gameplay threads, initialize COM or call natives in `DllMain`.
2. Run natives only in the script context provided by the runtime; one cooperative iteration per frame. Never a busy wait loop or a blocking sleep on the game thread.
3. Collect a snapshot every frame (check context/validity before querying player and weapon). Unknown fields must not be interpreted as valid.
4. Compute the decision with a pure function; apply only the transient, isolated intervention when the decision allows it and the backend has been validated.
5. In every other case, do not call any visually mutating native. If the effect really expires per frame, restoration is automatic, without forcing the HUD visible or overriding other mods. Reject any backend that leaves persistent effects without a safe restoration.
6. Handle known errors conservatively: log a single occurrence, disable the effect for the session and do not retry the invalid call every frame. Do not assume `try/catch` intercepts a native access violation; do not swallow process failures nor promise absolute protection against crashes.

### 5.2 Decision policy (pseudocode)

```text
repeat on script tick:
    state = read_guarded_snapshot()
    if diagnostic_only:
        log_observed_changes(state)
    else if effect_backend_verified AND state_is_known AND
            story_gameplay AND valid_player AND valid_weapon_scope_view AND
            NOT blocked_ui_or_transition AND dead_eye_visuals_are_safe:
        hide_only_redundant_reticle_for_this_frame()
    else:
        no_visual_mutation()
    WAIT(0)
```

`valid_weapon_scope_view` must be derived from collected evidence. Prefer `_IS_PLAYER_IN_SCOPE` with the necessary guards; do not add zoom/camera/weapon conditions that exclude valid scopes without justification. `dead_eye_visuals_are_safe` is true when not in Dead Eye, or when the backend has been validated for that combination. Every unknown guard results in `no_visual_mutation`. If the input is noisy, consider two-frame entry confirmation only after observing evidence; exits and blocks must never be delayed. Do not use a timer that keeps the HUD hidden outside the scope.

## 6. Non-functional requirements

| ID | Criterion |
|---|---|
| NFR-01 | A single x64 `.asi` in release; no service, additional own DLL or mandatory configuration file. |
| NFR-02 | No busy loop, I/O, dynamic allocation, entity search or INI reading per frame in release. Query only the minimum set of natives needed. |
| NFR-03 | Indicative target: script processing time p95 below 0.1 ms per tick in a representative scenario, measured locally; investigate if exceeded, do not invent benchmarks. |
| NFR-04 | No perceptible FPS/frame-pacing regression in an A/B comparison with the same scenario and mods. Record method, hardware, duration and results; distinguish game variance from the plugin's effect. |
| NFR-05 | Fail closed for mutations (visually fail-open): when in doubt, vanilla behavior. |
| NFR-06 | Diagnostic logs bounded and not persistent in normal release. Log state changes, not every frame; relative timestamp, state/camera/weapon/UI/Dead Eye, build and runtime version, no personal data. Suggested limit of 2 MiB per session, buffering off the critical path when possible; a logging failure must not prevent vanilla behavior. |
| NFR-07 | No changes to saves, settings, original files or the existing Script Hook/enRAGE installation. No network calls. |
| NFR-08 | Reproducible CMake build with explicit SDK configuration, high warning levels for own code, x64 PE binary, tests independent of the runtime. |

## 7. Build and distribution

- CMake: minimum version compatible with the real environment (suggested 3.24+), `project(... LANGUAGES CXX)`, C++17, `add_library(CleanScope SHARED ...)`, `PREFIX ""`, `SUFFIX ".asi"`, `OUTPUT_NAME "CleanScope"`, linked against the official x64 import library. Do not rename an executable to `.asi`: it is a DLL.
- Cache variable `SCRIPT_HOOK_RDR2_SDK` pointing to the root of the provided SDK. Detect the actual headers/import lib; fail with a clear message if missing or of the wrong architecture. The SDK is not downloaded automatically.
- Standardize `SCRIPT_HOOK_RDR2_SDK`, `CLEANSCOPE_BUILD_PLUGIN` (ON on Windows) and `CLEANSCOPE_ENABLE_EXPERIMENTAL_HUD` (OFF by default). Keep diagnostic mode separate from the approved release; keep the experimental effect disabled by default until the validation gate. `CLEANSCOPE_DIAGNOSTICS` (ON only for prototypes) and a test backend with compile-time opt-in may be used. Once approved, production uses only the validated backend, without keys, menus or INI.
- CLion: Settings > Build, Execution, Deployment > Toolchains > Visual Studio (MSVC), amd64/x64 architecture, CMake and Ninja; Release CMake profile and the `-DSCRIPT_HOOK_RDR2_SDK=...` option. Check that CMake chose MSVC, not MinGW.
- In an x64 Developer PowerShell/Command Prompt, with `cmake` and `ninja` available, for example (adjust paths to the PC):

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DSCRIPT_HOOK_RDR2_SDK="C:/Dev/ScriptHookRDR2_SDK"
cmake --build build
ctest --test-dir build --output-on-failure
```

To test the pure policy without the SDK: `cmake -S . -B build-tests -DCLEANSCOPE_BUILD_PLUGIN=OFF`, then build and run CTest in `build-tests`. Do not claim the plugin was built if only these tests passed. For the binary, validate architecture and dependencies with `dumpbin /headers` and `dumpbin /dependents` or equivalent. Make sure any required MSVC redistributables are documented; do not bundle runtime DLLs unnecessarily.

### Manual installation

1. Close the game. Remove/disable the old `WeaponScope.asi` mod and, if present, its specific LML reticle add-on; do not remove other mods or the loader. Keep a copy outside the game folder if desired.
2. Confirm the game baseline with the existing Script Hook + enRAGE.
3. Copy only the appropriate version of `CleanScope.asi` into the `RDR2.exe` folder. Do not install diagnostic and release variants at the same time.
4. Launch story mode only and follow the test matrix. Do not automate copying into the game folder without authorization.

Rollback: close the game, remove `CleanScope.asi` and its own log, start again. If any game preference was changed manually during testing, restore the previous value. Do not touch saves nor reinstall Script Hook as a first resort.

## 8. Implementation plan and gates

### M0 — Foundations and baseline

Inspect the available SDK, runtime and toolchain; document prerequisites and compatibility, initialize CMake/Git, create the pure policy and tests, define the game baseline. Do not modify the user's installation. Gate: successful test build; plugin build if SDK/toolchain are present; list blockers otherwise.

### M1 — Read-only diagnostics (first delivery)

The plugin loads and records transitions without changing HUD, controls or camera. Use `_IS_PLAYER_IN_SCOPE` as the main candidate; collect only additional verified signals. The user records the matrix scenarios and sends `CleanScope.log` with the sequence of actions. Compare with visual observations and determine the necessary guards, including the weapon wheel and binoculars. Gate: consistent detection in the relevant situations and no regressions with enRAGE. Without running in game, mark as pending and do not advance to automatic activation.

### M2 — Experimental proof of effect

After M1 is approved, implement an isolated, opt-in per-frame hiding alternative. If a better dedicated native exists, justify it with evidence. Otherwise test the contexts described in 4.2, one at a time. Compare against baseline screenshots/video: dot, crosshair, Dead Eye marks, shot feedback, wheel and reticle return. Test the transition to non-eligible and ensure no persistence. Gate: all relevant visual and restoration criteria pass. If it fails, disable the alternative and document it; never mask the bug by hiding other elements.

### M3 — Regression and performance

Run unit tests and the full manual matrix with a minimal configuration and with enRAGE. Check multiple weapons, zoom, scope types, transitions, different inputs, long sessions and A/B performance. Record executable version, SDK/runtime, other mods, graphics settings and the result of each test. Gate: no blocker or reproducible regression; untested cases made explicit. Do not claim universal compatibility from a single PC/build.

### M4 — Release

Only after the gates: enable the proven backend by default, remove experimental logging/shortcuts, build Release x64, run the tests, prepare README, changelog, license for the original code if confirmed, and a package with `CleanScope.asi`. Do not publish to Nexus/GitHub nor create remote commits without being asked.

## 9. Tests and acceptance criteria

### 9.1 Automated tests (without RDR2)

Test the pure function with mocks/snapshots, using CTest and assertions that also work in Release (do not rely on `assert` disabled by `NDEBUG`).

| Case | Result |
|---|---|
| Known state, story mode, weapon scope confirmed, UI free, backend approved | Hide on this frame |
| No scope, first person without scope, scoped weapon equipped but not active | No mutation |
| Binoculars/photo camera, unidentified weapon, undefined state | No mutation |
| UI open, transition, pause, death, cutscene, invalid session | No mutation |
| Dead Eye outside the scope | No mutation |
| Dead Eye inside the scope, backend not proven in that state | No mutation |
| Dead Eye inside the scope, backend proven to preserve marks | Hide only the dot |
| Diagnostics, effect off, backend unavailable or latched error | No mutation |
| Sequences scope → wheel → scope → no scope; scope → death; scope → loading | Stop the effect immediately on the first invalid frame; do not force show |

If integration is tested with a mocked bridge, verify at most one effect call per eligible tick and zero on blocked ticks. Unit tests do not prove the natives' behavior.

### 9.2 Manual validation matrix

In each test, compare with the game without CleanScope and the same settings. For diagnostics, confirm only the recorded state; for the effect, also compare the visual result. Use screenshots/video clips, the log and a PASS/FAIL/NOT RUN result. Test only the weapons available in the save and note what is missing.

| ID | Scenario | Expected result in release |
|---|---|---|
| T01 | Load a save, walk, holster/draw a weapon | Vanilla; no extra messages or lost HUD |
| T02 | Revolver/pistol/repeater/rifle without a scope in third person | Original reticle, including sway and feedback |
| T03 | Iron sights/first person without a scope | Original reticle per settings |
| T04 | Rifle/repeater with a toggleable scope: normal aim → scope → normal without releasing aim | Dot hidden only in the scope; crosshair intact; immediate return |
| T05 | Sniper rifle (e.g. Rolling Block/Carcano, if available), short/medium/long scopes and available zoom levels | Original crosshair/mask, no redundant dot |
| T06 | Switch first/third person, zoom, cover, mounted when allowed | Only an active scope changes the dot |
| T07 | Binoculars, camera, bow and Eagle Eye | No intervention |
| T08 | Open the weapon wheel from normal aim/scope, select several weapons and use the item wheel | Full wheel, selection, drawing and aim return all normal |
| T09 | Dead Eye outside and inside the scope, shooting, marks and exit | Only the redundant dot in the scope disappears; all indicators/feedback preserved |
| T10 | Shooting, reloading, quick weapon switch, holster, sprint and falls/interruptions | Vanilla visual behavior except the dot in the scope |
| T11 | Pause, map, inventory, cutscene, death/reload, fast travel | Original HUD and menus, no stuck reticle |
| T12 | The game's own reticle settings (all relevant types/sizes and OFF) | Do not force visibility, keep preferences |
| T13 | Keyboard/mouse and controller, aim assist and free aim when available | Same rule regardless of input |
| T14 | Repeat T04/T08 at least 30 times; session of at least 30 min | No dots disappearing outside the scope, no wheel failures, crashes or excessive log |
| T15 | Baseline with only Script Hook/loader (if the user authorizes temporary isolation) and with enRAGE | No reproducible conflict; record other mods and versions |
| T16 | Close the game, remove the mod, restart | Vanilla behavior restored, other mods intact |
| T17 | A/B performance comparison, same location/camera/settings, record duration and variance | Meet NFR-03/04 or explain the deviation before release |

**Absolute release blockers:** missing/incorrect conventional reticle, scope crosshair removed, failing wheel, Dead Eye/feedback impaired, effect stuck after leaving the scope, persistent changes, crash attributable to the mod, pending main-scenario tests, incompatible dependency. Do not mark PASS without evidence. Record whether the Dead Eye + scope combination is unavailable in the save/build; do not invent results.

## 10. Deliverables and Definition of Done

- Original code, CMake and tests; README covering CLion/MSVC/SDK setup, installation and rollback.
- `docs/NATIVE_EVIDENCE.md` with sources, actually verified signatures, rejected hypotheses, versions and results; `docs/VALIDATION.md` with the filled-in matrix and limitations.
- First delivery: diagnostic build, or compilable code with explicit blockers if SDK/toolchain are unavailable. No HUD mutation in diagnostic mode.
- Release: tested x64 `CleanScope.asi`; optional SHA-256 hash for distribution; no other mandatory artifact. Keep the prototype separate.
- All unit tests and relevant acceptance scenarios approved in the declared environment, with no known regressions. Only then declare v1.0 functional.

## 11. Public sources and limits of the evidence

Consulted on 2026-11-27. URLs allow the agent to re-validate. Community databases do not guarantee in-game behavior. No native or context was executed in RDR2 during this research.

- [R1] Scope and Reticle Upgrades — description and reports of HUD/wheel issues and incompatibility (2025/2026): https://www.nexusmods.com/reddeadredemption2/mods/1624?tab=posts ; permissions and scope: https://www.nexusmods.com/reddeadredemption2/mods/1624?tab=description
- [R2] Script Hook RDR2 — download, SDK and single-player restriction: https://dev-c.enbdev.com/rdr2/scripthookrdr2/ ; traditional address: https://www.dev-c.com/scripthookrdr2/ . Confirm the local runtime instead of updating automatically.
- [R3] RDR2Mods NativeDB, PLAYER namespace: https://www.rdr2mods.com/nativedb/index/player/page/2/ ; names and signatures at https://noloxoyt.github.io/RRDR2/player.html
- [R4] RDR2Mods NativeDB, aim camera: https://www.rdr2mods.com/nativedb/index/cam/is_first_person_aim_cam_active/ ; https://noloxoyt.github.io/RRDR2/cam.html
- [R5] Community hash/handler catalog for build 1.0.1491.18, names/hashes reference only, never reuse addresses: https://gist.github.com/fingaweg/6036b0a0db024da74f0c3af94c806226 ; camera name catalog: https://github.com/slipzdev/ScriptHookRDR2DotNet/blob/master/tools/NativeHashes.hpp
- [R6] HUD catalog and old aliases: https://noloxoyt.github.io/RRDR2/hud.html ; https://github.com/nativewrappers/rdr3-natives/blob/main/HUD/EnableHudContext.mdx
- [R7] femga/rdr3_discoveries, community table of slots and contexts, including `HUD_CTX_MINIGAME_SHOOTING` and `HUD_CTX_FIREFIGHT_CUTSCENE`: https://github.com/femga/rdr3_discoveries/blob/master/databindings/hudcontexts/README.md
- [R8] Inactive Reticle Remover — evidence of a GFX layer for the reticle, a different goal from CleanScope; research reference only, do not reuse files/code: https://www.nexusmods.com/reddeadredemption2/mods/5417?tab=description
- [R9] Public example of an SDK header showing the registration and wait signatures; use the official local SDK as the definitive source: https://github.com/Ked29/rdr2-scripting-environment/blob/main/rdr2%20scripting%20environment/inc/main.h
