# Resultados dos testes — Missão 03

Binário de homologação (build padrão, RexLiveless **desligado**), do commit `50833e6` com SDK `10a85dd`
(0.8.1.28-dev.g10a85dd): `banjotooie.exe` `99596eca…ac6bf`, `rexruntime.dll` `70f9cbab…ba277b`
(`_audit/out/m03/binarios_homologacao.sha256`). O `rebuild_check` recompilou o mesmo commit depois
(`7eee696a…`/`3e11b22b…`; par conferido pelo `check_abi_pair.py`). Regressão: `_audit/out/m03/regressao/r1/` (partes retomáveis,
perfis isolados) + `r1b` (2ª física) + `r1c`/`ab` (desempenho repetido e A/B).

| # | Teste | Ferramenta | Resultado | Evidência |
|---|---|---|---|---|
| 1 | Validação do checkpoint M02 | bundles/hash/ancestralidade | **PASS** | `_audit/out/m03/checkpoint_m02_validacao.log` |
| 2 | Checkpoint M03 + recuperação isolada | `checkpoint_m03.sh` | **PASS** | `_audit/out/m03/checkpoint_20261129-211217.log` |
| 3 | Integridade Git | `git fsck` (vivos, restaurados, SDK após commits) | **PASS** | idem; sessão |
| 4 | Build limpo do SDK + codegen + nativo (clone isolado do HEAD) | `build_isolado_m03.sh` | **PASS** (251 s + 12 s + 458 s); código gerado idêntico ao da árvore principal (só versão/carimbo diferem); par exe/DLL OK | `_audit/out/m03/iso/A.log`, `A_generated_diff.txt` |
| 5 | Build nativo de homologação | `tools\build_native.cmd` | **PASS** código 0; carimbo do codegen OK; `[abi] OK` | `_audit/out/m03/build_native_final.log` |
| 6 | G1 destruição polimórfica | Catch2 `imgui_dialog_test` (7) + sonda `g1_dialogos` | **PASS**; 24/24 destrutores de derivados no ImGuiDrawer real | `_audit/out/m03/sdk_tests/unit_tests.xml`; sonda |
| 7 | G2 conquistas | Catch2 `achievement_manager_test` + `gerenciador:`/`conquistas:` (23) + sonda `g2_conquistas_sdk` | **PASS** | idem |
| 8 | G3/G4 metadados | Catch2 `metadata_test` (25) + sonda `g3_metadados`/`g4_embutidos` | **PASS** (1 SKIP: symlink de pasta exige privilégio) | idem |
| 9 | Suíte do SDK completa | `sdk_testes.cmd` (build limpo, tests ON) | 38 casos novos sem falha; **15 falhas preexistentes** (`MigrationScan`, `FunctionDispatcher`) idênticas às do SDK do checkpoint | `_audit/out/m03/sdk_testes_comparacao.txt`, `sdk_base/` |
| 10 | ABI | llvm-nm/readobj/objdump + `check_abi_pair.py` | **PASS** (detalhes em `ABI_VALIDATION.md`); pares cruzados M01×M03 detectados como incoerentes | `_audit/out/m03/abi_validacao.txt` |
| 11 | RexLiveless: sintaxe | `compilar_upstream_m03 sintaxe` | **38/38** | `_audit/out/m03/compile/m03_sintaxe/` |
| 12 | RexLiveless: objetos | `compilar_upstream_m03 objeto` | **38/38** | `_audit/out/m03/compile/m03_obj/` |
| 13 | Linkedição experimental | `linkar_experimental` | **0 não resolvidos, 0 duplicados** (com o adaptador próprio do ícone) | `_audit/out/m03/experimental/exp2/` |
| 14 | Carregamento/execução com o RexLiveless | — | **NOT_RUN (BLOCKED_LICENSE)** | — |
| 15 | Camada de compatibilidade | `tools\test_rexliveless_compat.cmd` | **PASS 113/113** (M02: 107) | regressão `compat_unit.log` |
| 16 | Sonda no jogo | `--probe-rexliveless-compat` | **PASS 11/11** (7 da M02 + g1..g4) | `_audit/out/m02/sonda/regressao_r1/compat.json` |
| 17 | Smoke | `smoke_port.ps1 -ShotSeconds 75` | **PASS 8/8**, 36/36 | `r1/smoke.log` |
| 18 | Self-test | bateria `autoteste` | **PASS 10/10** | `_audit/out/m04/F/bateria-20261130-191302/` |
| 19 | Self-test + captura / F1 / interrupção | `testes_saida.sh` | **11/11** código 0; F1 **10/10**; interrupção código 14 + JSON | `r1/saida/resumo.txt` |
| 20 | Encerramentos consecutivos | idem | **PASS 12/12** | idem |
| 21 | Saves / conquistas / monitores | bateria | **PASS** (painel do Xbox 0 vezes; pasta pessoal igual no início e no fim) | bateria `…191302` |
| 22 | Draw distance | bateria `mundos` | **PASS 18/18** | idem |
| 23 | PT-BR visual | bateria `--longos --so traducao` | **PASS**: 17/0/3, 29/0/0, menus, diálogos, 4b, **visual 15/15**, 36/36 | `_audit/out/m04/F/bateria-20261130-192133/` |
| 24 | Matriz de vídeo | bateria `--longos --so matriz` | **PASS** (código 2 = limite físico, igual) | `…192723` |
| 25 | Launcher | `testar_launcher.py` | **PASS 64/64** | `r1/launcher.log` |
| 26 | Originais | todas as partes | **36/36** | baterias |
| 27 | Física 30×60 | bateria `fisica` ×2 | **FAIL preexistente**, sem regressão atribuível (`REGRESSION_REPORT.md` §4) | `fisica-20261130-193150`, `-195126` |
| 28 | Desempenho | `perf_run.ps1` ×6 + 6 repetições 60 FPS + A/B 3×2 | comparável; oscilação de ~33 ms isolada também no binário da M01 (`REGRESSION_REPORT.md` §3) | `r1/perf/`, `r1c/`, `ab/` |
| 29 | Revisão independente | subagente 05 (só leitura) | **PASS condicional**; 4 importantes e 6 menores corrigidos antes dos commits | `FINAL_REPORT.md` |
| 30 | `rebuild_check` | Craft | build, captura 2560×1440, self-test e créditos **PASS**; mecânicas **incompleto** (limite da ferramenta) | relatório 2026-11-30 |

## Não executado ou bloqueado

| Teste | Estado | Motivo |
|---|---|---|
| Rodar o jogo com o RexLiveless linkado | **BLOCKED_LICENSE** | código de terceiros sem licença, com rede |
| Guarda da sonda sem `--user_data_root` | **NOT_RUN** (inspeção) | testar abriria o jogo na pasta de dados da pessoa |
| Controle físico | **BLOCKED** | sem homologação com controle físico nesta sessão |
| Self-test completo a 30 FPS | **FAIL conhecido** (8/10) | orçamento de tempo calibrado para 60 FPS (M01) |
