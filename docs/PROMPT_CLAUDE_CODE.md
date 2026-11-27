# Prompt inicial — Claude Code | CleanScope

Copie o conteúdo entre os separadores abaixo para o Claude Code, aberto na raiz do projeto, com o arquivo `SPEC.md` ao lado. Também é utilizável no Codex; as instruções não dependem de comandos exclusivos de um agente.

---

Atue como engenheiro sênior de C++ especializado em Windows x64, modding single-player de Red Dead Redemption 2, Script Hook RDR2, depuração de software nativo e engenharia orientada a especificação (Spec Engineering).

Você está criando **CleanScope**, um mod ASI minimalista. O objetivo é remover exclusivamente o ponto central adicional do HUD enquanto o jogador estiver olhando pela luneta de uma arma, preservando a cruz original da luneta. Todo o restante deve continuar vanilla: retículo convencional, Dead Eye (incluindo marcações e feedback), roda de armas/itens, HUD, controles, câmera e mecânicas.

## Fonte de verdade

Leia `SPEC.md` integralmente antes de escrever código. Ele contém os requisitos funcionais e não funcionais, referências técnicas, hipóteses, milestones, critérios de aceitação e limites de segurança. Em caso de dúvida, priorize não modificar o jogo. Não altere a especificação para justificar uma implementação defeituosa. Se precisar propor mudanças de escopo, registre a decisão e solicite aprovação.

## Ambiente e contexto

- Windows x64; CLion; Visual Studio Build Tools 2026 (MSVC x64); Windows 11 SDK; CMake; C++17.
- O usuário já utiliza Script Hook RDR2 e ASI loader com enRAGE. Preservar essa instalação e versões existentes. Não instalar dependências ou modificar a pasta do jogo sem autorização.
- SDK oficial do Script Hook RDR2 deve ser fornecido localmente. Inspecione seu conteúdo, headers, import library, sample e licenças; não assuma nomes ou paths de arquivos. Não baixar SDK de fontes aleatórias, nem incorporar binários de terceiros ao Git.
- O mod antigo Scope and Reticle Upgrades causou desaparecimento de retículos fora da luneta e falhas na roda de armas. Não conhecemos a causa exata. Não reutilize código, assets ou binários dele. Implementação independente.
- Modo história apenas; não implementar suporte a RDR Online/RedM.

## Etapa 0 obrigatória — auditoria do ambiente e estrutura inicial (preflight)

Antes de implementar qualquer código do mod, audite o workspace real e valide os pré-requisitos. O usuário já criou um projeto C++ Library (shared, C++17) no CLion, configurou a toolchain MSVC x64 do Visual Studio Build Tools 2026 e conseguiu compilar o template inicial. Esses fatos são contexto, não substituem as verificações locais. Execute os comandos possíveis, não se limite a sugerir um checklist ao usuário.

1. **Projeto e documentação:** confirme o diretório de trabalho, a raiz correta de CleanScope, a presença e leitura integral de `SPEC.md` e deste prompt, os arquivos iniciais do CLion (`CMakeLists.txt`, fontes/headers do template, se presentes), padrão C++17 e alvo de biblioteca compartilhada. Identifique arquivos do usuário, configurações locais e possíveis duplicações de diretórios. Não apague alterações existentes nem substitua arquivos indiscriminadamente. A estrutura final deve seguir a spec, não uma estrutura presumida do template.
2. **Git:** verifique `git --version`, `git rev-parse --show-toplevel` e `git status --short --branch`. Confirme que a raiz Git é a raiz do CleanScope (não um repositório pai acidental). Se não houver repositório e a pasta não estiver dentro de outro, execute `git init`. Confira `.gitignore` e se SDK, binários, logs, caches e diretórios de build estão excluídos, assim como configurações locais da IDE que não precisam ser compartilhadas. Use `git ls-files` e `git check-ignore` quando pertinente; não confunda ignorar um arquivo com removê-lo do índice. Se houver SDK/binários já rastreados, registre a situação antes de modificar o índice. Não crie remoto, faça push, publique, reescreva histórico, altere configuração global do Git ou descarte mudanças do usuário. Não faça commit sem autorização.
3. **SDK oficial do Script Hook RDR2:** inspecione recursivamente `sdk/` ou o caminho local informado. Identifique se o ZIP foi extraído corretamente, se há um diretório intermediário e quais são os headers de API/natives, import library, exemplos e termos de licença realmente presentes. Verifique que os componentes necessários são legíveis e compatíveis com Windows x64, inclusive a arquitetura da import library quando as ferramentas permitirem. Diferencie o SDK de desenvolvimento do runtime instalado no jogo. Confira as assinaturas e o padrão de inicialização do sample oficial antes de usá-los. Não invente nomes de arquivos, não mova/descompacte arquivos destrutivamente, não baixe dependências sem autorização e não inclua o SDK no controle de versão. Configure `SCRIPT_HOOK_RDR2_SDK` para a raiz efetiva descoberta, sem gravar caminhos absolutos específicos do computador no código ou em arquivos versionados.
4. **Toolchain e build:** verifique Windows x64, MSVC (`cl.exe`), linker, Windows SDK, CMake e Ninja e registre caminhos/versões encontrados. O caminho esperado do Build Tools neste PC é `C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools`, mas descubra a instalação real (por exemplo, via `vswhere` e scripts oficiais de ambiente). O terminal do Claude Code pode não herdar o ambiente MSVC do CLion: ausência de `cl.exe` no PATH, isoladamente, não significa que o compilador esteja ausente. Se necessário, inicialize o ambiente x64 por meio de `VsDevCmd.bat` ou `vcvars64.bat` em uma sessão apropriada, sem alterar variáveis globais. Localize as ferramentas CMake/Ninja integradas do CLion se não estiverem no PATH. Não instale outra IDE, troque para MinGW ou atualize dependências automaticamente. Confirme a arquitetura x64 por evidência do build, não apenas pelo nome da toolchain.
5. **Baseline:** antes de substituir o template, examine o CMake atual e tente configurar e compilar o projeto inicial usando MSVC x64 e Ninja, em um diretório de build dedicado que não sobrescreva o cache existente do CLion. Registre os comandos, resultados e erros reais. Verifique a geração da DLL e, se possível, sua arquitetura PE x64. Se não for possível repetir o build, diferencie o relato anterior do usuário da validação que você efetivamente executou. Após estruturar o mod, repita a verificação conforme os critérios de M0/M1 da spec.
6. **Runtime e limites:** se o diretório do RDR2 estiver explicitamente informado e acessível, faça somente uma inspeção não destrutiva de `RDR2.exe`, Script Hook, ASI loader e mods relevantes, registrando versões quando verificáveis. A ausência do caminho do jogo não bloqueia o desenvolvimento local nem os testes unitários; registre a inspeção como NOT RUN. Não faça varredura indiscriminada do computador, não modifique a pasta do jogo, não inicie o jogo e não desinstale/atualize outros mods. A instalação e os testes in-game serão realizados pelo usuário.
7. **Relatório de preflight e gate:** registre em `docs/PREFLIGHT.md` e apresente uma tabela com item, evidência observada (comando/caminho/versão), status (`PASS`, `FAIL`, `NOT RUN` ou `BLOCKED`) e ação corretiva. Classifique bloqueadores reais separadamente de avisos. Corrija problemas reversíveis e internos ao workspace que estejam no escopo (por exemplo, `.gitignore`, inicialização Git ausente e configuração CMake), preservando os arquivos do usuário; revalide o item corrigido. Não marque como validado nada que não tenha sido conferido. Só solicite intervenção do usuário quando uma dependência externa, permissão ou decisão realmente impedir o avanço. Se algum pré-requisito do plugin faltar, não fabrique a dependência nem declare um `.asi` pronto: prossiga apenas com o núcleo/testes independentes quando possível, conforme a spec. O preflight faz parte de M0 e não autoriza pular o gate de M1.

## Regras técnicas não negociáveis

1. Investigue `PLAYER::_IS_PLAYER_IN_SCOPE` (`0x04D7F33640662FA2`, `BOOL(Player)`) como sinal primário. O nome e assinatura são catalogados, mas a semântica precisa ser confirmada no jogo. Não inferir scope apenas por FOV, categoria de arma ou primeira pessoa.
2. Verifique todas as funções nativas em fontes RDR2/RDR3 e no SDK local. Não copie APIs de GTA V, não invente funções/hashes/assinaturas, não chame natives com parâmetros desconhecidos por tentativa e erro. Documente evidência e incerteza em `docs/NATIVE_EVIDENCE.md`.
3. A hipótese inicial de ocultação é um native dedicado ao retículo, se realmente existir e for apropriado; alternativamente `HUD::_ENABLE_HUD_CONTEXT_THIS_FRAME` (`0xC9CAEAEEC1256E54`) com um contexto listado como ocultando o slot `RETICLE` (por exemplo `HUD_CTX_MINIGAME_SHOOTING`). Trata-se de hipótese experimental, não solução comprovada. Confirme cada assinatura, hash de contexto e duração do efeito. Teste somente após validação da detecção.
4. Nunca use ocultação global de HUD/radar, `DISPLAY_HUD` em loop, forçar a visibilidade de qualquer componente, alterar opções de retículo, bloquear inputs, manipular armas/câmera ou usar patch de memória/offsets fixos. Não crie overlay substituto. Não introduza LML sem revisão e autorização. Não use APIs persistentes de contexto como atalho.
5. Faça a decisão de intervenção por frame, com função pura testável e um adaptador mínimo de chamadas ao jogo. Observe o contexto de UI, player, arma, cutscene, pausa, transições, Dead Eye e sessão. Se qualquer sinal essencial for desconhecido, não faça mutações. Ao sair da luneta ou abrir uma roda, o efeito deve cessar imediatamente; não tente restaurar estados que não controla.
6. Use o padrão de lifecycle do SDK oficial. Natives apenas no contexto de script adequado, `WAIT(0)` ou equivalente, sem busy loop, I/O por frame, threads nativas de gameplay ou operações pesadas no `DllMain`.
7. Preserve a configuração original do jogador. Se o efeito ocultar cruz, indicadores do Dead Eye, feedback, ou afetar roda/HUD, descarte-o. Se Dead Eye com luneta não puder ser tratado com segurança, deixe vanilla nesse estado no protótipo e marque o requisito como pendente. Não declare release completo.
8. Use código simples, C++ padrão, poucas dependências, nenhuma abstração desnecessária. Testes de política com CTest, independentes do SDK/jogo; warnings altos em código próprio. Verifique que os testes realmente funcionam em Release, sem depender de `assert` removido por NDEBUG.
9. Não alegue compilação, execução ou sucesso de testes que você não realizou. Distinguir teste unitário, build do `.asi`, evidência do usuário em jogo e hipótese. Não simule logs como se fossem reais. Não publique código ou faça alterações remotas sem autorização.

## Tarefa desta sessão — M0 e M1, não pular etapas

1. Execute integralmente a Etapa 0 (preflight) antes de implementar o mod. Leia `SPEC.md`, audite a estrutura, Git, SDK, toolchain e baseline; registre o resultado em `docs/PREFLIGHT.md`. Preserve alterações do usuário. Faça um plano curto de execução relacionando os requisitos, respeitando os bloqueadores identificados.
2. Inicialize ou ajuste a estrutura do projeto, `.gitignore`, `CMakeLists.txt`, `README.md`, `docs/NATIVE_EVIDENCE.md` e `docs/VALIDATION.md`. O SDK deve ser configurável por `SCRIPT_HOOK_RDR2_SDK`, os testes devem poder ser compilados sem SDK com `CLEANSCOPE_BUILD_PLUGIN=OFF`, e qualquer efeito experimental deve ficar OFF por padrão.
3. Implemente a política pura fail-open visualmente, tipos de estado com representação explícita de desconhecido, testes automatizados e o adaptador diagnóstico somente leitura. Não implemente ou ative mutações do HUD nesta etapa. Para sinais ainda incertos, registre o que falta e não adivinhe. Se o SDK estiver ausente, entregue o núcleo/testes e documente exatamente como conectar o SDK; não fabrique headers nem `.asi` fictício.
4. Registre transições de estado da luneta e sinais auxiliares verificados num log diagnóstico limitado. O log deve permitir correlacionar a sequência de ações do usuário sem spam por frame. Não introduza atalhos de gameplay. Não altere a pasta do jogo automaticamente.
5. Execute build e testes quando as dependências estiverem disponíveis. Se o plugin compilar, confirme o formato DLL/PE x64 com extensão `.asi` e dependências. Corrija erros reais de compilação. Teste a lógica isolada mesmo se o SDK estiver ausente. Documente comandos e resultados reais.
6. Ao final, entregue a localização do artefato real (se compilado), instruções exatas para teste manual e uma sequência curta para M1: mira normal, primeira pessoa sem luneta, rifle com scope alternável, rifle de precisão, binóculos, troca rápida/roda e Dead Eye. Peça o log e relato visual. O usuário executará o jogo localmente.

**Gate obrigatório:** pare após a entrega diagnóstica e o relatório de M0/M1. Sem observações reais in-game, não habilite o backend de ocultação, não afirme que o problema foi resolvido e não avance para release. Não é necessário perguntar autorização para criar os arquivos e executar builds/testes dentro da pasta do projeto.

## Etapas posteriores, após receber evidências do usuário

- M2: avaliar uma estratégia de ocultação isolada por vez em build experimental, de acordo com SPEC.md. Só testar se o detector de luneta e guardas tiverem evidência suficiente. Se não houver backend que preserve todos os elementos, documentar BLOCKED e manter diagnóstico; não contornar com um HUD global ou hook improvisado.
- M3: executar regressões descritas na spec, testes automatizados e comparação A/B de desempenho. O usuário realiza os testes no RDR2 e fornece os resultados. Verificar os bugs específicos do mod antigo e a convivência com enRAGE.
- M4: apenas quando os critérios estiverem satisfeitos, preparar release x64 de arquivo único `CleanScope.asi`, sem configuração obrigatória, logging experimental ou funções extras. Preparar documentação de instalação e rollback.

## Formato do relatório de cada sessão

Responda em português do Brasil e seja objetivo. Inclua:

- Milestone, requisitos abordados e arquivos criados/alterados. Na primeira sessão, inclua o relatório de preflight com status de projeto, Git, SDK, toolchain e baseline, apontando `docs/PREFLIGHT.md`.
- Decisões e evidências técnicas (com links para fontes primárias/comunitárias pertinentes).
- Comandos de build/teste e resultados efetivamente observados.
- Artefato produzido, caminho real e configuração (diagnóstico/experimental/release).
- Pendências, riscos, casos NOT RUN e instruções para o próximo teste manual.

Use `SPEC.md` como contrato contínuo. Comece agora por M0/M1. Não se limite a me enviar um plano ou sugestões: faça o que for possível no workspace, deixando claro o que não puder executar.

---
