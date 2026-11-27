# CleanScope

Mod ASI para Red Dead Redemption 2 (PC, modo história) cujo objetivo é ocultar **somente** o ponto central redundante do HUD enquanto o jogador olha pela luneta de uma arma, preservando a cruz da luneta e todo o resto. A especificação completa (fonte de verdade) está em [SPEC.md](SPEC.md).

> **Estado atual: M1 — build de diagnóstico.** O plugin apenas observa o jogo e grava `CleanScope.log`. Ele **não altera** HUD, controles, câmera ou armas. A ocultação só será desenvolvida depois que a detecção da luneta for validada no jogo.

## Requisitos

- Windows x64; RDR2 PC com Script Hook RDR2 e ASI loader já instalados (não fornecidos aqui).
- Para compilar: Visual Studio Build Tools (MSVC x64) + Windows SDK, CMake ≥ 3.24, Ninja (os do CLion servem).
- SDK oficial do Script Hook RDR2 (https://www.dev-c.com/rdr2/scripthookrdr2/) extraído em `sdk/` (contendo `inc/` e `lib/ScriptHookRDR2.lib`) ou em outro lugar indicado por `SCRIPT_HOOK_RDR2_SDK`. O SDK não pode ser redistribuído e está no `.gitignore`.

## Opções CMake

| Opção | Padrão | Função |
|---|---|---|
| `SCRIPT_HOOK_RDR2_SDK` | `<projeto>/sdk` | Raiz do SDK |
| `CLEANSCOPE_BUILD_PLUGIN` | ON no Windows | Compila `CleanScope.asi` |
| `CLEANSCOPE_BUILD_TESTS` | ON | Testes da política (sem SDK/jogo) |
| `CLEANSCOPE_DIAGNOSTICS` | ON | Log de diagnóstico (somente protótipos) |
| `CLEANSCOPE_ENABLE_EXPERIMENTAL_HUD` | OFF | Bloqueado até o gate M1 (configuração falha se ON) |

## Build

### CLion

Settings > Build, Execution, Deployment > Toolchains: **Visual Studio** (Build Tools 2026), arquitetura **amd64**. Em CMake, crie um perfil **Release** (gerador Ninja). Se o SDK não estiver em `sdk/`, adicione `-DSCRIPT_HOOK_RDR2_SDK=<caminho>` às opções do CMake. Confirme na saída do CMake que o compilador é `MSVC` (não MinGW). Alvos: `CleanScope` (plugin) e `scope_policy_tests`.

### Linha de comando (Developer PowerShell / Prompt x64)

```bat
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Somente os testes, sem SDK:

```bat
cmake -S . -B build-tests -G Ninja -DCMAKE_BUILD_TYPE=Release -DCLEANSCOPE_BUILD_PLUGIN=OFF
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

Verificar o binário: `dumpbin /headers build\CleanScope.asi` (esperado `8664 machine (x64)`, `DLL`) e `dumpbin /dependents build\CleanScope.asi` (esperado só `ScriptHookRDR2.dll`, `VERSION.dll`, `KERNEL32.dll`; o runtime VC++ é estático, não há redistribuível necessário).

## Instalação (manual)

1. Feche o jogo. Desative o `WeaponScope.asi` antigo (Scope and Reticle Upgrades) e, se houver, o complemento LML de retículo. Não remova outros mods nem o loader.
2. Copie **apenas** `CleanScope.asi` para a pasta do `RDR2.exe`.
3. Abra somente o modo história. O log `CleanScope.log` é criado ao lado do `.asi` e sobrescrito a cada sessão (máx. 2 MiB).

## Rollback

Feche o jogo, apague `CleanScope.asi` e `CleanScope.log`, inicie novamente. Nenhum save, configuração ou arquivo do jogo é alterado pelo mod.

## Estrutura

```
src/scope_policy.*   decisão pura (sem SDK), estado tri-valorado com "desconhecido"
src/game_bridge.*    único ponto que chama natives (SnapshotReader; somente leitura no M1)
src/diagnostics.*    StateChangeLogger (log por mudança, LineRateLimiter) e PerfReporter
src/entry.cpp        DllMain/ScriptMain no padrão dos samples do SDK
tests/               CTest da política e do diagnóstico
docs/                PREFLIGHT, NATIVE_EVIDENCE, VALIDATION, PROMPT_CLAUDE_CODE (prompt da sessão)
.clang-tidy          perfil de qualidade (CLion usa automaticamente)
```

Análise estática: o CLion aplica o `.clang-tidy` do repositório. Pela linha de comando: `clang-tidy -p <build com CMAKE_EXPORT_COMPILE_COMMANDS=ON> src/*.cpp tests/*.cpp`.

## Limitações conhecidas

- Sem efeito visual ainda (M1). Requisitos FR-02/FR-05 pendentes.
- Roda de armas e binóculos/câmera ainda não têm sinal validado; a política bloqueia qualquer mutação enquanto forem desconhecidos.
- Apenas modo história. Não use em Red Dead Online/RedM.

## Licença

Código próprio sob a licença MIT — veja [LICENSE](LICENSE). O SDK e o runtime do Script Hook RDR2 pertencem aos seus autores, têm licença própria (redistribuição proibida) e **não** fazem parte deste repositório: baixe o SDK no site oficial e extraia em `sdk/`.
