# Relatório de regressão — Missão 03 × Missão 02

Binário avaliado: build padrão do commit `50833e6` (SDK `10a85dd`). Linha de base: Missão 02
(`docs/rexliveless/missao-02/REGRESSION_REPORT.md`, `_audit/out/m02/regressao/r2/`).

## 1. O que mudou no comportamento do jogo

| Ponto | M02 | M03 | Efeito observável |
|---|---|---|---|
| Destrutor do `ImGuiDialog` | não virtual (UB ao fechar diálogos XAM) | virtual | diálogos fecham liberando tudo; sem diferença visível |
| `KernelState::achievements()` | inexistente | devolve o gerenciador do port (mesmos dados) | nenhum |
| Metadados do `Runtime` | inexistentes | registro vazio (+ `bin/metadata` se existir — não existe) | nenhum |
| Encerramento | `ClearCatalog` → `Shutdown` do barramento | `Shutdown` → retira o gerenciador → `ClearCatalog` | nenhum (12/12) |
| Empacotamento | copia exe/DLL | confere o par antes (`check_abi_pair.py`) | para se o par for incoerente |

## 2. Testes funcionais

| Item | M02 | M03 | Situação |
|---|---|---|---|
| Camada (adaptadores) | 107/107 | **113/113** | ampliada, sem regressão |
| Sonda no jogo | 7/7 | **11/11** | ampliada |
| Smoke | 8/8 | **8/8** | igual |
| Self-test | 10/10 | **10/10** | igual |
| Self-test + captura | 11/11 | **11/11** | igual |
| `--self-test-f1` (menu F1) | 10/10 | **10/10** | igual |
| Interrupção | 14 + JSON | **14 + JSON** | igual |
| Encerramentos | 12/12 | **12/12** (7,7–8,8 s) | igual |
| PT-BR (estático/memória/visual) | 17/0/3, 29/0/0, 15/15 | **17/0/3, 29/0/0, 15/15** | igual |
| START → AJUDA E OPÇÕES → CONFIGURAÇÕES DE PC | preservado | **preservado** (visual `ajuda_e_opcoes`, `configuracoes`, `pausa_ajuda_e_opcoes`) | igual |
| Launcher | 64/64 | **64/64** | igual |
| Draw distance | 18/18 | **18/18** | igual |
| Saves / conquistas / monitores | PASS | **PASS** | igual |
| Matriz de vídeo | código 2 | **código 2** | igual |
| Originais | 36/36 | **36/36** | igual |
| Pasta pessoal | igual | **igual** | igual |

## 3. Desempenho

Primeira passada (`r1/perf`, 6 configurações): 30 FPS idêntico à M02 (30,0/s, 33,33 ms, p95 ~35,3 ms; auto-teste
8/10 — limite conhecido); 60 FPS com auto-teste **10/10** em todas, mas duas sessões abaixo do critério da M01
(1440p 59,1/s; 4K 57,8/s, p95 20,1 ms), por um quadro isolado de ~33 ms.

Investigação (não concluir pelos totais):

| Medição | 1080p ×2 | 1440p ×2 | 4K ×3 |
|---|---|---|---|
| M02 (r2) quadros/s · máx do frame_pacing | 59,7 · 19,8 ms | 60,0 · 20,3 ms | 60,0 · 21,4 ms |
| M03 r1 | 59,9 · 33,8 ms | 59,1 · 31,6 ms | 57,8 · 19,3 ms |
| M03 repetição 1 (r1c) | 59,9 · 19,2 ms | 59,5 · 33,4 ms | 59,2 · 33,5 ms |
| M03 repetição 2 (r1c) | 57,8 · 34,4 ms | 59,8 · 19,8 ms | 59,2 · 33,2 ms |

A/B intercalado agora, 1440p ×2, mesmas condições (`_audit/out/m03/regressao/ab/`):

| Rodada | **M01** (build isolado da linha de base) | **M03** |
|---|---|---|
| 1 | 59,7/s · máx 32,3 ms | 60,0/s · máx 19,3 ms |
| 2 | 59,7/s · máx 19,2 ms | 59,5/s · máx 19,1 ms |
| 3 | 59,1/s · máx 34,6 ms | 59,3/s · máx 33,2 ms |

O quadro isolado de ~33 ms aparece **também no binário da M01** (2 de 3 rodadas, contra 1 de 3 da M03): é
oscilação do ambiente nesta sessão (máquina com muitos builds/antivírus/disco cheio), não regressão da M03.
Nenhuma mudança da M03 roda por quadro (destrutor, gerenciador, metadados só são usados em eventos/consultas).
CPU, RAM e VRAM: dentro de ±1% da M02 (ex.: 4K 60 FPS RAM 1767 × 1757 MB, VRAM 997 × 997 MB).
Detalhe: `r1/perf_comparacao.json`, `r1c_resumo.json`, `ab_resumo.json`.

## 4. Física 30×60 (caso a caso)

| Execução | Comparações | Imagens | Fora |
|---|---|---|---|
| M01 | 74/84 | 4/8 | 5, 6, 20, 21, 42, 59, 60, 63, 66, 69 |
| M02 A / B (mesmo binário) | 72/84 / 78/84 | 3/8 / 3/8 | — |
| M03 A (`fisica-20261130-193150`) | 74/84 | 5/8 | 0, 5, 7, 20, 21, 24, 42, 59, 60, 63 |
| M03 B (`fisica-20261130-195126`, mesmo binário) | 77/84 | 5/8 | 0, 2, 21, 30, 42, 59, 60 |

- Fora nas 5 execuções: **21, 42, 59, 60** (percurso "parado" e ré — preexistentes desde a M01/M04).
- Único caso fora na M03 que nunca tinha saído: **2** (`0xAF andar vel_regime`, só na rodada B): diferença
  −2,68 contra tolerância 2,60, **menor** que a da M01 (−9,59, tolerância 11,26) — a tolerância soma a variação
  entre repetições daquela rodada (0,4) e ficou apertada.
- Imagem 7 (`0x1A7 fim`): fora em A (diferença 10–13%), dentro em B (8–14%, limite 22%); a M02-B já tinha 11,5%.
- O código de física, lógica e quadro não mudou. **Conclusão: FAIL geral preexistente, sem regressão
  atribuível à Missão 03.** Detalhe: `_audit/out/m03/regressao/fisica_r1.txt`.

## 5. `rebuild_check` (2026-11-30)

build **PASS**; captura **PASS** (2560×1440); self-test **PASS** (andar 719,8 u; pulo 112,3 u; HUD); créditos
**PASS**; mecânicas **incompleto** (a ferramenta não mede comportamento contra `mechanics.json`; igual às
missões anteriores).
