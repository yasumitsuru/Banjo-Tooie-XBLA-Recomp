# Plano de implementação incremental — RexLiveless

Data: 2026-11-28. Caminhos relativos à raiz `app/`. Estes números pertencem ao **plano de integração do
RexLiveless** e não substituem as missões históricas do projeto (M01–M04 e as de `docs/PLANO.md`).
Estratégia: B + D (`INTEGRATION_STRATEGY.md`). Arquitetura: `ARCHITECTURE.md`. Testes: `TEST_PLAN.md`.

## 0. Ordem e por quê

```
00 ✓ ─ 00B ✓ ─ 01 linha de base ─┬─ 02 camada de compatibilidade ─ 03 dependência e build ─ 04 início/encerramento
                                 └─ 01B licença (não técnica; gate da 03)
04 ─ 05 Guide/UI/entrada ─ 06 perfis/XUID/saves (mock) ─ 07 offline + login opcional ─ 08 conquistas
08 ─ 09 PT-BR ─ 10 social/online ─ 11 launcher ─ 12 RexGlass (opcional) ─ 13 desempenho/segurança ─ 14 homologação ─ 15 build final
```

Mudança em relação à proposta inicial: **perfis/XUID/saves (06) vem antes do login (07)**, porque fazer
login muda a identidade que o jogo usa para decidir se pode abrir o save (`PROFILE_XUID_SAVES.md` §3); a
segurança do save tem de estar provada com o backend falso antes de qualquer conta real. E entra a **01B
(licença)**, sem a qual a 03 em diante não pode incorporar o código.

Campos de cada missão: Objetivo · Escopo · Pré-requisitos/dependências · Arquivos/funções · Alterações e
estratégia · Riscos/mitigações · Complexidade · Subagentes/paralelização · Checkpoint · Aceitação · Testes ·
Evidências · Rollback · Bloqueio · Conclusão.

---

### 00 — Auditoria geral — CONCLUÍDA
`docs/MISSAO_00_AUDITORIA.md` (commit `d4efda5`).

### 00B — Auditoria do RexLiveless — CONCLUÍDA (esta)
`docs/rexliveless/*`, checkpoint `checkpoint/pre-rexliveless-00b-20261127-104845`.

### 01 — Estabilização da linha de base e build reproduzível
- **Objetivo:** uma linha de base limpa e reproduzível para comparar "com × sem RexLiveless".
- **Escopo:** decidir o destino de `presenter.cpp` e `pc_automation.cpp` (commitar em branch própria no
  SDK e no projeto, com mensagem que diga que são de medição, ou descartar com registro); corrigir o
  `rex_version` (`SOURCE_DIR` em `rexglue-sdk/CMakeLists.txt:140`); build limpo registrado; reconstruir
  `rexglue.exe` do SDK atual e comparar o codegen; rodar a bateria de saves.
- **Pré-requisitos:** checkpoint 00B (feito). **Dependências:** nenhuma.
- **Arquivos:** `rexglue-sdk/CMakeLists.txt`, `rexglue-sdk/src/ui/presenter.cpp`,
  `banjotooie-recomp/src/pc/pc_automation.cpp`, `tools/build_native.cmd` (chamar `materialize_symlinks.py`),
  logs em `_audit/out/rl01/`.
- **Riscos:** codegen diferente com o gerador novo → comparar `generated/` antes de usar; tempo de build.
- **Complexidade:** média. **Subagentes:** 2–3 (build/codegen; saves/self-test; revisão de diff), sem
  escrita concorrente no Git (só o orquestrador commita).
- **Checkpoint:** `refs/checkpoints/rl01-inicio`.
- **Aceitação:** árvore limpa (`git status` vazio fora de `_audit/`); build do zero exit 0 com log;
  versão do runtime = versão do SDK; `--self-test` 10/10; `tools/test_saves.py` 18/18; smoke 8/8; 36/36.
- **Rollback:** `git revert` dos commits da missão; tag 00B.
- **Bloqueio:** build do zero falhar por causa externa (toolchain) → BLOCKED_ENVIRONMENT.
- **Conclusão:** relatório `docs/rexliveless/RL01-RELATORIO.md`.

### 01B — Licença e permissões (paralela à 01; não técnica)
- **Objetivo:** permissão por escrito para usar, modificar e incorporar o RexLiveless (e RexGlass) — e saber
  as condições para distribuir.
- **Escopo:** mensagem respeitosa aos autores (SolarCookies; e, para as partes deles, MadLadMikael, Marco
  Andronaco, MaxDeadBear) pedindo uma licença (MIT ou BSD-3, compatível com o SDK); perguntar sobre os
  arquivos derivados do Xenia Canary, os gamerpics e `Jlnrtht.jpeg`; termos e privacidade do servidor.
  Registrar a resposta em `docs/rexliveless/LICENCA-RESPOSTA.md` e em `CREDITS.md`.
- **Quem faz:** a pessoa dona do projeto (envio público/conta própria). O agente só prepara o texto.
- **Aceitação:** licença publicada no repositório upstream **ou** permissão escrita arquivada.
- **Bloqueio:** sem resposta → 03 em diante só como protótipo local isolado, nada commitado no repositório
  público, nada distribuído (BLOCKED_LICENSE).

### 02 — Camada de compatibilidade com o SDK
- **Objetivo:** fazer os fontes do `ded903c` compilarem (`-fsyntax-only`) contra o SDK local sem mudar o SDK.
- **Escopo:** `banjotooie-recomp/src/liveless/liveless_compat.h` (aliases e constantes:
  `copy_and_swap_truncating`, `X_USER_XUID_ONLINE`, `X_CREATE_FRIENDS_ENUMERATOR`, `X_ONLINE_FRIEND`),
  `achievement_adapter` (interface `achievements()` do upstream sobre `pc::achievements`), `icon_cache`
  (XDBF), ponte para `WantsUIInputMode` → `SetBlockedCallback`. Medir com `clang++ -fsyntax-only` (flags
  de `out/native/build.ninja`) sobre uma **cópia isolada** do RexLiveless.
- **Dependências:** 01. (Compilar para estudo numa cópia isolada não incorpora código; a incorporação é a 03.)
- **Funções:** `KernelState::achievements()` (substituto), `ListAchievements`, `IsUnlocked`,
  `GetUnlockTime`, `RegisterUnlockCallback`, `UnregisterCallback`, `AchievementIconCache`.
- **Riscos:** o adaptador precisar de patch no RexLiveless (chamada a `REX_KERNEL_STATE()->achievements()`)
  → resolver com uma função livre no patch D.
- **Complexidade:** média. **Subagentes:** 2 (adaptador de conquistas; compat/sintaxe) com arquivos distintos.
- **Checkpoint:** `refs/checkpoints/rl02-inicio`.
- **Aceitação:** 38/38 `.cpp` do RexLiveless passam `-fsyntax-only` com os patches mínimos listados;
  testes unitários do adaptador (conversão de data local → FILETIME, lista vazia, arquivo ausente).
- **Rollback:** a camada é código novo, fora do build padrão: remover a pasta.

### 03 — Integração da dependência e compilação
- **Objetivo:** o exe compila e linka com o RexLiveless, e continua idêntico sem ele.
- **Escopo:** cópia fixada em `thirdparty/RexLiveless` (`ded903c`, com `patches/`), opção CMake
  `BANJO_WITH_REXLIVELESS` (padrão `OFF`), `rexglue_guide_attach(banjotooie)` depois de
  `rexglue_setup_target`, regra de include do ImGui por arquivo (`banjotooie-recomp/CMakeLists.txt:96-103`),
  excluir do `GLOB` de assets os arquivos sem licença clara (`Jlnrtht.jpeg`, gamerpics) se a 01B não os liberar.
- **Dependências:** 01, 01B (permissão), 02.
- **Riscos:** símbolo duplicado inesperado (o teste de link diz que não), avisos de NUL em `http.cpp`.
- **Complexidade:** média. **Subagentes:** 1–2.
- **Checkpoint:** `refs/checkpoints/rl03-inicio`.
- **Aceitação:** build `OFF` = mesmo conjunto de imports e mesmo comportamento (`--self-test` 10/10);
  build `ON` exit 0; `llvm-objdump -p` mostra os 46 `__imp__` fora da tabela de importação.
- **Rollback:** opção `OFF`; `git revert`.

### 04 — Inicialização, encerramento, interruptor e guarda
- **Objetivo:** o Guide sobe e desce sem afetar o jogo; tudo desligável em tempo de execução.
- **Escopo:** `liveless_bridge` (`--rexliveless`, padrão `false`), `guard::CheckOriginals()` (46/46 ou
  desliga), `OnConfigureFonts`, `Install` no fim de `OnCreateDialogs`, `Shutdown` primeiro no `OnShutdown`
  com tempo limite; patch `guest::Enabled()`.
- **Arquivos:** `banjotooie-recomp/src/banjotooie_app.{h,cpp}`, `src/liveless/*`.
- **Riscos:** travamento ao sair (histórico) → laço de 64 saídas.
- **Complexidade:** média. **Checkpoint:** `refs/checkpoints/rl04-inicio`.
- **Aceitação:** desligado: `--self-test` 10/10 e smoke 8/8 iguais à 01; ligado sem conta: idem; 64/64
  saídas limpas; log com "46/46 originais".
- **Rollback:** interruptor `false`; opção de build `OFF`.

### 05 — Xbox Guide, renderização e controles
- **Objetivo:** abrir/fechar e navegar o Guide sem quebrar F1, START e o menu de PC.
- **Escopo:** F10 (`bind_guide`), `guide_button` com o interruptor, `SetBlockedCallback` combinado,
  `SetKeyboardPad`, pausa do jogo ao abrir fora de cenas, `show_setting`/`save_settings` (esconder cvars de
  vídeo/janela), escala em 1080p/1440p/4K, modos de janela; sem desfoque.
- **Dependências:** 04. **Subagentes:** 2 (sondas/entrada; vídeo/escala) + revisão.
- **Riscos:** R07, R11, R12 (`RISK_ASSESSMENT.md`).
- **Aceitação:** sonda `--probe-guide` PASS; `pcmenu` do self-test igual; `--self-test-f1` PASS;
  `tools/test_display_modes.py` 9/9 com o Guide aberto; controle físico: BLOQUEADO até haver hardware.
- **Rollback:** interruptor.

### 06 — Perfis, XUID e saves (com backend falso)
- **Objetivo:** provar que nenhuma situação de conta altera, move ou apaga saves.
- **Escopo:** `REXLIVELESS_MOCK=1` e servidor falso local; não transmitir `XN_SYS_SIGNINCHANGED` com
  partida em andamento; sonda de `XamUserGetXUID`/`XamContentGetCreator`; bateria de saves com conta.
- **Dependências:** 04, 05. **Subagentes:** 2 (sondas; bateria de saves).
- **Riscos:** R02, R06.
- **Aceitação:** `tools/test_saves.py` 18/18 com e sem conta; mensagem `0xA3` nunca exibida;
  `is_creator` = 1 em 100% das chamadas; pasta do save com SHA-256 igual após carregar/salvar a mesma cena;
  pasta pessoal intocada.
- **Rollback:** interruptor; backups.
- **Bloqueio:** qualquer `is_creator` = 0 → missão FAIL, integração não avança.

### 07 — Funcionamento offline e autenticação opcional
- **Objetivo:** login real opcional, sem efeito quando não há rede ou conta.
- **Escopo:** `sign_in_at_startup = false`; `https://` obrigatório fora de `127.0.0.1`; `try/catch` nas
  threads; leitura de estatísticas assíncrona ou bloqueada; consentimento na primeira ativação;
  `data_dir` em `<user_data>/guide`.
- **Dependências:** 06, 01B (termos do servidor). **Subagentes:** 2 (servidor falso/negativos; patches).
- **Aceitação:** testes negativos de `TEST_PLAN.md` §4 todos PASS; nenhum quadro > 100 ms por rede.
- **Rollback:** interruptor.

### 08 — Conquistas e Gamerscore
- **Objetivo:** toast e envio das conquistas a partir de `pc::achievements`.
- **Escopo:** `achievement_adapter` conectado; lista de ouvintes no port; envio retroativo com confirmação;
  ícones do XDBF; desligar `UploadAchievementIcons`.
- **Dependências:** 07. **Aceitação:** `conquistas.txt` idêntico com e sem Guide; 1 toast por desbloqueio;
  relatório do servidor falso com ids/datas certos.
- **Rollback:** interruptor.

### 09 — Tradução integral PT-BR do Guide
- **Objetivo:** Guide em PT-BR (≈ 212+ textos) com inglês preservado.
- **Escopo:** tabela `locale/`, `T()/TF()`, idioma pelo `pc_lang`/launcher, erros do servidor por código,
  ª/º evitados ou fonte de reserva, teste de cobertura de chaves e capturas.
- **Dependências:** 05 (pode começar em paralelo com 06–08, arquivos distintos). **Subagentes:** 2–3
  (extração/tabela; capturas/IoU).
- **Aceitação:** 0 textos visíveis sem chave; capturas 1080p/4K sem corte; jogo PT-BR 15/15 no
  `tools/test_traducao.ps1`.

### 10 — Funcionalidades sociais e online
- **Objetivo:** amigos, mensagens, notificações, presença no Guide; classificações só se aprovadas.
- **Escopo:** classificações bloqueadas por `leaderboard_block` até decisão da pessoa (física a 60 FPS);
  investigar a entrada CLASSIFICAÇÕES da pausa; sem multiplayer online.
- **Dependências:** 07. **Aceitação:** fluxos sociais contra servidor falso; classificações nunca gravam
  com o bloqueio ativo.

### 11 — Launcher portátil
- **Objetivo:** ligar/desligar pelo launcher; dados relativos; exportação sem token.
- **Arquivos:** `launcher/Core.cs`, `launcher/Lang.cs`, `tools/launcher/testar_launcher.py`.
- **Dependências:** 04, 07. **Aceitação:** suíte do launcher verde + casos novos (padrão desligado,
  argumento, exportação sem `account.json`).

### 12 — RexGlass (opcional)
- **Dependências:** 05, 01B (RexGlass também sem licença). **Aceitação:** Guide igual com e sem RexGlass;
  custo medido em 4K. A ausência não bloqueia nada.

### 13 — Desempenho, segurança e estabilidade
- **Escopo:** medições de `TEST_PLAN.md` §3; desfoque opcional por GPU; revisão de segurança (token,
  DPAPI opcional, redirecionamentos); 4K/60 na mesma execução.
- **Aceitação:** limites da matriz (Δ CPU/GPU ≤ 2% fechado; ≥ 59 FPS aberto em 4K).

### 14 — Homologação e regressão
- **Escopo:** bateria completa (`tools/m04/bateria.py`, smoke, self-test, tradução, saves, vídeo,
  launcher, física 30×60) com o RexLiveless desligado e ligado; controle físico (se houver hardware).
- **Aceitação:** tudo igual à linha de base da 01; diferenças explicadas.

### 15 — Build final e preparação para distribuição
- **Escopo:** pacote portátil sem arquivos do jogo; licenças em `LICENCAS\`; créditos obrigatórios
  (u/EKAJ13, xboxgamer.pics, Selawik/OFL, Kenney, nlohmann, Xenia); assets sem licença substituídos.
- **Bloqueio:** sem licença do RexLiveless e da base `iron-jay/banjo_tooie_xbla_recomp` → distribuição
  pública BLOQUEADA; o pacote só para uso privado.

## 1. Próxima missão

**Missão 01 — Estabilização da linha de base e build reproduzível** (com a 01B, licença, em paralelo pela
pessoa). Objetivo: árvore limpa, build do zero registrado, versão do SDK correta, bateria de saves e
self-test verdes. Dependências: só o checkpoint 00B. **Por que antes das demais:** hoje o resultado 10/10
depende de duas alterações não commitadas e o build só foi provado em modo incremental; sem uma linha de
base limpa não há como saber se uma diferença depois da integração vem do RexLiveless ou do estado da
árvore, e o rollback ficaria misturado.
