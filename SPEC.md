# CleanScope — Especificação técnica

**Versão da spec:** 1.0 | **Data:** 27/11/2026 | **Status:** proposta; implementação e validação in-game pendentes

## 1. Objetivo

Criar um mod nativo, minimalista e independente para Red Dead Redemption 2 (PC, Windows, modo história), que remova exclusivamente o ponto central adicional do HUD enquanto o jogador estiver efetivamente olhando pela luneta de uma arma. A cruz original da luneta deve permanecer intacta. Fora da luneta, o jogo deve se comportar exatamente como antes.

O problema a resolver é visual, não balístico. Não alterar a precisão, dispersão, recuo, dano, assistência de mira, controles, animações, armas ou câmera.

### 1.1 Contexto e regressão conhecida

O usuário testou Scope and Reticle Upgrades, com `DisableReticleInScope=1` e `EnableScopeToggle=0`, e observou desaparecimento de outros pontos de mira e falhas intermitentes ao selecionar armas pela roda. Existem relatos semelhantes na página do mod [R1]. A causa técnica exata não é conhecida. CleanScope será uma implementação independente; não reutilizar, descompilar ou redistribuir o binário, código ou assets do mod anterior.

O usuário já tem Script Hook RDR2, ASI loader e enRAGE funcionando. O ambiente escolhido é CLion + MSVC x64 + CMake, com auxílio de Claude Code (ou Codex).

## 2. Contrato funcional

| ID | Requisito obrigatório |
|---|---|
| FR-01 | Detectar o uso efetivo da luneta de arma, não apenas arma equipada, zoom, primeira pessoa ou botão de mira pressionado. |
| FR-02 | Durante a visão pela luneta, ocultar o ponto central redundante, mantendo a cruz, máscara, zoom e todas as outras informações originais. |
| FR-03 | Ao deixar a luneta, cessar a intervenção no primeiro frame elegível; preservar a mira convencional, seu tamanho, cor, animação, sway e comportamento originais. |
| FR-04 | Preservar roda de armas, roda de itens, inventário, troca e saque de armas, minimapa, munição, prompts, notificações, legendas e menus. |
| FR-05 | Preservar Dead Eye, incluindo marcações, indicadores e feedback originais. Fora da luneta, nenhuma alteração. Dentro da luneta, remover apenas o ponto redundante se for possível isolá-lo sem perder outros elementos. |
| FR-06 | Não atuar com binóculos, câmera fotográfica, mira de ferro, arco ou outros estados sem luneta de arma. |
| FR-07 | Em carregamento, pausa, cutscene, morte, troca de arma, roda aberta, perda de controle ou estado não identificado, não intervir; nunca forçar a visibilidade de elementos que o jogo ocultou. |
| FR-08 | Funcionar automaticamente, com teclado/mouse e controle, sem exigir atalhos, menu ou configuração do usuário no release estável. |
| FR-09 | Respeitar as preferências de exibição do jogo, inclusive quando o retículo original estiver desativado. |
| FR-10 | Suportar somente modo história; não usar em Red Dead Online, RedM ou outros ambientes multiplayer. Não iniciar ações se a sessão não for reconhecidamente adequada. |

**Escopo excluído:** alternar a instalação física de lunetas; criar crosshair personalizado; redesenhar o HUD; configurar teclas; alterar saves; modificar configurações globais; substituir arquivos do jogo; instalar outro Script Hook, LML ou loader; funcionalidades de combate adicionais.

**Dead Eye:** se um mecanismo de ocultação remover marcações ou outros elementos, rejeitá-lo para esse estado. Um protótipo pode preservar todo o HUD original durante Dead Eye com luneta (fallback seguro), mas isso deve ser documentado como requisito FR-05/FR-02 ainda não resolvido, não como release completo.

## 3. Plataforma e dependências

- Windows x64, RDR2 PC modo história, versão efetivamente instalada pelo usuário (registrar a versão do executável, distribuição e runtime antes dos testes; não presumir o último build).
- C++17, MSVC x64 do Visual Studio Build Tools 2026, Windows 11 SDK, CMake, CLion. Ninja distribuído com CLion ou disponível no ambiente.
- SDK oficial do Script Hook RDR2 [R2], import library e headers fornecidos pelo usuário. Confirmar a estrutura real do SDK e os símbolos antes de configurar o build.
- Runtime do Script Hook e ASI loader já presentes no jogo; não trocar versões automaticamente. Se o runtime instalado for um fork, confirmar compatibilidade de ABI e do SDK.
- Sem dependências adicionais de runtime, LML, .NET, vcpkg, bibliotecas gráficas, overlays, injetores próprios ou acesso à rede.
- Código original sob MIT (decisão de projeto; confirmar antes de publicar). SDK, binários e assets de terceiros permanecem sob suas próprias licenças; não incluí-los no repositório ou pacote sem permissão.

## 4. Evidência técnica e estratégia de investigação

### 4.1 Natives para diagnóstico (referência, não contrato comprovado)

As bases comunitárias RDR3/RDR2 são fontes de descoberta, não documentação oficial de comportamento. Verificar nomes, hashes, tipos e quantidade de argumentos no SDK local e em duas referências independentes sempre que possível. Não importar headers inteiros de projetos aleatórios, não usar hashes de GTA V, não inventar wrappers.

| Native / hash RDR2 | Assinatura catalogada | Papel |
|---|---|---|
| `PLAYER::_IS_PLAYER_IN_SCOPE` / `0x04D7F33640662FA2` | `BOOL(Player player)` | Sinal primário candidato. Verificar em todos os estados, inclusive binóculos e transições. |
| `CAM::IS_AIM_CAM_ACTIVE` / `0x698F456FB909E077` | `BOOL()` | Sinal auxiliar; não suficiente isoladamente. |
| `CAM::IS_FIRST_PERSON_AIM_CAM_ACTIVE` / `0xF63134C54B6EC212` | `BOOL()` | Diagnóstico auxiliar; não confundir primeira pessoa normal com luneta. |
| `CAM::GET_FIRST_PERSON_AIM_CAM_ZOOM_FACTOR` / `0xB4132CA1B0EE1365` | `float()` (confirmar SDK/base) | Telemetria opcional; não usar limiar arbitrário para definir luneta. |
| `CAM::GET_FINAL_RENDERED_CAM_FOV` / `0x04AF77971E508F6A` | `float()` | Telemetria opcional; útil para investigar transições, não suficiente sozinho. |
| `PLAYER::_IS_SPECIAL_ABILITY_ACTIVE` / `0xB16223CB7DA965F0` | `BOOL(Player player)` | Candidato para identificar Dead Eye; validar e distinguir Eagle Eye. |

Referências [R3–R6]. Identificar também funções de leitura para sessão, player/ped válido, gameplay/cutscene/pausa, arma atual e roda de armas. Não assumir que o input da roda sozinho represente a roda aberta; teclado/controle remapeável, outras rodas e transições devem ser tratados. Usar um sinal confiável de estado de UI, ou um conjunto de sinais validado em jogo. Consultar funções de câmera apenas nos estados válidos e com assinaturas verificadas. Não utilizar tipos genéricos `Any` ou parâmetros desconhecidos por tentativa aleatória.

### 4.2 Ocultação seletiva — hipótese de menor risco

Investigar primeiro se há um native dedicado e comprovado para ocultar somente o ponto do HUD. Se não houver, avaliar **um contexto de HUD temporário**:

- `HUD::_ENABLE_HUD_CONTEXT_THIS_FRAME(Hash component)` — `0xC9CAEAEEC1256E54` [R6]. O nome sugere duração de um frame; comprovar a duração e os efeitos no jogo.
- A documentação comunitária [R7] lista `HUD_CTX_MINIGAME_SHOOTING` e `HUD_CTX_FIREFIGHT_CUTSCENE` com o slot `RETICLE` oculto, sem outros slots listados como modificados. São candidatos experimentais, não garantias de ocultação do ponto ou de ausência de efeitos internos. Dar prioridade ao primeiro; testar um por vez, em build experimental, com duração de um frame e somente em contexto de luneta confirmado. Verificar o hash do nome do contexto (JOAAT conforme convenção RDR2 documentada), não adivinhar constantes.
- `HUD::_ENABLE_HUD_CONTEXT` (`0x4CC5F2FC1332577F`, antigo `_HIDE_HUD_COMPONENT`) e `_DISABLE_HUD_CONTEXT` (`0x8BC7C1F929D07BF3`, antigo `_DISPLAY_HUD_COMPONENT`) são APIs de contexto, não comandos genéricos de esconder/mostrar um elemento por ID. Não utilizá-las para a solução principal; podem interferir em estados persistentes ou compartilhados.
- O contexto pode esconder a cruz da luneta, o feedback de mira ou outras informações. Nesse caso, rejeitar a estratégia. A listagem de slots não demonstra independência da cruz e do ponto.

**Proibido na implementação inicial:** `HIDE_HUD_AND_RADAR_THIS_FRAME`, desativação global de HUD/reticle, forçar HUD visível a cada frame, bloquear controles, trocar a câmera, substituir a mira vanilla por overlay, alterar `system.xml` ou opções do jogador, manipular endereços/offsets fixos, patch de memória, hooks de renderização, varrer hashes ou chamar natives desconhecidos. Não usar o mod antigo como dependência.

Se nenhum native/contexto isolado satisfizer os requisitos, registrar `BLOCKED` com evidências e manter o plugin em modo diagnóstico. Uma alternativa de pesquisa futura é investigar a camada do HUD `hud_reticle.gfx` e suas propriedades de renderização [R8]; isso não prova existir um sinal de luneta nessa camada. Exigiria revisão de arquitetura/licenças, compatibilidade e aprovação do usuário antes de introduzir LML, arquivos modificados ou hooks. Não improvisar fallback que esconda todo o HUD.

## 5. Arquitetura mínima

Separar o mínimo necessário para testar regras sem o jogo, mantendo a integração nativa em um único adaptador.

```text
CleanScope/
  SPEC.md                    # fonte de verdade
  README.md                  # setup, build, uso, rollback e limitações
  CMakeLists.txt
  CMakePresets.json          # opcional; não conter caminhos pessoais
  .gitignore
  src/
    entry.cpp                # DllMain e ScriptMain conforme SDK
    scope_policy.h           # estado e função pura de decisão
    scope_policy.cpp
    game_bridge.h            # snapshot, interface mínima de observação/efeito
    game_bridge.cpp          # natives e backend validado
    diagnostics.h/.cpp       # opcional; diagnóstico somente em builds de teste
  tests/
    scope_policy_tests.cpp   # CTest, sem SDK ou jogo
  docs/
    NATIVE_EVIDENCE.md       # referências e observações de cada native/contexto
    VALIDATION.md            # roteiro e resultados reais por build
  sdk/                      # fornecido localmente; ignorado pelo Git
  build/                    # ignorado pelo Git
```

Estrutura ilustrativa, não exige criar arquivos vazios nem camadas desnecessárias. `game_bridge` encapsula as chamadas do jogo; `scope_policy` não inclui headers do SDK. Tipos simples, C++ padrão, sem alocação por frame, sem singleton complexo, frameworks ou DI de propósito geral.

### 5.1 Integração e ciclo de vida

1. Reproduzir o padrão de registro/desregistro do sample oficial do SDK instalado (`scriptRegister`, `scriptUnregister`, `ScriptMain`, `WAIT(0)` ou equivalente verificado) [R2, R9]. Seguir as restrições do loader; não fazer I/O, criar threads de gameplay, inicializar COM ou chamar natives em `DllMain`.
2. Executar natives apenas no contexto de script previsto pelo runtime; uma iteração cooperativa por frame. Nunca loop de espera ocupado ou sleep bloqueante no thread do jogo.
3. Coletar snapshot a cada frame (checar contexto/validade antes de consultar player e arma). Campos desconhecidos não devem ser interpretados como válidos.
4. Calcular a decisão com função pura; efetuar somente a intervenção transitória e isolada quando a decisão permitir e o backend tiver sido validado.
5. Em todos os outros casos, não chamar native de alteração visual. Se o efeito expirar de fato por frame, a restauração é automática, sem forçar HUD visível ou sobrescrever outros mods. Rejeitar backend que deixe efeitos persistentes sem restauração segura.
6. Tratar erro conhecido de forma conservadora: registrar uma única ocorrência, desativar o efeito na sessão e não tentar repetir a chamada inválida a cada frame. Não supor que `try/catch` intercepta access violation de native; não engolir falhas de processo nem prometer proteção absoluta contra crash.

### 5.2 Política de decisão (pseudocódigo)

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

`valid_weapon_scope_view` deve ser derivado de evidência coletada. Preferir `_IS_PLAYER_IN_SCOPE` com guardas necessárias; não acrescentar condições de zoom/câmera/arma que excluam lunetas válidas sem justificativa. `dead_eye_visuals_are_safe` é verdadeiro quando não está em Dead Eye ou quando o backend foi validado nessa combinação. Todos os guardas desconhecidos resultam em `no_visual_mutation`. Se houver ruído na entrada, considerar confirmação de entrada em dois frames somente após observar evidência; saída e bloqueios não podem ser atrasados. Não fazer timer que mantenha o HUD oculto fora da luneta.

## 6. Requisitos não funcionais

| ID | Critério |
|---|---|
| NFR-01 | Um `.asi` x64 em release; nenhum serviço, DLL própria adicional ou arquivo obrigatório de configuração. |
| NFR-02 | Nenhum loop ocupado, I/O, alocação dinâmica, busca de entidades ou leitura de INI por frame em release. Consultar apenas o mínimo de natives necessário. |
| NFR-03 | Meta indicativa: tempo de processamento do script p95 abaixo de 0,1 ms por tick em cenário representativo, medido localmente; investigar se exceder, não inventar benchmark. |
| NFR-04 | Sem regressão perceptível de FPS/frame pacing em comparação A/B com o mesmo cenário e mods. Registrar método, hardware, duração e resultados; distinguir variação do jogo de efeito do plugin. |
| NFR-05 | Falha fechada para mutações (fail-open visualmente): na dúvida, comportamento vanilla. |
| NFR-06 | Logs de diagnóstico limitados e não persistentes em release normal. Registrar mudanças de estado, não todos os frames; timestamp relativo, estado/câmera/arma/UI/Dead Eye, build e versão de runtime, sem dados pessoais. Limite sugerido de 2 MiB por sessão, buffering fora do caminho crítico quando possível; falha de log não deve impedir comportamento vanilla. |
| NFR-07 | Sem alteração de saves, configurações, arquivos originais ou instalação existente do Script Hook/enRAGE. Sem chamadas de rede. |
| NFR-08 | Build reproduzível por CMake com configuração explícita do SDK, warnings altos no código próprio, binário PE x64, testes independentes do runtime. |

## 7. Build e distribuição

- CMake: versão mínima compatível com o ambiente real (sugestão 3.24+), `project(... LANGUAGES CXX)`, C++17, `add_library(CleanScope SHARED ...)`, `PREFIX ""`, `SUFFIX ".asi"`, `OUTPUT_NAME "CleanScope"`, link com import library oficial x64. Não renomear executável como `.asi`: trata-se de DLL.
- Variável de cache `SCRIPT_HOOK_RDR2_SDK` apontando para a raiz do SDK fornecido. Detectar headers/import lib reais; falhar com mensagem clara se ausentes ou arquitetura incorreta. SDK não baixado automaticamente.
- Padronizar `SCRIPT_HOOK_RDR2_SDK`, `CLEANSCOPE_BUILD_PLUGIN` (ON em Windows) e `CLEANSCOPE_ENABLE_EXPERIMENTAL_HUD` (OFF por padrão). Separar modo diagnóstico do release aprovado; manter efeito experimental desativado por padrão até o gate de validação. Pode usar `CLEANSCOPE_DIAGNOSTICS` (ON apenas para protótipos) e backend de teste com opt-in de compilação. Depois de aprovado, produção usa apenas backend validado sem teclas, menu ou INI.
- CLion: Settings > Build, Execution, Deployment > Toolchains > Visual Studio (MSVC), arquitetura amd64/x64, CMake e Ninja; CMake profile Release e opção `-DSCRIPT_HOOK_RDR2_SDK=...`. Verificar que CMake escolheu MSVC, não MinGW.
- Em Developer PowerShell/Command Prompt x64, com `cmake` e `ninja` disponíveis, exemplos (ajustar caminhos ao PC):

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DSCRIPT_HOOK_RDR2_SDK="C:/Dev/ScriptHookRDR2_SDK"
cmake --build build
ctest --test-dir build --output-on-failure
```

Para testar política pura sem SDK: `cmake -S . -B build-tests -DCLEANSCOPE_BUILD_PLUGIN=OFF`, build e CTest no diretório `build-tests`. Não declarar que o plugin foi compilado se somente esses testes passaram. Para o binário, validar arquitetura e dependências com `dumpbin /headers` e `dumpbin /dependents` ou equivalente. Garantir que eventuais redistribuíveis MSVC exigidos estejam documentados; não embutir DLLs do runtime sem necessidade.

### Instalação manual

1. Fechar o jogo. Remover/desativar o mod antigo `WeaponScope.asi` e, se houver, seu complemento específico de retículo no LML; não remover outros mods ou loader. Guardar cópia fora da pasta do jogo se desejado.
2. Confirmar baseline do jogo com Script Hook + enRAGE já existentes.
3. Copiar apenas a versão apropriada de `CleanScope.asi` para a pasta de `RDR2.exe`. Não instalar simultaneamente variantes de diagnóstico e release.
4. Abrir exclusivamente modo história e seguir a matriz de testes. Não automatizar a cópia para a pasta do jogo sem autorização.

Rollback: fechar o jogo, retirar `CleanScope.asi` e log próprio, iniciar novamente. Se alguma preferência do jogo tiver sido alterada manualmente durante testes, restaurar o valor anterior. Não tocar em saves nem reinstalar o Script Hook como primeiro recurso.

## 8. Plano de implementação e gates

### M0 — Fundamentos e baseline

Inspecionar SDK, runtime e toolchain disponíveis; documentar pré-requisitos e compatibilidade, inicializar CMake/Git, criar política pura e testes, definir baseline do jogo. Não modificar a instalação do usuário. Gate: build de testes bem-sucedido; build do plugin se SDK/toolchain presentes; listar bloqueios caso contrário.

### M1 — Diagnóstico somente leitura (primeira entrega)

Plugin carrega e registra transições sem alterar HUD, controles ou câmera. Usar `_IS_PLAYER_IN_SCOPE` como candidato principal; coletar apenas sinais adicionais verificados. Usuário registra cenários da matriz e envia `CleanScope.log` com sequência de ações. Comparar com observações visuais e determinar guardas necessárias, incluindo roda de armas e binóculos. Gate: detecção consistente nas situações relevantes e ausência de regressões com enRAGE. Sem execução no jogo, marcar como pendente e não avançar para ativação automática.

### M2 — Prova experimental de efeito

Após M1 aprovado, implementar uma alternativa isolada de ocultação por frame, opt-in. Se houver native dedicado melhor, justificar com evidência. Senão testar os contextos descritos em 4.2, um por vez. Comparar com screenshots/vídeo baseline: ponto, cruz, marcações de Dead Eye, feedback de tiro, roda e retorno da mira. Testar transição para não elegível e garantir ausência de persistência. Gate: todos os critérios visuais e de restauração relevantes passam. Se falhar, desativar a alternativa e documentar; jamais mascarar o bug ocultando outros elementos.

### M3 — Regressão e desempenho

Executar testes unitários e matriz manual completa com configuração mínima e com enRAGE. Verificar múltiplas armas, zoom, tipos de mira, transições, diferentes entradas, sessões longas e A/B de desempenho. Registrar versão do executável, SDK/runtime, outros mods, configuração gráfica e resultado por teste. Gate: nenhum bloqueador ou regressão reproduzível; casos não testados explícitos. Não afirmar compatibilidade universal a partir de um único PC/build.

### M4 — Release

Somente após gates: habilitar backend comprovado por padrão, retirar logging experimental/atalhos, compilar Release x64, executar testes, preparar README, changelog, licença do código próprio se confirmada, e pacote com `CleanScope.asi`. Não publicar no Nexus/GitHub nem criar commits remotos sem solicitação.

## 9. Testes e critérios de aceitação

### 9.1 Testes automatizados (sem RDR2)

Testar a função pura com mocks/snapshots, usando CTest e asserções que funcionem também em Release (não depender de `assert` desabilitado por `NDEBUG`).

| Caso | Resultado |
|---|---|
| Estado conhecido, história, scope de arma confirmado, UI livre, backend aprovado | Ocultar neste frame |
| Sem scope, primeira pessoa sem scope, arma equipada com luneta mas não ativa | Nenhuma mutação |
| Binóculo/foto, arma não identificada, estado indefinido | Nenhuma mutação |
| UI aberta, transição, pausa, morte, cutscene, sessão inválida | Nenhuma mutação |
| Dead Eye fora da luneta | Nenhuma mutação |
| Dead Eye dentro da luneta, backend não comprovado nesse estado | Nenhuma mutação |
| Dead Eye dentro da luneta, backend comprovado preservando marcadores | Ocultar somente ponto |
| Diagnóstico, efeito desligado, backend indisponível ou erro latched | Nenhuma mutação |
| Sequências scope → roda → scope → sem scope; scope → morte; scope → carregamento | Cessar efeito imediatamente no primeiro frame inválido; não forçar show |

Se testar integração com mock do bridge, verificar no máximo uma chamada de efeito por tick elegível e zero em ticks bloqueados. Testes unitários não comprovam comportamento dos natives.

### 9.2 Matriz de validação manual

Em cada teste, comparar com jogo sem CleanScope e mesmas configurações. Para diagnóstico, confirmar apenas estado registrado; para efeito, comparar também resultado visual. Usar capturas/trechos de vídeo, log e resultado PASS/FAIL/NOT RUN. Testar somente armas disponíveis no save e anotar o que faltar.

| ID | Cenário | Resultado esperado no release |
|---|---|---|
| T01 | Carregar save, caminhar, guardar/sacar arma | Vanilla; sem mensagens extras ou HUD perdido |
| T02 | Revólver/pistola/repetidora/rifle sem luneta em terceira pessoa | Retículo original, incluindo oscilação e feedback |
| T03 | Mira de ferro/primeira pessoa sem luneta | Retículo original conforme configuração |
| T04 | Rifle/repetidora com luneta alternável: mirar normal → luneta → normal sem soltar mira | Ponto oculto só na luneta; cruz intacta; retorno imediato |
| T05 | Rifle de precisão (ex.: Rolling Block/Carcano, se disponível), lunetas curta/média/longa e zooms disponíveis | Cruz/máscara originais, sem ponto redundante |
| T06 | Alternar primeira/terceira pessoa, zoom, cobertura, montaria quando permitido | Somente scope ativo altera ponto |
| T07 | Binóculos, câmera, arco e Eagle Eye | Nenhuma intervenção |
| T08 | Abrir roda de armas a partir de mira normal/luneta, selecionar várias armas e usar roda de itens | Roda completa, seleção, saque e retorno da mira normais |
| T09 | Dead Eye fora e dentro da luneta, disparo, marcas e saída | Somente ponto redundante na luneta desaparece; todos os indicadores/feedback preservados |
| T10 | Disparo, recarga, troca rápida de arma, holster, sprint e quedas/interrupções | Comportamento visual vanilla exceto ponto na luneta |
| T11 | Pausa, mapa, inventário, cutscene, morte/reload, viagem rápida | HUD e menus originais, sem retículo preso |
| T12 | Configurações de retículo do próprio jogo (todos os tipos/tamanhos relevantes e OFF) | Não forçar visibilidade, manter preferências |
| T13 | Teclado/mouse e controle, aim assist e free aim quando disponíveis | Mesma regra independente de input |
| T14 | Repetir T04/T08 pelo menos 30 vezes; sessão de pelo menos 30 min | Sem desaparecimento de pontos fora da luneta, sem falhas da roda, crash ou log excessivo |
| T15 | Baseline com apenas Script Hook/loader (se usuário autorizar isolamento temporário) e com enRAGE | Sem conflito reproduzível; registrar outros mods e versões |
| T16 | Fechar jogo, remover mod, reiniciar | Comportamento vanilla restaurado, demais mods intactos |
| T17 | Comparação de desempenho A/B, mesmo local/câmera/configurações, registrar duração e variação | Cumprir NFR-03/04 ou explicar desvio antes de release |

**Bloqueadores absolutos de release:** retículo convencional ausente/inadequado, cruz da luneta removida, roda com falha, Dead Eye/feedback prejudicado, efeito preso depois de sair da luneta, mudanças persistentes, crash atribuível ao mod, testes de cenários principais pendentes, dependência incompatível. Não marcar como PASS sem evidência. Registrar se a combinação de Dead Eye com luneta for indisponível no save/build; não inventar resultado.

## 10. Entregáveis e Definition of Done

- Código original, CMake e testes; README de configuração do CLion/MSVC/SDK, instalação e rollback.
- `docs/NATIVE_EVIDENCE.md` com fontes, assinaturas efetivamente verificadas, hipóteses rejeitadas, versões e resultados; `docs/VALIDATION.md` com matriz preenchida e limitações.
- Primeira entrega: build diagnóstico, ou código compilável com bloqueios explícitos caso SDK/toolchain indisponíveis. Nenhuma mutação no HUD no modo diagnóstico.
- Release: `CleanScope.asi` x64 testado; hash SHA-256 opcional para distribuição; nenhum outro artefato obrigatório. Manter separado o protótipo.
- Todos os testes unitários e cenários de aceitação relevantes aprovados no ambiente declarado, sem regressões conhecidas. Somente então declarar v1.0 funcional.

## 11. Fontes públicas e limites da evidência

Consultadas em 27/11/2026. URLs permitem revalidação pelo agente. As bases comunitárias não garantem comportamento in-game. Nenhum native ou contexto foi executado no RDR2 nesta pesquisa.

- [R1] Scope and Reticle Upgrades — descrição e relatos de HUD/roda e incompatibilidade (2025/2026): https://www.nexusmods.com/reddeadredemption2/mods/1624?tab=posts ; permissões e escopo: https://www.nexusmods.com/reddeadredemption2/mods/1624?tab=description
- [R2] Script Hook RDR2 — download, SDK e restrição a single player: https://dev-c.enbdev.com/rdr2/scripthookrdr2/ ; endereço tradicional: https://www.dev-c.com/scripthookrdr2/ . Confirmar o runtime local em vez de atualizar automaticamente.
- [R3] RDR2Mods NativeDB, namespace PLAYER: https://www.rdr2mods.com/nativedb/index/player/page/2/ ; nomes e assinaturas em https://noloxoyt.github.io/RRDR2/player.html
- [R4] RDR2Mods NativeDB, câmera de mira: https://www.rdr2mods.com/nativedb/index/cam/is_first_person_aim_cam_active/ ; https://noloxoyt.github.io/RRDR2/cam.html
- [R5] Catálogo comunitário de hashes/handlers do build 1.0.1491.18, apenas referência de nomes/hashes, nunca reutilizar endereços: https://gist.github.com/fingaweg/6036b0a0db024da74f0c3af94c806226 ; catálogo de nomes de câmera: https://github.com/slipzdev/ScriptHookRDR2DotNet/blob/master/tools/NativeHashes.hpp
- [R6] Catálogo HUD e aliases antigos: https://noloxoyt.github.io/RRDR2/hud.html ; https://github.com/nativewrappers/rdr3-natives/blob/main/HUD/EnableHudContext.mdx
- [R7] femga/rdr3_discoveries, tabela comunitária de slots e contextos, incluindo `HUD_CTX_MINIGAME_SHOOTING` e `HUD_CTX_FIREFIGHT_CUTSCENE`: https://github.com/femga/rdr3_discoveries/blob/master/databindings/hudcontexts/README.md
- [R8] Inactive Reticle Remover — evidência de camada GFX para retículo, objetivo diferente do CleanScope; somente referência de pesquisa, não reutilizar arquivos/código: https://www.nexusmods.com/reddeadredemption2/mods/5417?tab=description
- [R9] Exemplo público de header do SDK mostrando assinaturas de registro e espera; usar o SDK oficial local como fonte definitiva: https://github.com/Ked29/rdr2-scripting-environment/blob/main/rdr2%20scripting%20environment/inc/main.h
