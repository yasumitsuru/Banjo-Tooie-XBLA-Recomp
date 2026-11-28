# Riscos, bloqueadores e mitigação — Missão 00B

Data: 2026-11-28. Caminhos relativos à raiz `app/`. (Frente do subagente 05, interrompido por limite de uso
da API antes deste documento; escrito pelo orquestrador.) Probabilidade/impacto: Baixa/Média/Alta.
Missões: as do **novo plano de integração** (`IMPLEMENTATION_PLAN.md`), não as históricas do projeto.

## 1. Riscos da integração

| Id | Risco | Prob. | Impacto | Evidência | Mitigação | Missão |
|---|---|---|---|---|---|---|
| R01 | **Sem licença**: usar, modificar, incorporar ou distribuir o RexLiveless não tem autorização expressa | Alta (é o estado atual) | Alto | `SECURITY_AND_LICENSE.md` §1 | pedir licença por escrito; até lá, só estudo e protótipo local isolado; nada publicado | 01b (licença), gate de 03 |
| R02 | Jogo oferece **apagar o save** se `is_creator` vier 0 | Baixa (código atual preserva) | Alto | `PROFILE_XUID_SAVES.md` §3; `ev_5953aad2…` | verificação dos 46 originais na inicialização; testes de save com conta; backups antes de cada teste | 04, 07 |
| R03 | Conflito do callback único de conquistas | Alta se ingênuo | Alto (conquistas param de ser gravadas) | `ACHIEVEMENTS_PLAN.md` §3 | adaptador; port dono do callback | 08 |
| R04 | API ausente no SDK (conquistas, cache de ícones, `WantsUIInputMode`, nomes) | Certa | Médio | `COMPATIBILITY_MATRIX.md` | camada de compatibilidade no port; backport mínimo e isolado | 02 |
| R05 | Leitura de estatísticas **síncrona** trava o jogo até 5 s | Média | Médio | `OFFLINE_ONLINE_PLAN.md` §2 | classificações bloqueadas por padrão; tornar assíncrono | 06, 10 |
| R06 | Troca de sign-in durante a partida faz o jogo reagir (voltar ao título, descartar progresso) | Desconhecida | Alto | `PROFILE_XUID_SAVES.md` §4 (NOT_VERIFIED) | não transmitir troca com o jogo em andamento; testar | 07 |
| R07 | Página Config do Guide muda cvars de vídeo dentro do desenho (queda conhecida no driver NVIDIA) | Média | Alto | `UI_INPUT_LOCALIZATION.md` §1.2 (commit `28acb0a`) | `show_setting` escondendo vídeo/janela/apresentação; `save_settings` do port | 05 |
| R08 | Encerramento: mais uma thread (HTTP) e SDL de gamepads no shutdown; histórico de travamento/queda ao sair | Média | Médio | `docs/PLANO.md` item 2b; `banjotooie_app.cpp:870-891` (watchdog 15 s) | `Shutdown()` primeiro e com tempo limite; teste de 64 saídas como na M00 r9 | 04 |
| R09 | Token de sessão em texto puro viaja com a pasta portátil/exportação | Média | Médio | `PORTABLE_LAUNCHER_PLAN.md` §5 | excluir da exportação; DPAPI opcional; aviso | 11 |
| R10 | Privacidade: presença, conquistas, ícones do jogo e IP enviados a terceiro | Alta com conta | Médio | `SECURITY_AND_LICENSE.md` §5 | desligado por padrão; consentimento; desligar envio de ícones | 06, 13 |
| R11 | Botão Xbox abre também a Barra de Jogo do Windows | Média | Baixo | `UI_INPUT_LOCALIZATION.md` §1 (NOT_VERIFIED) | F10 como padrão; documentar; testar com controle físico | 05 |
| R12 | O jogo não pausa ao abrir o Guide (cronômetros correm) | Desconhecida | Médio | `UI_INPUT_LOCALIZATION.md` §1.1 | pausa do próprio jogo ao abrir fora de cenas | 05 |
| R13 | Desfoque do fundo em 4K custa caro | Média se ativado | Médio (frametime) | `UI_INPUT_LOCALIZATION.md` §1.3 | começar sem desfoque; medir | 13 |
| R14 | Dependência de serviço de terceiros sem termos publicados | Alta | Médio | README | modo sem conta = original; nenhuma função do jogo depende do servidor | 06 |
| R15 | Classificações injustas (física a 60 FPS diferente) | Alta se ligadas | Baixo | `docs/PLANO.md` (pulo +3,6% a 60) | `leaderboard_block` com motivo | 10 |
| R16 | Atualização futura do RexLiveless ou do SDK muda nomes/semântica | Média | Alto | `SDK_COMPATIBILITY.md` §5 | revisão fixada (`ded903c`), subárvore vendorizada com patch registrado; testes de regressão | 03, 14 |
| R17 | Exceção de JSON não tratada numa thread do Guide | Baixa/Média | Alto (queda) | `SECURITY_AND_LICENSE.md` §5 | `try/catch`; teste com servidor falso | 06 |
| R18 | Atlas de fontes maior (Selawik 3 pesos × 2 tamanhos) | Baixa | Baixo | `src/ui.cpp:52-64` | medir VRAM | 13 |
| R19 | ª/º sem glifo na fonte do Guide | Certa se usados | Baixo | `UI_INPUT_LOCALIZATION.md` §3.2 | evitar nos textos ou fonte de reserva | 09 |
| R20 | Assets recriados (gamerpics, logos, aparência do 360) sem licença | Alta | Alto para distribuição | `SECURITY_AND_LICENSE.md` §2 | não distribuir; substituir por arte própria antes de qualquer release | 15 |

## 2. Problemas preexistentes do projeto — classificação

| Problema | Classificação | Justificativa e evidência |
|---|---|---|
| Alterações locais não versionadas (`presenter.cpp`, `pc_automation.cpp`) | **BLOCKS_INTEGRATION** | agora protegidas (`CHECKPOINT_VALIDATION.md`), mas integrar por cima de trabalho não commitado mistura mudanças e impede rollback limpo; resolver (commitar em branch própria ou descartar com decisão registrada) na Missão 01 |
| SDK privado (fork) | **BLOCKS_PUBLIC_RELEASE** | não impede a integração local; impede clone por terceiros (`BUILD_BASELINE.md` §5.5) |
| Submódulos modificados (links simbólicos materializados) | **NON_BLOCKING** | reproduzível por `tools/materialize_symlinks.py`; não deve ser commitado (`BUILD_BASELINE.md` §3.1) |
| Build não integralmente reproduzível | **BLOCKS_INTEGRATION** (parcial) | é preciso pelo menos um build limpo registrado e o `rex_version` correto antes de comparar "com × sem RexLiveless"; clone novo/outro PC → BLOCKS_PUBLIC_RELEASE (`BUILD_BASELINE.md` §5, §8) |
| Queda `0xC0000005` ao combinar `--screenshot` e `--self-test` | **BLOCKS_HOMOLOGATION** | a homologação do RexLiveless depende das ferramentas automáticas; hoje basta não combinar as opções (M00 §5.5); causa REQUIRES_INVESTIGATION |
| Código de saída 0 após falha | **BLOCKS_HOMOLOGATION** | o watchdog de 15 s devolve o código pedido (`banjotooie_app.cpp:870-891`), e `Finish` usa `TerminateProcess` (`pc_automation.cpp:470-478`); se a falha ocorre depois de um pedido de saída com 0, o teste "passa"; medir pela duração e pelo JSON, não só pelo código (memória do projeto) |
| Ausência de relatório JSON nesse cenário | **BLOCKS_HOMOLOGATION** | idem; o critério dos testes do novo plano exige JSON presente |
| Frame pacing marginal (máx. 33,0 ms) | **NON_BLOCKING** para integrar; **BLOCKS_HOMOLOGATION** da meta 4K/60 | a medição do Guide aberto/fechado precisa de linha de base estável |
| Sem comprovação de 4K/60 sustentado | **BLOCKS_HOMOLOGATION** (meta do produto) | M00 mediu 4K e 60 FPS em execuções diferentes |
| Controle físico não homologado | **BLOCKS_HOMOLOGATION** | o botão Guide e a navegação exigem controle físico |
| Cobertura PT-BR total pendente | **NON_BLOCKING** | independente do Guide; a tradução do Guide é missão própria |
| Comparação integral das mecânicas pendente | **NON_BLOCKING** | o RexLiveless não toca na física |
| Testes aprofundados de saves pendentes | **BLOCKS_INTEGRATION** | o Guide mexe na identidade que o jogo usa para decidir o dono do save; a bateria `tools/test_saves.py` precisa rodar verde antes e depois |
| Fidelidade de áudio pendente | **NON_BLOCKING** | o Guide não tem sons |
| `rebuild_check` pendente | **NON_BLOCKING** | verificação do Craft Anything (espera um jogo Unity; ver memória do projeto); não mede o RexLiveless |
| Dependências parcialmente fora do PATH | **NON_BLOCKING** (local) / **BLOCKS_PUBLIC_RELEASE** | os `.cmd` usam caminhos fixos (`BUILD_BASELINE.md` §3.2) |
| Understory MCP indisponível | **NON_BLOCKING** | evidências ficam locais (`BLOCKED_MCP`/`SYNC_PENDING`) |

**Precisam ser resolvidos ANTES da integração:** (1) destino do trabalho local não commitado; (2) build
limpo registrado + `rex_version`; (3) bateria de saves verde como linha de base; e, à parte do técnico,
(4) a permissão/licença do RexLiveless.
