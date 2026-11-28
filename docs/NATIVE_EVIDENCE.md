# CleanScope — Native evidence

Updated 2026-11-27 (M1 run 1). The agent never runs the game; in-game behavior comes from the user's M1 run 1 (RDR2 1.0.1491.50, Script Hook 1.0.0.1, controller) — see VALIDATION.md, findings F1–F7. **IN-GAME OK** = behavior confirmed by that run.

## Sources

- **[SDK]** local `sdk/inc/natives.h` — Script Hook RDR2 SDK v1.0.1207.73 (hash and argument count).
- **[NDB]** alloc8or RDR3 NativeDB, `natives.json` (https://github.com/alloc8or/rdr3-nativedb-data), downloaded on 2026-11-27 and queried locally (name, namespace, types, comments).
- **[Sample]** `sdk/samples/Pools/script.cpp` (official use of `PLAYER_ID`, `PLAYER_PED_ID`, `DOES_ENTITY_EXIST`, `IS_PLAYER_CONTROL_ON` as a cutscene guard).
- **[Scripts]** Rockstar's story-mode game scripts for build **1.0.1491.50** (the user's build), decompiled by the community: [Halen84/RDR3-Decompiled-Scripts](https://github.com/Halen84/RDR3-Decompiled-Scripts) (no license; read for reference only — nothing is copied into this repository). Shallow clone of 2026-11-27, 1,640 files.
- **[Discoveries]** [femga/rdr3_discoveries](https://github.com/femga/rdr3_discoveries): `databindings/hudcontexts/README.md` (HUD slots per context) and `graphics/HUD/hud_presets/hud_presets.lua` (context names with hashes). Clone of 2026-11-27.
- SPEC references [R3–R7] — discovery sources, not a contract.

Status: **SIG-OK** = hash and arity in the SDK + name/signature in the NDB · **NDB-ONLY** = missing from the local SDK · **IN-GAME PENDING** = semantics not proven.

## Natives used in the M1 build (read-only)

| Native (NDB) | Hash | Name in SDK | NDB signature | Status | Use in M1 |
|---|---|---|---|---|---|
| `PLAYER::_IS_PLAYER_IN_SCOPE` | `0x04D7F33640662FA2` | `PLAYER::_0x04D7F33640662FA2(Any)` → BOOL | `BOOL(Player)` | SIG-OK · IN-GAME OK for weapon scopes; **also true for binoculars** (F1), **stays true with the wheel open** (F2), rises 0.2–0.3 s before the scope camera (F3) | raw `inscope`; input of `SCOPE` |
| `PLAYER::_IS_SPECIAL_ABILITY_ACTIVE` | `0xB16223CB7DA965F0` | `_0xB16223CB7DA965F0(Any)` | `BOOL(Player)` | SIG-OK · IN-GAME OK = Dead Eye (F4) | `deadeye` |
| `PLAYER::_IS_SECONDARY_SPECIAL_ABILITY_ACTIVE` | `0x45AB66D02B601FA7` | `_0x45AB66D02B601FA7(Any)` | `BOOL(Player)` | SIG-OK · IN-GAME OK = Eagle Eye (F4) | `eagle` |
| `CAM::IS_FIRST_PERSON_AIM_CAM_ACTIVE` | `0xF63134C54B6EC212` | same name | `BOOL()` | SIG-OK · IN-GAME OK: 1 exactly while the scope (or binocular) view is rendered; never 1 without `inscope` (F3) | `fpaim`; input of `SCOPE` |
| `CAM::_IS_IN_FULL_FIRST_PERSON_MODE` | `0xD1BA66940E94C547` | `_0xD1BA66940E94C547()` → Any | `BOOL()` | SIG-OK | telemetry `fullfp` |
| `CAM::GET_FIRST_PERSON_AIM_CAM_ZOOM_FACTOR` | `0xB4132CA1B0EE1365` | `_GET_GAMEPLAY_CAM_ZOOM()` → float | `float()` | SIG-OK (name differs) | telemetry `zoom` |
| `CAM::GET_FINAL_RENDERED_CAM_FOV` | `0x04AF77971E508F6A` | `_0x04AF77971E508F6A()` → float | `float()` | SIG-OK | telemetry `fov` |
| `CAM::IS_GAMEPLAY_CAM_RENDERING` | `0x8660EA714834E412` | same | `BOOL()` | SIG-OK | telemetry `gcam` |
| `PLAYER::IS_PLAYER_FREE_AIMING` | `0x936F967D4BE1CE9D` | same | `BOOL(Player)` | SIG-OK | telemetry `freeaim` |
| `HUD::_HUD_GET_INVENTORY_WHEEL_CURRENTLY_HIGHLIGHTED` | `0x9C409BBC492CB5B1` | `UI::_0x9C409BBC492CB5B1()` → Any | `Hash()`; NDB: "only works while the wheel is open" | SIG-OK · IN-GAME OK: non-zero only while the wheel is open, starting at the current weapon (F2) | `wheelsel`; input of `wheel` |
| `WEAPON::GET_CURRENT_PED_WEAPON` | `0x3A87E44BB9A01D54` | `(Ped, Hash*, BOOL, Any, BOOL)` | `(Ped, Hash*, BOOL p2, int attachPoint, BOOL p4)` | SIG-OK; `p2`/`p4` have no documented semantics · IN-GAME OK: hashes match the weapons used (incl. binoculars `0xF6687C5A`, camera `0xC3662B7D`) | `weapon`; input of `optic`; called with `TRUE, 0 (HAND_PRIMARY), FALSE` |
| `NETWORK::NETWORK_IS_GAME_IN_PROGRESS` | `0x10FAB35428CCC9D7` | same | `BOOL()` | SIG-OK · IN-GAME OK: 0 throughout story mode | `story` (with the next one) |
| `NETWORK::NETWORK_IS_SESSION_STARTED` | `0x9DE624D2FC4B603F` | same | `BOOL()` | SIG-OK · IN-GAME OK: 0 throughout story mode | `story` |
| `DLC::GET_IS_LOADING_SCREEN_ACTIVE` | `0x71D4BF5890659B0C` | `DLC2::` same name | `BOOL()` | SIG-OK | `load` |
| `CAM::IS_SCREEN_FADED_OUT` | `0xF5472C80DF2FF847` | same | `BOOL()` | SIG-OK | `faded` |
| `CAM::IS_SCREEN_FADING_OUT` / `IS_SCREEN_FADING_IN` | `0x02F39BEFE7B88D00` / `0x0CECCC63FFA2EF24` | same | `BOOL()` | SIG-OK | `fading` |
| `HUD::IS_PAUSE_MENU_ACTIVE` | `0x535384D6067BA42E` | `UI::` same name | `BOOL()` (NDB: pause/frontend/Social Club) | SIG-OK | `pause` |
| `PLAYER::PLAYER_ID` / `PLAYER_PED_ID` | `0x217E9DC48139933D` / `0x096275889B8E0EE0` | same | `Player()` / `Ped()` | SIG-OK + Sample | guards |
| `ENTITY::DOES_ENTITY_EXIST` | `0xD42BD6EB2E0F1677` | same | `BOOL(Entity)` | SIG-OK + Sample | `pvalid` |
| `PLAYER::IS_PLAYER_PLAYING` | `0xBFFB35986CAAE58C` | same | `BOOL(Player)` (NDB: ped exists, alive, not arrested) | SIG-OK | `pvalid` |
| `ENTITY::IS_ENTITY_DEAD` | `0x7D5B1F88E7504BBA` | same | `BOOL(Entity)` | SIG-OK | `dead` |
| `PLAYER::IS_PLAYER_CONTROL_ON` | `0x7964097FCE4C244B` | same | `BOOL(Player)` | SIG-OK + Sample ("not in a cutscene") | `ctrl` (proxy for cutscene/control loss) |

Loader API (not natives): `scriptRegister`, `scriptUnregister`, `scriptWait` (`WAIT`), `getGameVersion` — `main.h` + import library exports.

## Query order (guards)

1. Session (`NETWORK_*`). If not story mode → nothing else is queried.
2. Loading/fade/pause. If loading is active (or unknown) → stop.
3. Player/ped. If the ped does not exist, the player is not playing or is dead → stop.
4. Only then: scope, Dead Eye/Eagle Eye, camera, weapon and wheel.

## Considered and not used in M1

| Native | Reason |
|---|---|
| `CAM::IS_AIM_CAM_ACTIVE` `0x698F456FB909E077` | NDB-ONLY: missing from the SDK 1207 header (which lists unnamed natives by hash). May not exist in older runtime builds; auxiliary, not needed. Re-evaluate against the installed runtime. |
| `UIAPPS::IS_UIAPP_ACTIVE_BY_HASH` `0x25B7A0206BDFAC76` | Signature OK, but there is no evidence that the weapon wheel is a "uiapp", nor of the correct name/hash. Parameters must not be guessed. |
| Dedicated cutscene natives (`IS_CUTSCENE_ACTIVE` etc.) | Not found in the NDB with a confirmed signature; `IS_PLAYER_CONTROL_ON` (used by the official sample) covers the case for now. |

## How Rockstar's own scripts do it (research, 2026-11-27)

Counts over the 1.0.1491.50 decompiled story-mode scripts. Identifiers and file:line references only.

| Question | Evidence | Consequence for CleanScope |
|---|---|---|
| How do the scripts detect "looking through an optic"? | `_IS_PLAYER_IN_SCOPE` is **never** used (0 calls, also not by hash). `CAMERA::IS_FIRST_PERSON_AIM_CAM_ACTIVE()` is used **329** times | Matches M1 finding F3: the aim camera is the reliable "view is rendered" signal; CleanScope already requires it |
| How do they detect binoculars? | Dozens of ambient scripts (e.g. `beat_*`, `ambush_*`) test *current weapon == `WEAPON_KIT_BINOCULARS` AND `IS_FIRST_PERSON_AIM_CAM_ACTIVE()`* | Same rule as CleanScope's `non_weapon_optic` + `SCOPE` (F1), now independently confirmed |
| How do they detect a sniper scope? | `ambient_load.c:801`: *`WEAPON::_IS_WEAPON_SNIPER(weapon)` AND `IS_FIRST_PERSON_AIM_CAM_ACTIVE()`* | Not adopted: the Lancaster Repeater's scope is not a "sniper" weapon, so this would exclude valid scopes (SPEC §5.2) |
| Which optic weapons exist in story mode? | `WEAPON_KIT_BINOCULARS` (2,409 refs), `WEAPON_KIT_CAMERA` (1,334), `WEAPON_KIT_BINOCULARS_IMPROVED` and `WEAPON_KIT_CAMERA_ADVANCED` (2 refs each, `main.c`, display names "Refined Binoculars" / "Advanced Camera") | Both variants added to the optic guard in 0.1.3 (`0x627E18AE`, `0x13D606D3`, JOAAT of the names) |
| Is there a native dedicated to the reticle? | No script calls any native with `RETICLE` in its name | The HUD-context route of SPEC §4.2 remains the only candidate |
| How are HUD contexts used? | `_ENABLE_HUD_CONTEXT_THIS_FRAME` 986 calls (e.g. `HUD_CTX_IN_MISSION_CUTSCENE` 650, `HUD_CTX_SCRIPTED_PLAYER_CONTROL_DISABLED` 217), always inside per-frame update functions; persistent `_ENABLE_HUD_CONTEXT` 2,813 / `_DISABLE_HUD_CONTEXT` 4,742 | Per-frame re-enabling is the standard pattern, consistent with a one-frame effect (still to be proven in game, M2) |
| `HUD_CTX_MINIGAME_SHOOTING` (SPEC's first M2 candidate) | Listed by [Discoveries] with only `RETICLE` hidden; hash `0xB32DA298` (matches our JOAAT). **Never used** by any story-mode script of this build | Exists in the game data but is unexercised by Rockstar in story mode — unknown side effects |
| `HUD_CTX_FIREFIGHT_CUTSCENE` (second candidate) | Listed with only `RETICLE` hidden; hash `0x675A0CCC` (matches). Used in story missions: per frame once (`native_son2.c:55553`, during a scripted camera sequence) and persistently enabled/disabled in `finale1`, `marston8`, `native3`, `sadie4` | Exercised by Rockstar in story mode, including the per-frame form |

**Proposal for M2 (needs the user's approval, SPEC §4.2 sets the order):** test `HUD_CTX_FIREFIGHT_CUTSCENE` first, because Rockstar uses it in story mode and in its per-frame form; keep `HUD_CTX_MINIGAME_SHOOTING` as the second candidate. Neither source proves that the `RETICLE` slot contains only the center dot and not the scope crosshair — that remains the key M2 visual check.

## Effect (hiding) — NOT implemented (M1 gate)

| Candidate | Hash | Status |
|---|---|---|
| `HUD::_ENABLE_HUD_CONTEXT_THIS_FRAME(Hash)` | `0xC9CAEAEEC1256E54` | SIG-OK (SDK `UI::_0xC9CAEAEEC1256E54(Any)`, NDB `void(Hash component)`). **Not called.** Absent from the M1 binary. |
| Context `HUD_CTX_MINIGAME_SHOOTING` | JOAAT `0xB32DA298` | Hash computed locally and confirmed by [Discoveries]. M2 hypothesis [R7]; unused by story-mode scripts (see above). |
| Context `HUD_CTX_FIREFIGHT_CUTSCENE` | JOAAT `0x675A0CCC` | Hash confirmed by [Discoveries]. M2 hypothesis; used by Rockstar in story missions (see above). |
| `_ENABLE_HUD_CONTEXT` / `_DISABLE_HUD_CONTEXT` | `0x4CC5F2FC1332577F` / `0x8BC7C1F929D07BF3` | Rejected for the main solution (persistent), SPEC §4.2. |

## Signals M1 had to clarify — answers from run 1

1. `_IS_PLAYER_IN_SCOPE`: 1 with weapon scopes (Lancaster, Rolling Block) and **binoculars**; 0 with camera, bow, iron sights, first person and unarmed. Rises 0.2–0.3 s before the scope camera; drops on the same frame on exit. → guards `optic` and `SCOPE = inscope AND fpaim` (`src/signal_rules.h`).
2. Weapon wheel: `wheelsel` ≠ 0 only while the wheel is open; `inscope` does **not** drop when the wheel opens. → guard `wheel`.
3. Yes: `_IS_SPECIAL_ABILITY_ACTIVE` = Dead Eye, `_IS_SECONDARY_…` = Eagle Eye.
4. Yes: both 0 throughout story mode.
5. `ctrl` = 0 during the load fade-in; cutscenes/dialogues not tested yet; the wheel does not change `ctrl`.

Run 2 answered the Dead Eye question: inside the scope, `_IS_PLAYER_IN_SCOPE` and `fpaim` both stay 1 and the scope camera is kept (FOV 19.46) for the whole Dead Eye; `_IS_SPECIAL_ABILITY_ACTIVE` = 1 at the same time. The item wheel also makes `_HUD_GET_INVENTORY_WHEEL_CURRENTLY_HIGHLIGHTED` non-zero.

Still open: whether `wheelsel` changes on the very frame the wheel appears (one-frame lag would matter only once an effect exists — check visually in M2).
