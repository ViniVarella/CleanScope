# CleanScope — Evidência de natives

Atualizado em 27/11/2026 (M1). **Nenhum native foi executado no RDR2 pelo agente.** Os status abaixo referem-se só a nome/hash/assinatura; o comportamento depende da validação in-game (VALIDATION.md).

## Fontes

- **[SDK]** `sdk/inc/natives.h` local — Script Hook RDR2 SDK v1.0.1207.73 (hash e número de argumentos).
- **[NDB]** alloc8or RDR3 NativeDB, `natives.json` (https://github.com/alloc8or/rdr3-nativedb-data), baixado em 27/11/2026 e consultado localmente (nome, namespace, tipos, comentários).
- **[Sample]** `sdk/samples/Pools/script.cpp` (uso oficial de `PLAYER_ID`, `PLAYER_PED_ID`, `DOES_ENTITY_EXIST`, `IS_PLAYER_CONTROL_ON` como guarda de cutscene).
- Referências da SPEC [R3–R7] — fontes de descoberta, não contrato.

Status: **SIG-OK** = hash e aridade no SDK + nome/assinatura na NDB · **NDB-ONLY** = ausente do SDK local · **IN-GAME PENDENTE** = semântica não comprovada.

## Natives usados no build M1 (somente leitura)

| Native (NDB) | Hash | Nome no SDK | Assinatura NDB | Status | Uso no M1 |
|---|---|---|---|---|---|
| `PLAYER::_IS_PLAYER_IN_SCOPE` | `0x04D7F33640662FA2` | `PLAYER::_0x04D7F33640662FA2(Any)` → BOOL | `BOOL(Player)` | SIG-OK · IN-GAME PENDENTE | **Sinal primário** `SCOPE` |
| `PLAYER::_IS_SPECIAL_ABILITY_ACTIVE` | `0xB16223CB7DA965F0` | `_0xB16223CB7DA965F0(Any)` | `BOOL(Player)` | SIG-OK · PENDENTE (Dead Eye vs Eagle Eye) | `deadeye` |
| `PLAYER::_IS_SECONDARY_SPECIAL_ABILITY_ACTIVE` | `0x45AB66D02B601FA7` | `_0x45AB66D02B601FA7(Any)` | `BOOL(Player)` | SIG-OK · PENDENTE (hipótese: Eagle Eye) | `eagle` |
| `CAM::IS_FIRST_PERSON_AIM_CAM_ACTIVE` | `0xF63134C54B6EC212` | mesmo nome | `BOOL()` | SIG-OK | telemetria `fpaim` |
| `CAM::_IS_IN_FULL_FIRST_PERSON_MODE` | `0xD1BA66940E94C547` | `_0xD1BA66940E94C547()` → Any | `BOOL()` | SIG-OK | telemetria `fullfp` |
| `CAM::GET_FIRST_PERSON_AIM_CAM_ZOOM_FACTOR` | `0xB4132CA1B0EE1365` | `_GET_GAMEPLAY_CAM_ZOOM()` → float | `float()` | SIG-OK (nome diverge) | telemetria `zoom` |
| `CAM::GET_FINAL_RENDERED_CAM_FOV` | `0x04AF77971E508F6A` | `_0x04AF77971E508F6A()` → float | `float()` | SIG-OK | telemetria `fov` |
| `CAM::IS_GAMEPLAY_CAM_RENDERING` | `0x8660EA714834E412` | mesmo | `BOOL()` | SIG-OK | telemetria `gcam` |
| `PLAYER::IS_PLAYER_FREE_AIMING` | `0x936F967D4BE1CE9D` | mesmo | `BOOL(Player)` | SIG-OK | telemetria `freeaim` |
| `HUD::_HUD_GET_INVENTORY_WHEEL_CURRENTLY_HIGHLIGHTED` | `0x9C409BBC492CB5B1` | `UI::_0x9C409BBC492CB5B1()` → Any | `Hash()`; NDB: "só funciona com a roda aberta" | SIG-OK · PENDENTE | telemetria `wheelsel` (candidato a sinal de roda) |
| `WEAPON::GET_CURRENT_PED_WEAPON` | `0x3A87E44BB9A01D54` | `(Ped, Hash*, BOOL, Any, BOOL)` | `(Ped, Hash*, BOOL p2, int attachPoint, BOOL p4)` | SIG-OK; `p2`/`p4` sem semântica documentada | telemetria `weapon`; chamado com `TRUE, 0 (HAND_PRIMARY), FALSE` |
| `NETWORK::NETWORK_IS_GAME_IN_PROGRESS` | `0x10FAB35428CCC9D7` | mesmo | `BOOL()` | SIG-OK · PENDENTE em modo história | `story` (com o seguinte) |
| `NETWORK::NETWORK_IS_SESSION_STARTED` | `0x9DE624D2FC4B603F` | mesmo | `BOOL()` | SIG-OK · PENDENTE | `story` |
| `DLC::GET_IS_LOADING_SCREEN_ACTIVE` | `0x71D4BF5890659B0C` | `DLC2::` mesmo nome | `BOOL()` | SIG-OK | `load` |
| `CAM::IS_SCREEN_FADED_OUT` | `0xF5472C80DF2FF847` | mesmo | `BOOL()` | SIG-OK | `faded` |
| `CAM::IS_SCREEN_FADING_OUT` / `IS_SCREEN_FADING_IN` | `0x02F39BEFE7B88D00` / `0x0CECCC63FFA2EF24` | mesmos | `BOOL()` | SIG-OK | `fading` |
| `HUD::IS_PAUSE_MENU_ACTIVE` | `0x535384D6067BA42E` | `UI::` mesmo nome | `BOOL()` (NDB: pausa/frontend/Social Club) | SIG-OK | `pause` |
| `PLAYER::PLAYER_ID` / `PLAYER_PED_ID` | `0x217E9DC48139933D` / `0x096275889B8E0EE0` | mesmos | `Player()` / `Ped()` | SIG-OK + Sample | guardas |
| `ENTITY::DOES_ENTITY_EXIST` | `0xD42BD6EB2E0F1677` | mesmo | `BOOL(Entity)` | SIG-OK + Sample | `pvalid` |
| `PLAYER::IS_PLAYER_PLAYING` | `0xBFFB35986CAAE58C` | mesmo | `BOOL(Player)` (NDB: ped existe, vivo, não preso) | SIG-OK | `pvalid` |
| `ENTITY::IS_ENTITY_DEAD` | `0x7D5B1F88E7504BBA` | mesmo | `BOOL(Entity)` | SIG-OK | `dead` |
| `PLAYER::IS_PLAYER_CONTROL_ON` | `0x7964097FCE4C244B` | mesmo | `BOOL(Player)` | SIG-OK + Sample ("not in a cutscene") | `ctrl` (proxy de cutscene/perda de controle) |

API do loader (não natives): `scriptRegister`, `scriptUnregister`, `scriptWait` (`WAIT`), `getGameVersion` — `main.h` + exports da import lib.

## Ordem de consulta (guardas)

1. Sessão (`NETWORK_*`). Se não for história → nada mais é consultado.
2. Loading/fade/pausa. Se loading ativo (ou desconhecido) → para.
3. Player/ped. Se o ped não existe, o player não está jogando ou está morto → para.
4. Somente então: scope, Dead Eye/Eagle Eye, câmera, arma e roda.

## Considerados e não usados no M1

| Native | Motivo |
|---|---|
| `CAM::IS_AIM_CAM_ACTIVE` `0x698F456FB909E077` | NDB-ONLY: ausente do header SDK 1207 (que lista natives sem nome por hash). Pode não existir em builds antigos do runtime; auxiliar, não necessário. Reavaliar com o runtime instalado. |
| `UIAPPS::IS_UIAPP_ACTIVE_BY_HASH` `0x25B7A0206BDFAC76` | Assinatura OK, mas não há evidência de que a roda de armas seja um “uiapp” nem do nome/hash correto. Não chutar parâmetros. |
| Natives de cutscene dedicados (`IS_CUTSCENE_ACTIVE` etc.) | Não encontrados na NDB com assinatura confirmada; `IS_PLAYER_CONTROL_ON` (usado pelo sample oficial) cobre o caso por ora. |

## Efeito (ocultação) — NÃO implementado (gate M1)

| Candidato | Hash | Status |
|---|---|---|
| `HUD::_ENABLE_HUD_CONTEXT_THIS_FRAME(Hash)` | `0xC9CAEAEEC1256E54` | SIG-OK (SDK `UI::_0xC9CAEAEEC1256E54(Any)`, NDB `void(Hash component)`). **Não chamado.** Ausente do binário M1. |
| Contexto `HUD_CTX_MINIGAME_SHOOTING` | JOAAT `0xB32DA298` | Hash calculado localmente (JOAAT conferido com `WEAPON_UNARMED = 0xA2719263`). Hipótese M2 [R7]. |
| Contexto `HUD_CTX_FIREFIGHT_CUTSCENE` | JOAAT `0x675A0CCC` | Hipótese M2 secundária. |
| `_ENABLE_HUD_CONTEXT` / `_DISABLE_HUD_CONTEXT` | `0x4CC5F2FC1332577F` / `0x8BC7C1F929D07BF3` | Rejeitados para a solução principal (persistentes), SPEC §4.2. |

## Sinais que o M1 precisa esclarecer

1. `_IS_PLAYER_IN_SCOPE`: 1 só com luneta de arma? E com binóculos/câmera/arco/mira de ferro/primeira pessoa? Latência nas transições?
2. Roda de armas: `wheelsel` ≠ 0 somente com a roda aberta? `SCOPE` cai para 0 ao abrir a roda?
3. `_IS_SPECIAL_ABILITY_ACTIVE` = Dead Eye e `_IS_SECONDARY_…` = Eagle Eye?
4. `NETWORK_IS_GAME_IN_PROGRESS`/`SESSION_STARTED` = 0 no modo história (senão o detector de sessão precisa de outro sinal).
5. `ctrl` = 0 em cutscenes, diálogos e roda?
