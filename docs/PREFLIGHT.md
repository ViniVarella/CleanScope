# CleanScope — Preflight (Etapa 0 / M0)

**Data:** 27/11/2026 · **Executado por:** Claude Code (Opus 5.5) no workspace local · **Spec:** SPEC.md v1.0

Legenda: `PASS` verificado localmente · `FAIL` verificado e com problema · `NOT RUN` não executado · `BLOCKED` impedido por dependência externa.

## 1. Resultado por item

| # | Item | Evidência observada | Status | Ação corretiva |
|---|---|---|---|---|
| 1 | Raiz do projeto | `<CLionProjects>\CleanScope`; contém `SPEC.md` (27 720 B) e `PROMPT_CLAUDE_CODE.md` (15 134 B), lidos integralmente | PASS | Prompt movido para `docs/PROMPT_CLAUDE_CODE.md` na organização de 27/11/2026 |
| 2 | Template CLion | `CMakeLists.txt` (`cmake_minimum_required(VERSION 4.4)`, C++17, `add_library(CleanScope SHARED library.cpp)`), `library.cpp`/`library.h` (hello world) | PASS | `CMakeLists.txt` reescrito conforme SPEC §7. `library.cpp/.h` removidos em 27/11/2026, a pedido do usuário (código morto, fora do build) |
| 3 | Duplicações / configs locais | `.idea/` (CLion), `cmake-build-debug/` (cache do CLion, com `CleanScope.dll` do template). Nenhum diretório duplicado | PASS | Ambos ignorados pelo Git; cache do CLion não foi alterado |
| 4 | Git | `git version 2.55.0.windows.3`; antes: `fatal: not a git repository` (sem repositório pai) | PASS (corrigido) | `git init` executado; toplevel = raiz do CleanScope; branch `master`, **sem commits** (aguarda autorização) |
| 5 | `.gitignore` | `git check-ignore -v` confirma: `sdk/`, `build/`, `build-*/`, `cmake-build-*/`, `.idea/`, `*.asi`, `*.log` ignorados; `git ls-files` = 0 (nada rastreado) | PASS (criado) | — |
| 6 | SDK Script Hook RDR2 | `sdk/` extraído sem diretório intermediário: `inc/{main.h,natives.h,nativeCaller.h,types.h,enums.h}`, `lib/ScriptHookRDR2.lib`, `samples/{NativeTrainer,Pools}`, `readme.txt` (**SDK v1.0.1207.73**, 2019) | PASS | `SCRIPT_HOOK_RDR2_SDK` padrão = `${CMAKE_SOURCE_DIR}/sdk` (relativo, sem caminho pessoal) |
| 7 | Arquitetura da import lib | `dumpbin /headers sdk\lib\ScriptHookRDR2.lib` → `8664 machine (x64)`; exports conferem com `main.h` (`scriptRegister`, `scriptUnregister`, `scriptWait`, `nativeInit/Push64/Call`, `getGameVersion`, …) | PASS | — |
| 8 | Licença do SDK | `readme.txt`: redistribuição do arquivo proibida; uso apenas para scripts offline; não redistribuir `ScriptHookRDR2.dll`. Sem arquivo LICENSE separado | PASS (registrado) | SDK fora do Git e do pacote |
| 9 | Lifecycle do sample | `samples/Pools/main.cpp`: `DllMain` → `scriptRegister(hInstance, ScriptMain)` / `scriptUnregister(hInstance)`; loop `update(); WAIT(0);`. vcxproj: x64, `.asi`, `/MT` | PASS | Padrão reproduzido em `src/entry.cpp` (sem keyboard handler) |
| 10 | Windows x64 | Windows 11 Pro 10.0.26300; `Is64BitOperatingSystem = True` | PASS | — |
| 11 | MSVC | `vswhere`: **Ferramentas de Build do VS 2026** 18.12.12412.261 em `C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools`; MSVC 14.52.37025; `cl` 19.52.37029 Hostx64/x64. (Também existe VS Community 2022 17.14 — **não** usado) | PASS | `cl.exe` não está no PATH do terminal; ambiente obtido com `vcvars64.bat` do BuildTools 18 por processo, sem alterar variáveis globais |
| 12 | Windows SDK | `Windows Kits\10\Include\10.0.26100.0` | PASS | — |
| 13 | CMake / Ninja | Do CLion 2026.3.0.2: CMake **4.4.2**, Ninja **1.13.2** (não estão no PATH) | PASS | Usados pelo caminho do CLion |
| 14 | Baseline do template | Build Release em diretório temporário separado: `[2/2] Linking CXX shared library CleanScope.dll`; `dumpbin /headers` → `8664 machine (x64)` | PASS | — |
| 15 | Toolchain do CLion | `cmake-build-debug/CMakeCache.txt`: `cl.exe` do BuildTools 18 Hostx64/x64, gerador Ninja, Debug — **MSVC, não MinGW** | PASS | — |
| 16 | Testes sem SDK (M0) | `build-tests` (`CLEANSCOPE_BUILD_PLUGIN=OFF`, Release): `63 checks, 0 failures`; `100% tests passed out of 1` | PASS | — |
| 17 | Build do plugin | `build` (Release, `/W4 /WX`): `Linking CXX shared library CleanScope.asi`; também Debug em diretório temporário | PASS | — |
| 18 | Binário | `File Type: DLL`, `8664 machine (x64)`; dependências: `ScriptHookRDR2.dll`, `VERSION.dll`, `KERNEL32.dll` (sem runtime VC++: CRT estático) | PASS | — |
| 19 | Runtime instalado no jogo (RDR2.exe, ScriptHookRDR2.dll, loader, enRAGE) | Caminho do jogo não informado | NOT RUN | O próprio `CleanScope.log` registra `host_exe_version` e `scripthook_version` na primeira execução |
| 20 | Testes in-game (M1) | Executados pelo usuário | NOT RUN | Ver `docs/VALIDATION.md` |

## 2. Bloqueadores e avisos

**Bloqueadores reais:** nenhum para M0/M1 local.

**Avisos:**

- **SDK antigo (1.0.1207.73, 2019).** Vários natives aparecem só como hash (`_0x…`) e `CAM::IS_AIM_CAM_ACTIVE` (`0x698F456FB909E077`) **não existe** no header. A ABI do loader (exports) é estável, mas o runtime instalado precisa ser compatível com a versão atual do jogo — conferir `scripthook_version` no log.
- `getGameVersion()` do SDK só conhece builds 1207.x; em builds novos espera-se `-1` (`VER_UNK`). É apenas registrado, não usado na decisão.
- `vcvars64.bat` imprime “`vswhere.exe` não é reconhecido” (o instalador não está no PATH); inofensivo, o ambiente x64 é configurado corretamente.
- `cmake_minimum_required` reduzido de 4.4 para 3.24 (SPEC §7); o CMake efetivo continua 4.4.2.
- O cache `cmake-build-debug` do CLion contém o template antigo; ao abrir o projeto o CLion reconfigura automaticamente. Para Release, criar um perfil Release no CLion (ver README).

## 3. Comandos executados (resumo)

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

Verificação extra: varredura dos bytes de `CleanScope.asi` — hashes `0xC9CAEAEEC1256E54` (`_ENABLE_HUD_CONTEXT_THIS_FRAME`), `0x4CC5F2FC1332577F` e `0x8BC7C1F929D07BF3` **ausentes**; `0x04D7F33640662FA2` (`_IS_PLAYER_IN_SCOPE`) presente. Ou seja, o binário M1 não contém nenhum native de alteração de HUD.

## 4. Gate M0

- Build de testes: **PASS**.
- Build do plugin (SDK e toolchain presentes): **PASS**.
- Baseline do jogo: **NOT RUN** (usuário).
