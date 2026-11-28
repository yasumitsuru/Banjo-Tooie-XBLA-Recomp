# Relatório final — Missão 00B: auditoria de compatibilidade e plano de integração do RexLiveless

Período: 2026-11-27 10:45 – 2026-11-28 13:15 (com duas interrupções por limite de uso da API).
Caminhos relativos à raiz `app/`. Missão só de análise: **nada foi implementado**, nenhum código-fonte,
SDK, launcher, arquivo do jogo ou save real foi alterado.

## 1. Classificação

- **Principal: `BLOCKED_LICENSE`.** O SolarCookies/RexLiveless não declara licença em nenhuma das 29
  revisões nem nos 9 PRs (`SECURITY_AND_LICENSE.md` §1); sem permissão por escrito não há base para
  modificar, incorporar ou distribuir o código (nem o RexGlass).
- **Secundária (técnica): `READY_WITH_RESTRICTIONS`.** A integração é viável com a estratégia B + D
  (camada de compatibilidade no port + patches mínimos no RexLiveless `ded903c`), sem mexer no SDK, depois
  da Missão 01 e com as salvaguardas de saves (`INTEGRATION_STRATEGY.md`).
- A **Missão 01** (linha de base) não depende do RexLiveless nem da licença e pode começar.

## 2. Estado do projeto

| Item | Valor |
|---|---|
| Branch / HEAD | `port-pc-4k60` / `d4efda554dd03c03a62d99d5a5b937041535f52b` (= `origin/port-pc-4k60`) |
| SDK efetivo | fork `ptbr-port-banjo3` `1830775` (`v0.8.0-21`; base `035aa25`; público atual `ebac1cf0` v0.11.0) |
| Alterações locais | `rexglue-sdk/src/ui/presenter.cpp` e `banjotooie-recomp/src/pc/pc_automation.cpp` (medição de frame pacing, feitas pelas rodadas automáticas da Missão 00 em 2026-11-27 01:03 e 02:28); links simbólicos materializados em `libmspack`/`o1heap`; não rastreados `docs/rexliveless/`, `_audit/missao00/` |
| Integração preexistente | **`NOT_STARTED`** (`UPSTREAM_AUDIT.md` §9) |
| Arquivos originais do jogo | **36/36 SHA-256 iguais** aos da Missão 00 (98.010.471 bytes; `_audit/out/m00b/originais_fim.json`) |

## 3. Checkpoints

Os anteriores protegiam só o HEAD. Criado o complementar **`checkpoint/pre-rexliveless-00b-20261127-104845`**
(tag local no projeto → `45ae91c`; no SDK → `3f76c6c`; o gitlink do snapshot do projeto aponta para o do
SDK), mais bundles, patches e cópia das evidências da Missão 00 em
`_audit/out/backup-git/pre-rexliveless-00b-20261127-104845/`. **Restauração validada em clones isolados:
PASS** (`CHECKPOINT_VALIDATION.md`). Nada foi enviado ao GitHub.

## 4. RexLiveless

| Item | Resultado |
|---|---|
| Revisão auditada e recomendada | `SolarCookies/RexLiveless` `main` = `0.10.1` = `ded903c65213054df55eeda88cc935c5f47641c0` (2026-11-09); não há revisão posterior no repositório (`git ls-remote`, 2026-11-27/28) |
| Revisão a evitar | PR8/PR9 `444ef71` e `masterspike52/RexLiveless` (`latest-sdk`): API do SDK novo (`IUISystem`, `SettingsRegistry`); o README do `ded903c` aponta para esse fork (armadilha) |
| Compatibilidade com o SDK local | 24/26 cabeçalhos e quase todas as APIs iguais; **faltam**: gerenciador de conquistas (`achievements()`), `AchievementIconCache`, `WantsUIInputMode`, `copy_and_swap_truncating` (nome), `X_USER_XUID_ONLINE`, `X_CREATE_FRIENDS_ENUMERATOR`/`X_ONLINE_FRIEND` (`COMPATIBILITY_MATRIX.md`) |
| Interceptação de imports | **provada no link** (teste isolado `_audit/out/m00b/linktest/`): a definição no exe vence o `rexruntime.dll`, sem símbolo duplicado; os 46 nomes existem como exports do runtime |
| Imports do jogo afetados | 11 de 181 (identidade, sign-in, dono do save, entrada, estatísticas, XMsg); nenhum de rede |
| Achado crítico (descompilado) | se `XamContentGetCreator` disser que o perfil não é o dono, o jogo mostra a mensagem `0xA3` e pode **apagar o save** (`XamContentDelete`) — `PROFILE_XUID_SAVES.md` §3; hoje o SDK e o RexLiveless preservam "é o dono" |
| Saves | ficam em `<dados>/B13EBABEBABEBABE/58410955/…` (XUID offline fixo do runtime); o RexLiveless não muda esse XUID |
| Conquistas | port = fonte da verdade (`conquistas.txt`, callback único do SDK); RexLiveless precisa de adaptador; envio retroativo existe na prática (`ACHIEVEMENTS_PLAN.md`) |
| Offline | sem conta, tudo cai no original; **exceção**: leitura de estatísticas é HTTP síncrono na thread do jogo (até 5 s) |
| Segurança | HTTPS por WinHTTP com validação; token de sessão em texto puro em `account.json`; presença, conquistas, ícones do jogo e IP vão ao servidor (`SECURITY_AND_LICENSE.md` §5–6) |
| PT-BR | ≈ 212+ textos em inglês; fontes Selawik cobrem o português, faltam só ª e º (`UI_INPUT_LOCALIZATION.md` §3) |
| RexGlass | opcional; só geometria ImGui (compatível com D3D12); também sem licença |

## 5. Funcionalidades

- **Viáveis (com adaptação):** Guide (F10; botão Xbox), perfis, gamertag, conquistas com toast e envio,
  gamerscore, amigos, pedidos, mensagens, notificações, presença, temas.
- **Dependem do jogo:** classificações (o Banjo tem código de leitura por amigos/posição e grava 23 placas;
  recomendadas bloqueadas por causa da física a 60 FPS e da leitura síncrona).
- **Não aplicáveis:** convites, sessões online, System Link, multiplayer online (o jogo não usa a rede do
  título).
- **Não verificadas:** reação do jogo a troca de sign-in e à notificação de interface do sistema (pausa),
  comportamento real em execução, compilação dos 38 fontes.

## 6. Subagentes

5 subagentes Sonnet 5.5 lançados em paralelo (concorrência máxima observada: **5**), duas vezes; as duas
rodadas pararam pelo limite de uso da API do modelo. Entregaram `BUILD_BASELINE.md` completo e as
primeiras seções de `UPSTREAM_AUDIT.md` e `SECURITY_AND_LICENSE.md`, além de rascunhos usados no resto.
O orquestrador revisou, resolveu as divergências e concluiu o restante em sequência
(`SUBAGENT_REPORTS.md`). Esforço `xhigh` efetivo dos subagentes: não confirmado.

## 7. Testes realmente executados nesta missão

| Teste | Resultado | Evidência |
|---|---|---|
| Criação do checkpoint 00B (sem tocar na árvore) | PASS | `_audit/out/m00b/checkpoint/criar_checkpoint_20261127-104845.log` |
| Restauração isolada (bundles → clones → tags → comparação) | PASS (1ª execução com 2 falsos FAIL do script, corrigidos na parte 2) | `validar_restauracao_*.log` |
| `git fsck --full --no-dangling` (projeto e SDK) | PASS | `_audit/out/m00b/agente-01/fsck_*_full.log` |
| Teste de linkedição da substituição de imports | PASS | `_audit/out/m00b/linktest/` |
| Cobertura de glifos PT-BR das fontes do Guide | 34/36 (faltam ª, º) | `_audit/out/m00b/cobertura_glifos.txt` |
| Descompilação (Ghidra, Deep mode) das funções do jogo de save e classificações | 4 funções lidas | `ev_5b53b309…`, `ev_5953aad2…`, `ev_8f076a23…`, `ev_48226cee…` |
| Integridade dos 36 arquivos do jogo | PASS 36/36 | `_audit/out/m00b/originais_fim.json` |

**Não executados (de propósito):** build, smoke, `--self-test`, `rebuild_check` e o jogo — a missão proíbe
mudanças no código e pede build exploratório só em cópia isolada; como nada do código mudou, valem os
resultados da Missão 00. Compilação `-fsyntax-only` do RexLiveless: NOT_RUN (vai para a Missão 02).

## 8. Documentos produzidos (`docs/rexliveless/`)

`CHECKPOINT_VALIDATION.md`, `CURRENT_STATE.md`, `BUILD_BASELINE.md`, `UPSTREAM_AUDIT.md`,
`SDK_COMPATIBILITY.md`, `COMPATIBILITY_MATRIX.md`, `ARCHITECTURE.md`, `INTEGRATION_STRATEGY.md`,
`PROFILE_XUID_SAVES.md`, `ACHIEVEMENTS_PLAN.md`, `UI_INPUT_LOCALIZATION.md`, `OFFLINE_ONLINE_PLAN.md`,
`PORTABLE_LAUNCHER_PLAN.md`, `SECURITY_AND_LICENSE.md`, `RISK_ASSESSMENT.md`, `IMPLEMENTATION_PLAN.md`,
`TEST_PLAN.md`, `ROLLBACK_PLAN.md`, `SUBAGENT_REPORTS.md`, `FINAL_REPORT.md` (20) — mais o `CHECKPOINT.md`
anterior, preservado.

## 9. Riscos e bloqueadores (resumo)

Antes da integração: (1) destino do trabalho local não commitado, (2) build limpo + `rex_version`,
(3) bateria de saves verde, (4) licença. Riscos maiores: apagamento de save via `is_creator`, callback único
de conquistas, leitura síncrona de estatísticas, troca de sign-in durante a partida, cvars de vídeo
alterados dentro do desenho, token em texto puro (`RISK_ASSESSMENT.md`).

## 10. Estado final do Git

Sem commits novos, sem push, sem merge, sem release. Novos apenas: as tags locais
`checkpoint/pre-rexliveless-00b-20261127-104845` (projeto e SDK) e os documentos não rastreados em
`docs/rexliveless/`. `git status` igual ao do início (as mesmas duas alterações locais).

## 11. Memória (Understory)

`project_id` `project-42039e52-0c7a-4f45-89f6-fbf393f6e15f` (`.understory-project-id`, reutilizado). MCP
Understory indisponível nesta sessão: **`BLOCKED_MCP` / `SYNC_PENDING`**; registro local em
`.understory/queue/pending/` (ver relatório da sessão). Nada foi publicado.

## 12. Próxima missão

**Missão 01 (do plano RexLiveless) — Estabilização da linha de base e build reproduzível**, com a **01B
(licença)** em paralelo, feita pela pessoa. Objetivo: árvore limpa (decidir e registrar o destino das duas
alterações locais), build do zero registrado, versão do SDK correta, `rexglue.exe` reconstruído e codegen
comparado, e as baterias de saves, self-test e smoke verdes. Dependências: só o checkpoint 00B. Deve vir
antes das demais porque hoje o 10/10 depende de alterações não commitadas e o build só foi provado em modo
incremental: sem uma base limpa não dá para atribuir ao RexLiveless (ou descartar) qualquer diferença
medida depois, nem fazer rollback sem misturar mudanças. Esta missão termina aqui; a próxima não foi
iniciada.
