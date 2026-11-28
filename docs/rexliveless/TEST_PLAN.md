# Plano de testes — integração do RexLiveless

Data: 2026-11-28. Caminhos relativos à raiz `app/`. (Frente do subagente 05, interrompido por limite de uso
da API antes deste documento; escrito pelo orquestrador.) Estados: **EXECUTADO_HISTÓRICO** (com fonte; não
reexecutado nesta missão), **EXECUTADO_00B** (rodado nesta missão), **FUTURO**, **BLOQUEADO**. "Missão" =
novo plano (`IMPLEMENTATION_PLAN.md`).

## 1. Regras

1. Toda execução usa pastas isoladas (`--user_data_root`, `--cache_path` dentro de `_audit/out/…`); a
   pasta pessoal `Documentos\My Games\Banjo-Tooie XBLA` é fotografada (lista + SHA-256) antes e depois e
   tem de sair idêntica.
2. Os 36 arquivos do jogo são conferidos por SHA-256 no início e no fim (`_audit/verify_baseline.py` ou o
   passo `hashes_antes/depois` do `tools/smoke_port.ps1`).
3. Resultado só conta com JSON/log presente; código de saída sozinho não prova nada (o watchdog de saída
   devolve o código pedido; ver `RISK_ASSESSMENT.md`).
4. **4K/60 só é cumprido medindo, na mesma execução, saída 3840×2160 e ≥ 59 FPS com frametime estável**
   (média 16,7 ms ± < 2,5 ms, máximo ≤ 25 ms numa janela de 30 s de jogo livre). Uma captura 4K de uma
   execução + 60 FPS de outra não vale.
5. Cada teste roda com o RexLiveless **desligado** (linha de base) e **ligado**; as diferenças precisam ser
   explicadas.
6. Rede: nada de servidor real em teste automático; usar servidor falso local em `127.0.0.1` (a escrever
   na Missão 06) e `REXLIVELESS_MOCK=1` para a interface.

## 2. Matriz

| Teste | Ferramenta existente (arquivo / opção) | Critério mensurável | Estado | Missão |
|---|---|---|---|---|
| Build limpo | `tools/build_port.cmd all` + `tools/build_native.cmd` com `out/` vazio | exit 0; log completo arquivado; contagem de objetos | FUTURO (só incremental provado: `BUILD_BASELINE.md` §5) | 01 |
| Codegen reproduzível | `tools/build_port.cmd codegen` duas vezes | `generated/` byte a byte igual | FUTURO | 01 |
| Build com RexLiveless habilitado | CMake `-DBANJO_WITH_REXLIVELESS=ON` (a criar) | exit 0; avisos novos listados | FUTURO | 03 |
| Build com RexLiveless desabilitado | padrão `OFF` | exe com mesmo conjunto de imports que a linha de base (`llvm-objdump -p`) | FUTURO | 03 |
| Compilação isolada dos fontes do RexLiveless | `clang++ -fsyntax-only` com as flags de `out/native/build.ninja` | lista de erros = lista de APIs da `COMPATIBILITY_MATRIX.md` | FUTURO (NOT_RUN em 00B) | 02 |
| Substituição de símbolos no link | teste mínimo `_audit/out/m00b/linktest/` | import some da tabela quando definido no exe | **EXECUTADO_00B** (PASS) | — |
| Inicialização | `--self-test` (passo `boot`), `tools/smoke_port.ps1` | 121+ quadros; estágios até `first_guest_frame` | EXECUTADO_HISTÓRICO (M00: PASS) | 04 |
| Encerramento / shutdown sem queda | laço de ~64 execuções `--screenshot … --screenshot_seconds 6` (método da M00 r9) | 64/64 sem processo vivo após 15 s, sem minidump; duração ≈ normal | FUTURO com RexLiveless | 04 |
| Códigos de saída corretos | smoke (`preflight` 0/2/3; falha provocada) | códigos esperados + JSON | EXECUTADO_HISTÓRICO (M00 8/8) | 04, 14 |
| Verificação dos originais do Guide | log de inicialização | 46/46 `CallOriginal` resolvidos, senão Guide desligado | FUTURO | 04 |
| Xbox Guide abre/fecha (F10, botão) | sonda nova `--probe-guide` (no padrão das `--probe-*`) | abre ≤ 1 quadro após a tecla; `IsOpen()`; entrada do jogo bloqueada; fecha e devolve a entrada | FUTURO | 05 |
| Autenticação | servidor falso local | login, token gravado em `dados\guide`, logout apaga | FUTURO | 06 |
| Funcionamento offline | sem conta; integração desligada; rede cortada | `--self-test` 10/10 igual à linha de base; nenhuma requisição | FUTURO | 06 |
| Falhas de rede | servidor falso com atraso 6 s, HTTP 500, JSON inválido, certificado inválido | nenhum quadro > 100 ms; sem queda; estado local inalterado | FUTURO | 06 |
| Troca de perfis / logout | servidor falso, 2 contas | pasta do save inalterada (SHA-256); `conquistas.txt` inalterado | FUTURO | 07 |
| XUID | sonda que lê o que o jogo recebe de `XamUserGetXUID` (máscaras 1 e 7) | offline = `B13EBABEBABEBABE` sempre; online só com bit online | FUTURO | 07 |
| Saves existentes | `python -I tools/test_saves.py --corpus _audit/out/m04/B/corpus-reais` (18 cenários) | 18/18 com e sem conta | EXECUTADO_HISTÓRICO sem RexLiveless (M04-B); FUTURO com | 07 |
| Saves novos / backups / restauração | `tools/test_saves.py`; `--make-advanced-save` | save criado em `B13EBABEBABEBABE/…`; backups em `dados\backups`; restauração igual | idem | 07 |
| Mensagem `0xA3` nunca aparece | sonda de abertura de save com conta | `is_creator` = 1 em todas as chamadas (log) | FUTURO | 07 |
| Conquistas locais | `--self-test` (passo `tracker`/conquistas), `pc::achievements::SimulateUnlock` | `conquistas.txt` idêntico com e sem Guide | EXECUTADO_HISTÓRICO sem; FUTURO com | 08 |
| Conquistas online | servidor falso | 1 toast por desbloqueio; relatório com id/data corretos; envio retroativo só após confirmação | FUTURO | 08 |
| Controle físico | manual assistido ou BLOQUEADO sem hardware | botão Guide, navegação, vibração intacta | BLOQUEADO (sem homologação, M00) | 05, 14 |
| Controle virtual | `--port_test_input`, `scripted_input` | navegação completa do Guide por pad virtual | FUTURO | 05 |
| Teclado / mouse | sonda + `SetKeyboardPad` | F10, setas, Enter/Esc; mouse nas blades | FUTURO | 05 |
| Menu START (CONFIGURAÇÕES DE PC) | `--self-test` passo `pcmenu`; `tools/test_traducao.ps1` passo 4b | igual à linha de base (5 entradas; PC por último, ícone 13) | EXECUTADO_HISTÓRICO; FUTURO com Guide | 05, 14 |
| Menu F1 | `--self-test-f1` (120 s) | abre página de PC e volta; sem conflito com F10 | FUTURO | 05 |
| 1080p / 1440p / 4K, janela/sem bordas/tela cheia | `tools/test_display_modes.py` (matriz 9/9 da M04) | Guide legível e escalado; sem queda; 9/9 | EXECUTADO_HISTÓRICO sem Guide (9/9); FUTURO com | 05, 13 |
| Resolução interna | `internal_scale` (pc_settings) | captura com tamanho esperado | EXECUTADO_HISTÓRICO | 13 |
| 30 e 60 FPS | `fps60`/`lock60`; `tools/m04/fisica_30x60.py` | física igual à linha de base | EXECUTADO_HISTÓRICO (71/80) | 13 |
| Frame pacing / VSync / tearing | `--self-test` passo `frame_pacing`; `host_vsync` | ver regra 4; com Guide fechado igual à base; aberto ≤ +1 ms médio | FUTURO | 13 |
| Desempenho (CPU, GPU, RAM, VRAM, latência, frametime) | estatísticas F3 / `perf_log_csv` do SDK; contadores do Windows (`typeperf`); PresentMon se instalado (NOT_VERIFIED) | Guide fechado: Δ ≤ 2% CPU/GPU, Δ RAM ≤ 50 MB, Δ VRAM ≤ 64 MB; aberto em 4K: ≥ 59 FPS | FUTURO | 13 |
| Física e mecânicas | `tools/m04/bateria.py` (regressão de um comando) | igual à linha de base | EXECUTADO_HISTÓRICO; FUTURO com | 14 |
| Tradução PT-BR do jogo | `tools/test_traducao.ps1` (15 referências, IoU ≥ 0,75) | 15/15 com Guide ligado | EXECUTADO_HISTÓRICO (M00 PASS) | 09, 14 |
| Tradução PT-BR do Guide | varredura de chaves + capturas | 0 textos visíveis sem chave; capturas 1080p/4K | FUTURO | 09 |
| Inglês | versão global (`--game_data_root` da pasta global) | jogo e Guide em inglês | FUTURO | 09 |
| Portabilidade | `python -I tools/launcher/testar_launcher.py --jogo <pasta>` (64/64 em 2026-11-17) | + casos: opção desligada por padrão, argumento, exportação sem token | EXECUTADO_HISTÓRICO; FUTURO com casos novos | 11 |
| Integridade dos arquivos originais | SHA-256 dos 36 arquivos | 36/36 antes e depois | **EXECUTADO_00B** (fim da missão, `FINAL_REPORT.md`) | todas |
| `rebuild_check` (Craft Anything) | ferramenta do Craft | build + captura + self-test passam; a parte "mecânicas"/Unity não se aplica ao projeto nativo | EXECUTADO_HISTÓRICO (4/5 em rodadas anteriores) | 14 |

## 3. Medição de desempenho do Guide

- Cenário fixo: mesmo save de teste, mesmo mapa, câmera parada, 30 s de jogo livre.
- Três rodadas: RexLiveless desligado; ligado e fechado; ligado e aberto (blade de conquistas).
- Registro: `perf_log_csv` (frametime por quadro), `typeperf` (CPU do processo, memória privada),
  contadores de GPU do Windows (`\GPU Engine(*)\Utilization Percentage`, `\GPU Process Memory(*)\Dedicated Usage`).
- Em 1080p, 1440p e 4K. Latência de entrada: tempo entre a tecla F10 injetada e o primeiro quadro com o
  Guide (sonda).

## 4. Testes negativos obrigatórios

Rede cortada · servidor falso lento (6 s) · HTTP 500 · JSON inválido/truncado · certificado autoassinado ·
token expirado · `REXLIVELESS_SERVER=http://` remoto (deve ser recusado no produto) · export ausente no
runtime (simular nome trocado → Guide deve se desligar sozinho e o save abrir normalmente).
