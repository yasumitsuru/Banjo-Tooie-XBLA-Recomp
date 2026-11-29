# Relatório de regressão — Missão 02 × linha de base da Missão 01

Binário avaliado: build padrão do commit `7045e66` (RexLiveless desligado; camada própria ligada).
Linha de base: Missão 01 (`docs/rexliveless/missao-01/TEST_RESULTS.md`, `FRAME_PACING_BASELINE.md`).

## 1. O que mudou no comportamento do jogo

| Ponto | Antes (M01) | Agora (M02) | Efeito observável |
|---|---|---|---|
| Bloqueio de entrada | callback do SDK → `pc::menu::BlocksGameInput()` | callback → `InputGate` → fonte `pc_menu` (a mesma função) | nenhum (mesma resposta; < 2 µs por consulta) |
| Conquista obtida | grava `conquistas.txt`, registro de sessão | igual + `Publish` no barramento (sem consumidores: só contado, nenhuma thread criada) | nenhum |
| Catálogo | — | `SetCatalog` registrado na abertura; limpo no encerramento | nenhum |
| Encerramento | — | `ClearCatalog` + `Shutdown(500 ms)` do barramento (sem thread: imediato) | nenhum (12/12, 7,5–8,8 s) |
| Linha de comando | — | `--probe-rexliveless-compat` (só quando pedida) | nenhum |

## 2. Testes funcionais (todos com o binário final)

| Item | M01 | M02 | Situação |
|---|---|---|---|
| Build nativo / codegen | PASS / carimbo OK | PASS / carimbo OK | igual |
| Smoke | 8/8 | **8/8** | igual |
| Self-test | 10/10 | **10/10** | igual |
| Self-test + captura | 11/11 | **11/11** | igual |
| `--self-test-f1` | 10/10 | **10/10** | igual |
| Interrupção | código 14 + JSON | **código 14 + JSON** | igual |
| Encerramento | 12/12 | **12/12** | igual |
| PT-BR | 17/0/3, 29/0/0, visual 15/15 | **17/0/3, 29/0/0, visual 15/15** | igual |
| Launcher | 64/64 | **64/64** | igual |
| Distância de desenho | 18/18 | **18/18** | igual |
| Saves (`test_saves.py --rapido`) | PASS | **PASS** | igual |
| Conquistas (menu principal e pausa) | PASS | **PASS** | igual |
| Monitores / DPI | PASS | **PASS** | igual |
| Matriz de vídeo | código 2 (limite físico) | **código 2** | igual |
| Originais | 36/36 | **36/36** em todas as partes | igual |
| Pasta pessoal de saves | igual | **igual** (início = fim em todas as partes) | igual |
| START → AJUDA E OPÇÕES → CONFIGURAÇÕES DE PC | preservado | **preservado** (auto-teste e tradução visual) | igual |

## 3. Desempenho (`perf_run.ps1`, mesma máquina)

`_audit/out/m02/regressao/r2/perf_comparacao.json` (M01 = `_audit/out/m01/perf/`).

| Configuração | Self-test M01 → M02 | Sessão (quadros/s, quadro, p95) M01 → M02 | CPU % | RAM MB | VRAM MB |
|---|---|---|---|---|---|
| 1080p ×2 60 FPS | 10/10 → 10/10 | 59,5 / 16,80 / 19,47 → **59,7 / 16,73 / 19,32** | 21,7 → 21,8 | 1321 → 1324 | 617 → 617 |
| 1440p ×2 60 FPS | 10/10 → 10/10 | 59,8 / 16,73 / 19,15 → **60,0 / 16,66 / 19,05** | 21,9 → 21,6 | 1319 → 1312 | 617 → 617 |
| 4K ×3 60 FPS | 10/10 → 10/10 | 59,7 / 16,76 / 19,17 → **60,0 / 16,67 / 19,18** | 21,6 → 21,4 | 1769 → 1757 | 997 → 997 |
| 1080p ×2 30 FPS (F1) | 8/10 → 8/10 | 30,0 / 33,33 / 35,20 → **30,0 / 33,33 / 35,29** | 20,8 → 20,5 | 1309 → 1314 | 614 → 616 |
| 1440p ×2 30 FPS (F1) | 7/10 → 8/10 | 30,0 / 33,33 / 35,46 → **30,0 / 33,33 / 35,22** | 20,5 → 20,3 | 1324 → 1312 | 616 → 616 |
| 4K ×3 30 FPS (F1) | 7/10 → 8/10 | 30,0 / 33,33 / 35,24 → **30,0 / 33,33 / 35,25** | 20,3 → 20,3 | 1758 → 1760 | 997 → 997 |

Critérios da M01 (§5 de `FRAME_PACING_BASELINE.md`): a 60 FPS ≥ 59,4/s, desvio < 2,5 ms (M02: 0,91–1,08 ms),
p95 ≤ 20 ms; a 30 FPS 30,0/s de lógica e 60/s na tela; CPU/RAM/VRAM dentro de +10% (M02: −0,7% a +0,4%).
**Todos atendidos.** O self-test a 30 FPS segue reprovando passos por orçamento de tempo (limitação conhecida
da M01, não regressão).

## 4. Física 30×60 (comparação caso a caso)

| Execução | Comparações | Imagens | Fora (comparações) |
|---|---|---|---|
| M01 (`fisica-20261128-233825`) | 74/84 | 4/8 | 5, 6, 20, 21, 42, 59, 60, 63, 66, 69 |
| M02 execução A (`fisica-20261129-160809`) | 72/84 | 3/8 | 0, 7, 20, 21, 24, 30, 42, 59, 60, 63, 68, 69 |
| M02 execução B, **mesmo binário** (`fisica-20261129-162748`) | **78/84** | 3/8 | 21, 24, 42, 59, 60, 63 |
| Histórico M04 | 71/80 | 3/8 | — |

- Fora nas três: 21, 42, 63 (percurso "parado" de 0x127, 0xD6, 0x1A7) e 59, 60 (ré em 0xD6) — as mesmas
  falhas preexistentes da M01/M04.
- Os demais casos entram e saem entre execuções do **mesmo** binário (A 72/84 × B 78/84): a tolerância de
  cada medida soma a variação entre as repetições daquela execução (`tools/m04/fisica_30x60.py:11-20`; imagens: 1,5 × a maior diferença entre repetições + 2 pontos), e as
  medidas de 30 FPS são praticamente iguais em todas (ex.: `media30` 3,776 / 946,8 / 9,291 repetidos).
  Detalhe por caso: `_audit/out/m02/regressao/r2/fisica_caso_a_caso.txt`.
- Imagens de 0xD6 (câmera, fim): a diferença 30×60 é a **mesma** da M01 (câmera 9,08%; fim 14–17% contra
  16–39% na M01). Na M01 elas passaram porque as repetições daquela rodada variaram 23–28% e alargaram o
  limite (36–44%); nas duas rodadas da M02 as repetições ficaram estáveis (0–1%) e o limite caiu para 2–3,6%.
- O código de física, de lógica e de quadro não foi tocado nesta missão; o único caminho novo no laço de
  entrada é a porta (`InputGate`), que responde "não bloqueia" como antes.

**Conclusão: FAIL geral preexistente, sem regressão atribuível à Missão 02.**

## 5. `rebuild_check` (Craft Anything, 2026-11-29)

build **PASS**; captura **PASS** (2560×1440); self-test **PASS** (andar 719,8 u, pulo 112,3 u, HUD);
créditos **PASS**; "mecânicas" **incompleto** (o Craft não mede comportamento contra `mechanics.json`;
igual à M01, outra rodada não resolve).
