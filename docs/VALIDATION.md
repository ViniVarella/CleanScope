# CleanScope — Validação

## Build atual

| Campo | Valor |
|---|---|
| Versão | 0.1.0 — **M1 diagnóstico** (somente leitura; nenhum efeito de HUD compilado) |
| Artefato | `build/CleanScope.asi` (Release x64, CRT estático) |
| SHA-256 | `8ABE793B491C9322D358D4AFB56C116A8FEA4AAA300C7A07C1946B764EECE2B4` (build de 27/11/2026 pós-revisão Clean Code; muda a cada relink, pois o link do MSVC grava timestamp) |
| Toolchain | MSVC 19.52.37029 (BuildTools 2026), CMake 4.4.2, Ninja 1.13.2, SDK Script Hook RDR2 1.0.1207.73 |
| Jogo / runtime | **a preencher** — copiar `host_exe_version` e `scripthook_version` das 2 primeiras linhas de `CleanScope.log` |
| Outros mods | **a preencher** (enRAGE, versão do ASI loader, …) |

## Testes automatizados

| Data | Config | Resultado |
|---|---|---|
| 27/11/2026 | `build-tests`, Release, sem SDK | `63 checks, 0 failures` — PASS |
| 27/11/2026 | `build`, Release, com SDK | PASS |
| 27/11/2026 | Debug, com SDK (dir. temporário) | PASS |
| 27/11/2026 (auditoria) | `build` e `build-tests`, Release | `78 checks, 0 failures` — PASS |
| 27/11/2026 (revisão Clean Code) | `build` e `build-tests`, Release | `444 checks, 0 failures` — PASS (33 testes; inclui limites do `TickTimer`/limitador, layout do log e unicidade da tabela de campos) |

Testes unitários não comprovam o comportamento dos natives.

## Auditoria de qualidade (27/11/2026)

| Ferramenta | Configuração | Resultado |
|---|---|---|
| clang-tidy (bundled CLion 2026.3) | `.clang-tidy` do repositório (bugprone, cppcoreguidelines, modernize, performance, readability, misc; exclusões justificadas no arquivo) | 183 avisos no perfil amplo inicial → **0** após correções |
| Semgrep 1.187.0 (CLI; MCP exige config `auto` com telemetria, que está desligada) | `p/c`, `p/default`, `p/gitleaks`, `--metrics=off` | **0 achados, 0 erros** (antes e depois) |
| Inspeções CLion (MCP `get_file_problems`) | padrão da IDE | 0 problemas |
| Context7 — CMake (`/websites/cmake_cmake_help`) | `IMPORTED_IMPLIB`, `SYSTEM` includes, `CMAKE_MSVC_RUNTIME_LIBRARY` | Corrigido: `IMPORTED_LOCATION` apontava para a `.lib` (deve ser a `.dll`, opcional no Windows) e includes do SDK agora via `target_include_directories(SYSTEM INTERFACE)`; `/external:W0` manual removido (CMake já injeta) |
| Context7 — MSVC (`/microsoftdocs/cpp-docs`) | `DllMain` | Conforme: só `scriptRegister`/`scriptUnregister`; nenhum I/O ou native |
| Context7 — Script Hook RDR2 | — | **Não indexado** (só Script Hook V/GTA V, proibido pela SPEC). Fonte continua: SDK local + NativeDB |

### Revisão Clean Code (MCP `clean-code`, princípios de R. C. Martin)

Sem mudança de comportamento: mesma ordem de chamadas a natives, mesmo formato de log, mesmas decisões (testes e varredura do binário confirmam).

| Princípio | Antes | Depois |
|---|---|---|
| Do One Thing / One Level of Abstraction | `read_guarded_snapshot` com ~60 linhas (sessão, UI, player, câmera, telemetria) | `SnapshotReader`: `read_session` → `read_ui_state` → `read_player_state` → `read_scope_and_abilities` → `read_telemetry`, com guardas como consultas |
| Keep Functions Small | `decide` com 20 guardas em sequência | grupos `build_block`/`world_block`/`player_block`/`scope_block`/`dead_eye_block` |
| DRY | lista de campos repetida em `discrete_state_changed` e `format_state_line` | tabela única `tri_fields()` usada pelos dois (teste garante cobertura e unicidade) |
| Minimize Function Arguments | `format_state_line` com 8 parâmetros (2 de saída) | `format_state_line(const StateLine&) -> LogLine`; `TickStamp` agrupa tempo/frame |
| Command-Query Separation | `admit_line` respondia e escrevia o resumo | `LineRateLimiter` (contabilidade pura) + escrita explícita no `StateChangeLogger` |
| SRP | `DiagnosticSession` (mudanças + limitador + PERF) | `StateChangeLogger`, `LineRateLimiter`, `PerfReporter` |
| Searchable / Intention-Revealing Names | `b()`, argumentos `TRUE, 0, FALSE` | `to_tri()`, `kCurrentWeaponP2`, `kAttachPointHandPrimary`, `kCurrentWeaponP4` |
| Readable Tests / Boundary Conditions | testes com vários conceitos | 33 testes nomeados por comportamento; limites de janela (1 s), bucket 500 µs, valor negativo, vazio |
| Remove Dead Code | `library.cpp/.h` do template | removidos a pedido do usuário |

Princípios avaliados e não aplicados, com motivo: *Prefer Exceptions to Error Codes* (falha de log é silenciosa por requisito NFR-05/06 — o jogo não pode ser afetado); prefixo `tel_` mantido (agrupamento semântico, não codificação de tipo).

A refatoração introduziu um `snprintf` com formato não literal (`clang-diagnostic-format-security`), detectado pelo clang-tidy e corrigido antes da entrega. Resultado final: clang-tidy 0, inspeções CLion 0, `/W4 /WX` limpo.

## Roteiro M1 (diagnóstico) — executado pelo usuário

**Instalação:** jogo fechado → retirar o `WeaponScope.asi` antigo (e o complemento LML de retículo, se houver) → copiar `build/CleanScope.asi` para a pasta do `RDR2.exe` → abrir **somente modo história**. O mod não muda nada visualmente; ele apenas gera `CleanScope.log` ao lado do `.asi` (sobrescrito a cada sessão, máx. 2 MiB).

**Como registrar:** anote a hora aproximada / ordem de cada ação. Faça uma pausa de ~2 s parado entre ações para separar os blocos no log. Para cada passo, anote o que viu na tela (ponto central visível? cruz visível?).

| ID | Ação | O que observar no log | Resultado |
|---|---|---|---|
| D01 | Carregar save, andar, sacar/guardar arma | `story=1`, `pvalid=1`, `ctrl=1`, `SCOPE=0`; `weapon` muda | NOT RUN |
| D02 | Revólver: mirar em 3ª pessoa e soltar | `freeaim` 1/0, `SCOPE=0` | NOT RUN |
| D03 | Primeira pessoa / mira de ferro sem luneta: mirar | `fpaim`/`fullfp`, `SCOPE=0` | NOT RUN |
| D04 | Rifle com luneta alternável: mirar normal → luneta → normal, **sem soltar a mira**; repetir 3× | `SCOPE_ENTER`/`SCOPE_EXIT` exatamente nas trocas | NOT RUN |
| D05 | Rifle de precisão (Rolling Block/Carcano, se houver): mirar, mudar zoom, soltar | `SCOPE=1` durante toda a luneta; `zoom`/`fov` | NOT RUN |
| D06 | Binóculos; câmera fotográfica (se houver); arco | Esperado `SCOPE=0`. Se `SCOPE=1`, anotar — é crítico | NOT RUN |
| D07 | Na luneta, abrir a roda de armas, trocar de arma, fechar; depois abrir/fechar sem trocar | `wheelsel`, `SCOPE`, `ctrl` ao abrir/fechar | NOT RUN |
| D08 | Troca rápida de arma (sem roda) estando na luneta | sequência de `SCOPE`/`weapon` | NOT RUN |
| D09 | Dead Eye fora da luneta; depois Dead Eye dentro da luneta, marcar e atirar; sair | `deadeye` e `SCOPE` | NOT RUN |
| D10 | Eagle Eye | `eagle`=1? `deadeye`=0? | NOT RUN |
| D11 | Pausa/mapa; cutscene/diálogo; viagem rápida ou morte/reload | `pause`, `ctrl`, `faded`, `fading`, `load` | NOT RUN |
| D12 | Teclado/mouse e controle (repetir D04 com o outro dispositivo) | mesma sequência | NOT RUN |
| D13 | ~10 min jogando normalmente com enRAGE | nenhuma regressão visual; linhas `PERF` (p95) | NOT RUN |

**Envie:** `CleanScope.log` + a lista de ações na ordem + observações visuais (e capturas se possível).

### Gate M1

Detecção consistente (`SCOPE=1` só com luneta de arma, entrada/saída imediatas, roda/binóculos identificáveis) e nenhuma regressão com enRAGE. **Até lá o backend de ocultação não é implementado** (CMake recusa `CLEANSCOPE_ENABLE_EXPERIMENTAL_HUD=ON`).

## Referência para ler o log

Formato: `TAG t=<s> f=<frame> story load faded fading pause | pvalid dead ctrl | SCOPE wheel optic deadeye eagle | fpaim fullfp freeaim gcam ngame nsess weapon wheelsel zoom fov | action reason shadow`

- `TAG`: `STATE`, `SCOPE_ENTER`, `SCOPE_EXIT`. Uma linha por mudança de estado discreto (zoom/FOV aparecem mas não geram linhas). Máx. 40 linhas/s (excedente contado em “suppressed”).
- `?` = desconhecido/não consultado (p.ex. scope não é consultado com o player inválido).
- `wheel` e `optic` ficam `?` no M1 de propósito: ainda não há sinal validado.
- `action` é sempre `none` no M1. `shadow` = motivo pelo qual a política bloquearia mesmo com um backend validado (ex.: `weapon_wheel` enquanto a roda não tiver sinal validado).
- `PERF` a cada 60 s: tempo por tick (leitura + decisão + log) — p50/p95/p99/máx em µs (meta NFR-03: p95 < 100 µs).

Hashes de referência (JOAAT de nomes comunitários; confirmar pelo log):

| Nome | Hash |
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

## Matriz de release (SPEC §9.2)

T01–T17: **NOT RUN** (dependem de M2). Nenhum PASS sem evidência.
