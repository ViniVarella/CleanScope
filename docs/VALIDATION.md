# CleanScope — Validation

## Current build

| Field | Value |
|---|---|
| Version | 0.1.0 — **M1 diagnostic** (read-only; no HUD effect compiled in) |
| Artifact | `build/CleanScope.asi` (Release x64, static CRT) |
| SHA-256 | `8ABE793B491C9322D358D4AFB56C116A8FEA4AAA300C7A07C1946B764EECE2B4` (build of 2026-11-27 after the Clean Code review; changes on every relink because the MSVC linker embeds a timestamp) |
| Toolchain | MSVC 19.52.37029 (Build Tools 2026), CMake 4.4.2, Ninja 1.13.2, Script Hook RDR2 SDK 1.0.1207.73 |
| Game / runtime | **to be filled in** — copy `host_exe_version` and `scripthook_version` from the first 2 lines of `CleanScope.log` |
| Other mods | **to be filled in** (enRAGE, ASI loader version, …) |

## Automated tests

| Date | Config | Result |
|---|---|---|
| 2026-11-27 | `build-tests`, Release, no SDK | `63 checks, 0 failures` — PASS |
| 2026-11-27 | `build`, Release, with SDK | PASS |
| 2026-11-27 | Debug, with SDK (temporary dir) | PASS |
| 2026-11-27 (audit) | `build` and `build-tests`, Release | `78 checks, 0 failures` — PASS |
| 2026-11-27 (Clean Code review) | `build` and `build-tests`, Release | `444 checks, 0 failures` — PASS (33 tests; includes `TickTimer`/rate-limiter boundaries, log layout and field-table uniqueness) |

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

| ID | Action | What to look for in the log | Result |
|---|---|---|---|
| D01 | Load a save, walk, draw/holster a weapon | `story=1`, `pvalid=1`, `ctrl=1`, `SCOPE=0`; `weapon` changes | NOT RUN |
| D02 | Revolver: aim in third person and release | `freeaim` 1/0, `SCOPE=0` | NOT RUN |
| D03 | First person / iron sights without a scope: aim | `fpaim`/`fullfp`, `SCOPE=0` | NOT RUN |
| D04 | Rifle with a toggleable scope: normal aim → scope → normal, **without releasing aim**; repeat 3× | `SCOPE_ENTER`/`SCOPE_EXIT` exactly at the switches | NOT RUN |
| D05 | Sniper rifle (Rolling Block/Carcano, if available): aim, change zoom, release | `SCOPE=1` for the whole scope view; `zoom`/`fov` | NOT RUN |
| D06 | Binoculars; photo camera (if available); bow | Expected `SCOPE=0`. If `SCOPE=1`, note it — this is critical | NOT RUN |
| D07 | While scoped, open the weapon wheel, switch weapon, close; then open/close without switching | `wheelsel`, `SCOPE`, `ctrl` on open/close | NOT RUN |
| D08 | Quick weapon switch (without the wheel) while scoped | `SCOPE`/`weapon` sequence | NOT RUN |
| D09 | Dead Eye outside the scope; then Dead Eye inside the scope, mark and shoot; exit | `deadeye` and `SCOPE` | NOT RUN |
| D10 | Eagle Eye | `eagle`=1? `deadeye`=0? | NOT RUN |
| D11 | Pause/map; cutscene/dialogue; fast travel or death/reload | `pause`, `ctrl`, `faded`, `fading`, `load` | NOT RUN |
| D12 | Keyboard/mouse and controller (repeat D04 with the other device) | same sequence | NOT RUN |
| D13 | ~10 min of normal play with enRAGE | no visual regression; `PERF` lines (p95) | NOT RUN |

**Send:** `CleanScope.log` + the ordered list of actions + visual observations (and screenshots if possible).

### M1 gate

Consistent detection (`SCOPE=1` only with a weapon scope, immediate enter/exit, wheel/binoculars identifiable) and no regression with enRAGE. **Until then the hiding backend is not implemented** (CMake refuses `CLEANSCOPE_ENABLE_EXPERIMENTAL_HUD=ON`).

## Reading the log

Format: `TAG t=<s> f=<frame> story load faded fading pause | pvalid dead ctrl | SCOPE wheel optic deadeye eagle | fpaim fullfp freeaim gcam ngame nsess weapon wheelsel zoom fov | action reason shadow`

- `TAG`: `STATE`, `SCOPE_ENTER`, `SCOPE_EXIT`. One line per discrete state change (zoom/FOV are printed but do not produce lines). Max. 40 lines/s (the excess is counted in "suppressed").
- `?` = unknown/not queried (e.g. scope is not queried while the player is invalid).
- `wheel` and `optic` are `?` in M1 on purpose: there is no validated signal yet.
- `action` is always `none` in M1. `shadow` = the reason the policy would still block even with a validated backend (e.g. `weapon_wheel` while the wheel has no validated signal).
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
