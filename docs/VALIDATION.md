# CleanScope — Validation

## Current build

| Field | Value |
|---|---|
| Version | 0.1.3 — **M1 diagnostic, revision 4** (read-only; no HUD effect compiled in; guards from M1 runs 1–2; optic variants from the game scripts) |
| Artifact | `build/CleanScope.asi` (Release x64, static CRT) |
| SHA-256 | `B2FB1174F8D7CC4C94A0C35942231CB20832AF6647CC1C8428FBFDE6931CFA52` (build of 2026-11-27; changes on every relink because the MSVC linker embeds a timestamp) |
| Toolchain | MSVC 19.52.37029 (Build Tools 2026), CMake 4.4.2, Ninja 1.13.2, Script Hook RDR2 SDK 1.0.1207.73 |
| Game / runtime | RDR2 **1.0.1491.50** (Steam), Script Hook RDR2 runtime **1.0.0.1** (from `CleanScope.log`; SDK `getGameVersion()` = 0) |
| Other mods | enRAGE + ASI loader (versions not recorded) |
| Input | Run 1: controller. Run 2: controller + keyboard/mouse (D04 step) |

## Automated tests

| Date | Config | Result |
|---|---|---|
| 2026-11-27 | `build-tests`, Release, no SDK | `63 checks, 0 failures` — PASS |
| 2026-11-27 | `build`, Release, with SDK | PASS |
| 2026-11-27 | Debug, with SDK (temporary dir) | PASS |
| 2026-11-27 (audit) | `build` and `build-tests`, Release | `78 checks, 0 failures` — PASS |
| 2026-11-27 (Clean Code review) | `build` and `build-tests`, Release | `444 checks, 0 failures` — PASS (33 tests; includes `TickTimer`/rate-limiter boundaries, log layout and field-table uniqueness) |
| 2026-11-27 (0.1.1, M1 guards) | `build`, Release | `503 checks, 0 failures` — PASS (43 tests; adds `signal_rules` and scenarios replayed from the M1 run 1 log); clang-tidy 0; no HUD-mutating native in the binary |
| 2026-11-27 (0.1.2, log tag fix) | `build`, Release | `507 checks, 0 failures` — PASS (44 tests; `0 <-> ?` is no longer tagged as a scope enter/exit); clang-tidy 0; no HUD-mutating native in the binary |
| 2026-11-27 (0.1.3, optic variants) | `build`, Release | `509 checks, 0 failures` — PASS (45 tests; Refined Binoculars / Advanced Camera blocked); clang-tidy 0; no HUD-mutating native in the binary |

Unit tests do not prove how the natives behave.

## Quality audit (2026-11-27)

| Tool | Configuration | Result |
|---|---|---|
| clang-tidy (bundled with CLion 2026.3) | repository `.clang-tidy` (bugprone, cppcoreguidelines, modernize, performance, readability, misc; exclusions justified in the file) | 183 warnings with the initial broad profile → **0** after fixes |
| Semgrep 1.187.0 (CLI; the MCP server requires the `auto` config with telemetry, which was disabled) | `p/c`, `p/default`, `p/gitleaks`, `--metrics=off` | **0 findings, 0 errors** (before and after) |
| CLion inspections (MCP `get_file_problems`) | IDE defaults | 0 problems |
| Context7 — CMake (`/websites/cmake_cmake_help`) | `IMPORTED_IMPLIB`, `SYSTEM` includes, `CMAKE_MSVC_RUNTIME_LIBRARY` | Fixed: `IMPORTED_LOCATION` pointed to the `.lib` (it must be the `.dll`, optional on Windows); SDK includes now via `target_include_directories(SYSTEM INTERFACE)`; manual `/external:W0` removed (CMake already adds it) |
| Context7 — MSVC (`/microsoftdocs/cpp-docs`) | `DllMain` | Compliant: only `scriptRegister`/`scriptUnregister`; no I/O or natives |
| Context7 — Script Hook RDR2 | — | **Not indexed** (only Script Hook V/GTA V, which the SPEC forbids). Sources remain the local SDK + NativeDB |

### Clean Code review (MCP `clean-code`, R. C. Martin's principles)

No behavior change: same native call order, same log format, same decisions (confirmed by the tests and by the binary scan).

| Principle | Before | After |
|---|---|---|
| Do One Thing / One Level of Abstraction | `read_guarded_snapshot` with ~60 lines (session, UI, player, camera, telemetry) | `SnapshotReader`: `read_session` → `read_ui_state` → `read_player_state` → `read_scope_and_abilities` → `read_telemetry`, with guards as queries |
| Keep Functions Small | `decide` with 20 sequential guards | groups `build_block`/`world_block`/`player_block`/`scope_block`/`dead_eye_block` |
| DRY | field list repeated in `discrete_state_changed` and `format_state_line` | single `tri_fields()` table used by both (a test guarantees coverage and uniqueness) |
| Minimize Function Arguments | `format_state_line` with 8 parameters (2 output) | `format_state_line(const StateLine&) -> LogLine`; `TickStamp` groups time/frame |
| Command-Query Separation | `admit_line` both answered and wrote the summary | `LineRateLimiter` (pure bookkeeping) + explicit write in `StateChangeLogger` |
| SRP | `DiagnosticSession` (changes + limiter + PERF) | `StateChangeLogger`, `LineRateLimiter`, `PerfReporter` |
| Searchable / Intention-Revealing Names | `b()`, arguments `TRUE, 0, FALSE` | `to_tri()`, `kCurrentWeaponP2`, `kAttachPointHandPrimary`, `kCurrentWeaponP4` |
| Readable Tests / Boundary Conditions | tests mixing several concepts | 33 tests named by behavior; window boundary (1 s), 500 µs bucket, negative value, empty |
| Remove Dead Code | template `library.cpp/.h` | removed at the user's request |

Principles evaluated and not applied, with reason: *Prefer Exceptions to Error Codes* (log failures are silent by requirement NFR-05/06 — the game must not be affected); `tel_` prefix kept (semantic grouping, not a type encoding).

The refactor introduced an `snprintf` with a non-literal format (`clang-diagnostic-format-security`); clang-tidy caught it and it was fixed before delivery. Final result: clang-tidy 0, CLion inspections 0, `/W4 /WX` clean.

## M1 test script (diagnostic) — run by the user

**Installation:** game closed → remove the old `WeaponScope.asi` (and its LML reticle add-on, if any) → copy `build/CleanScope.asi` into the `RDR2.exe` folder → launch **story mode only**. The mod changes nothing visually; it only writes `CleanScope.log` next to the `.asi` (overwritten every session, max. 2 MiB).

**How to record:** note the approximate time / order of each action. Stand still for ~2 s between actions so the blocks are separated in the log. For each step, note what you saw on screen (center dot visible? crosshair visible?).

| ID | Action | What to look for in the log | Run 1 (0.1.0, controller) |
|---|---|---|---|
| D01 | Load a save, walk, draw/holster a weapon | `story=1`, `pvalid=1`, `ctrl=1`, `SCOPE=0`; `weapon` changes | PASS |
| D02 | Revolver: aim in third person and release | `freeaim` 1/0, `SCOPE=0` | PASS (Schofield) |
| D03 | First person / iron sights without a scope: aim | `fpaim`/`fullfp`, `SCOPE=0` | PASS (`fullfp=1`, `SCOPE=0`) |
| D04 | Rifle with a toggleable scope: normal aim → scope → normal, **without releasing aim**; repeat 3× | `SCOPE_ENTER`/`SCOPE_EXIT` exactly at the switches | PASS (Lancaster, 4 toggles with `freeaim=1`) |
| D05 | Sniper rifle (Rolling Block/Carcano, if available): aim, change zoom, release | `SCOPE=1` for the whole scope view; `zoom`/`fov` | PASS (Rolling Block) |
| D06 | Binoculars; photo camera (if available); bow | Expected `SCOPE=0`. If `SCOPE=1`, note it — this is critical | **FAIL for binoculars** (native = 1) → guard added in 0.1.1; camera and bow PASS |
| D07 | While scoped, open the weapon wheel, switch weapon, close; then open/close without switching | `wheelsel`, `SCOPE`, `ctrl` on open/close | **FAIL** (native stays 1 with the wheel open) → guard added in 0.1.1 |
| D08 | Quick weapon switch (without the wheel) while scoped | `SCOPE`/`weapon` sequence | NOT RUN (not identifiable in the log) |
| D09 | Dead Eye outside the scope; then Dead Eye inside the scope, mark and shoot; exit | `deadeye` and `SCOPE` | Outside: PASS. Inside: **INCONCLUSIVE** (see findings) |
| D10 | Eagle Eye | `eagle`=1? `deadeye`=0? | PASS (`eagle=1`, `deadeye=0`) |
| D11 | Pause/map; cutscene/dialogue; fast travel or death/reload | `pause`, `ctrl`, `faded`, `fading`, `load` | Pause: script stops ticking (safe). Others: NOT RUN |
| D12 | Keyboard/mouse and controller (repeat D04 with the other device) | same sequence | Controller: PASS. Keyboard/mouse: NOT RUN |
| D13 | ~10 min of normal play with enRAGE | no visual regression; `PERF` lines (p95) | PASS (user: no enRAGE or wheel issue; p95 10–15 µs) |

## M1 run 1 — results (2026-11-27)

Build 0.1.0, controller, ~10 min, 431 log lines. Raw log archived in [`evidence/m1-run1-cleanscope-log.txt`](evidence/m1-run1-cleanscope-log.txt) (SHA-256 `9B4450809F475F9FD151429DE1B1ACD269F1A265DB3F2E243AD642074AE149F9`; contains no personal data). Weapon hashes identified by JOAAT: Lancaster Repeater (`WEAPON_REPEATER_WINCHESTER`, `0xA84762EC`), Rolling Block (`0xE1D2B317`), Schofield (`0x7BBD1FF6`), double-barrel and semi-auto shotguns, bow, binoculars, photo camera, knife, lasso.

User's visual report: center dot visible inside the Lancaster and Rolling Block scopes (the problem CleanScope addresses); no dot through the binoculars; no issue with enRAGE or the weapon wheel.

### Findings

| # | Evidence | Conclusion | Action in 0.1.1 |
|---|---|---|---|
| F1 | `_IS_PLAYER_IN_SCOPE` = 1 only with the Lancaster, Rolling Block — **and binoculars** (t=138.7–144.1 s). Never with revolver, shotguns, bow, camera or unarmed | Primary signal works for weapon scopes, but cannot tell binoculars apart (camera signals are identical too) | `non_weapon_optic` from the current weapon (binoculars/camera hashes) |
| F2 | Opening the wheel while scoped (t=189.7–190.9 s) kept the native at 1. `wheelsel` was non-zero only while the wheel was open in every occurrence (starting at the current weapon, even unarmed) | The wheel needs its own guard (the old mod's failure area) | `weapon_wheel_open` = `wheelsel != 0` |
| F3 | The native rises **0.21–0.30 s before** the scope camera when the rifle is raised (`fpaim=1`, FOV 19.46 Lancaster / 11.50 Rolling Block); 5 quick aim taps produced ~0.1 s native pulses with no scope camera at all; on all 27 exits the native and `fpaim` dropped on the same frame; `fpaim=1` never occurred without the native | The native alone would hide the dot while the conventional reticle is still on screen (FR-03) | `weapon_scope_view` = native **AND** `fpaim` (delays entry only) |
| F4 | `_IS_SPECIAL_ABILITY_ACTIVE` = 1 during Dead Eye; `_IS_SECONDARY_SPECIAL_ABILITY_ACTIVE` = 1 during Eagle Eye, never together | Dead Eye / Eagle Eye signals confirmed | none needed |
| F5 | All three Dead Eye activations (t=261–282 s) show native 0, `fpaim=0`, FOV 33.25 (the Lancaster over-the-shoulder aim; its scope is 19.46) and no `SCOPE_ENTER` between 252 and 354 s. The user reports being in the scope and not being taken out of it | Either Dead Eye was triggered from over-the-shoulder aim, or the game swaps the scope camera during Dead Eye and the native reads false. Either way the policy would not act → vanilla (safe fallback). FR-05 inside the scope remains unproven | retest (run 2, step 1) |
| F6 | One ~12 s window with no ticks (PERF window 240–312 s) while the user paused | Script Hook stops ticking scripts in the pause menu: no effect can run there | none needed |
| F7 | p95 10–15 µs, p99 ≤ 60 µs, max 1.6 ms (first window, load) | NFR-03 met with margin | none |

### M1 gate status after run 1

| Item | Status |
|---|---|
| Weapon-scope detection (Lancaster, Rolling Block) | OK with the native + `fpaim` rule |
| Binoculars / camera | guard implemented (0.1.1); to confirm in run 2 |
| Wheel opened from the scope | guard implemented (0.1.1); to confirm in run 2 |
| Bow, Eagle Eye | OK |
| Dead Eye inside the scope | **pending** (F5) |
| Keyboard/mouse; cutscene, death, fast travel | **pending** |
| enRAGE, wheel behavior, performance | OK |

Known gap: only the two optics seen in game are listed. Other optic variants (e.g. improved binoculars, if they exist in story mode) are not recognized; report any `SCOPE`/`shadow=eligible` line with an unexpected weapon.

## M1 run 2 script (build 0.1.1)

Replace `CleanScope.asi` in the game folder with the new build (the log of run 1 is archived above). Expected: `shadow=eligible` **only** while actually looking through a weapon scope with no wheel open.

1. Lancaster or Rolling Block: aim, **confirm the zoomed scope view (black mask) on screen**, then trigger Dead Eye, mark and shoot, exit. A screenshot inside the scope during Dead Eye helps.
2. In the scope, open the weapon wheel, browse, close without switching; repeat switching weapon.
3. Binoculars: look through them for a few seconds.
4. Repeat D04 (normal aim ↔ scope without releasing aim) with **keyboard/mouse**.
5. A cutscene or dialogue, and fast travel or death/reload.

## M1 run 2 — results (2026-11-27)

Build 0.1.1, ~5.5 min, 302 log lines, same game/runtime as run 1. Raw log archived in [`evidence/m1-run2-cleanscope-log.txt`](evidence/m1-run2-cleanscope-log.txt) (SHA-256 `098A93E9070E012CB6C11D2A8A05BDC69DE3BBAEE9EBBC92FD5C97F2EEE8441F`; contains no personal data).

| Step | Evidence | Result |
|---|---|---|
| 1. Dead Eye inside the scope | 4 activations (t=57.7, 225.7, 232.9, 257.7 s) with `SCOPE=1`, `fpaim=1`, FOV 19.46 (Lancaster scope) for the whole Dead Eye; the scope view is kept, as the user reported | **Detected.** Policy blocks with `dead_eye_not_validated` → vanilla until M2 validates a backend that preserves the Dead Eye marks (FR-05). Resolves F5 |
| 2. Wheel from the scope | t=77.7–83.5 and 87.2–91.0 s: `SCOPE=1` throughout, `wheel=1` on every browse line; after closing, `shadow=eligible` again while still scoped | **PASS** (`weapon_wheel`). The item wheel also sets `wheel=1` (t=241–251, 299–333 s) |
| 3. Binoculars | t=102.4–113.1 s: `SCOPE=1`, `optic=1` | **PASS** (`non_weapon_optic`) |
| 4. Normal aim ↔ scope (keyboard/mouse) | t=128–145 and 210–212 s: enter/exit on the FOV switch 33.25 ↔ 19.46, scope camera within one frame | **PASS** |
| 5. Death and transitions | t=271.5 s death (`dead=1`, player invalid, fields `?`), then fades and loss of control until ~291.6 s | **PASS** (`player_invalid`, `screen_faded`, `transition`, `no_control`) |

`shadow=eligible` (24 lines) appeared **only** with the Lancaster in its scope view, with no wheel open and no Dead Eye. No false positive. Performance unchanged (p95 15 µs).

Defect found: the log tagged `SCOPE=0 → ?` (death while not scoped, t=271.472) and `? → 0` as `SCOPE_EXIT`. Cosmetic only (decisions never use tags); fixed in 0.1.2 with a test.

### M1 gate decision

| Item | Status |
|---|---|
| Weapon-scope detection (Lancaster, Rolling Block), controller and keyboard/mouse | **PASS** |
| Binoculars, photo camera, bow, Eagle Eye | **PASS** (blocked / never eligible) |
| Weapon and item wheel opened from the scope | **PASS** (blocked) |
| Dead Eye inside the scope | **Detected and blocked** — hiding there is an M2 question |
| Death, fades, loss of control; pause (script stops) | **PASS** |
| enRAGE, wheel behavior, performance | **PASS** (user report in run 1; p95 ≤ 15 µs in both runs) |

**M1 gate: PASS** — scope detection is consistent in every relevant situation tested, with no regression reported. Residual risks carried into M2:

- The diagnostic log is change-driven, so it cannot prove that `wheel` turns on in the **exact frame** the wheel appears; M2 must check visually that the dot never disappears with the wheel on screen.
- Optics recognized: the two seen in game plus the "Refined Binoculars" / "Advanced Camera" variants named in the story-mode scripts (0.1.3, see NATIVE_EVIDENCE.md). Any other optic would show up as `SCOPE=1` with `optic=0` in the log.
- Dead Eye inside the scope stays vanilla unless M2 proves a backend that keeps every Dead Eye mark.
- Cutscenes and fast travel were not exercised separately from the death/respawn sequence.

**Send:** `CleanScope.log` + the ordered list of actions + visual observations (and screenshots if possible).

### M1 gate

Consistent detection (`SCOPE=1` only with a weapon scope, immediate enter/exit, wheel/binoculars identifiable) and no regression with enRAGE. **Until then the hiding backend is not implemented** (CMake refuses `CLEANSCOPE_ENABLE_EXPERIMENTAL_HUD=ON`).

## Reading the log

Format (0.1.1): `TAG t=<s> f=<frame> story load faded fading pause | pvalid dead ctrl | SCOPE wheel optic deadeye eagle | inscope fpaim fullfp freeaim gcam ngame nsess weapon wheelsel zoom fov | action reason shadow`

- `TAG`: `STATE`, `SCOPE_ENTER`, `SCOPE_EXIT` (on the derived `SCOPE`). One line per discrete state change (zoom/FOV are printed but do not produce lines). Max. 40 lines/s (the excess is counted in "suppressed").
- `?` = unknown/not queried (e.g. scope is not queried while the player is invalid).
- Since 0.1.1, `SCOPE`, `wheel` and `optic` are **derived** (`src/signal_rules.h`): `SCOPE` = `inscope` (raw `_IS_PLAYER_IN_SCOPE`) AND `fpaim`; `wheel` = `wheelsel != 0`; `optic` = current weapon is binoculars/camera (`?` if the weapon is unknown). In 0.1.0 logs, `SCOPE` was the raw native and `wheel`/`optic` were always `?`.
- `action` is always `none` in M1. `shadow` = the reason the policy would still block even with a validated backend; `shadow=eligible` marks the frames where a validated backend would hide the dot.
- `PERF` every 60 s: time per tick (read + decision + log) — p50/p95/p99/max in µs (NFR-03 target: p95 < 100 µs).

Reference hashes (JOAAT of community names; confirm with the log):

| Name | Hash |
|---|---|
| WEAPON_UNARMED | `0xA2719263` |
| WEAPON_SNIPERRIFLE_ROLLINGBLOCK | `0xE1D2B317` |
| WEAPON_SNIPERRIFLE_CARCANO | `0x53944780` |
| WEAPON_RIFLE_SPRINGFIELD | `0x63F46DE6` |
| WEAPON_RIFLE_BOLTACTION | `0x772C8DD6` |
| WEAPON_RIFLE_VARMINT | `0xDDF7BC1E` |
| WEAPON_RIFLE_ELEPHANT | `0x99A23408` |
| WEAPON_REPEATER_CARBINE | `0xF5175BA1` |
| WEAPON_REPEATER_WINCHESTER | `0xA84762EC` |
| WEAPON_REPEATER_HENRY | `0x95B24592` |
| WEAPON_REPEATER_EVANS | `0x7194721E` |
| WEAPON_REVOLVER_CATTLEMAN | `0x169F59F7` |
| WEAPON_BOW | `0x88A8505C` |
| WEAPON_KIT_BINOCULARS | `0xF6687C5A` |
| WEAPON_KIT_CAMERA | `0xC3662B7D` |

## Release matrix (SPEC §9.2)

T01–T17: **NOT RUN** (they depend on M2). No PASS without evidence.
