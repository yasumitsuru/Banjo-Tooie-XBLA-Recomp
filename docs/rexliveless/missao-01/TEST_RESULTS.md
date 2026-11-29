# Testes executados e resultados — Missão 01 (plano RexLiveless)

Data: 2026-11-28/29. Caminhos relativos à raiz `app/`. Binário final: projeto `74682a7`, SDK `5ff3dd2`
(versão `0.8.1.24-dev.g5ff3dd2`). Todos os testes com o jogo usaram perfis isolados (`--user_data_root` e
`--cache_path` dentro de `_audit/out/`); a pasta pessoal de saves foi fotografada antes e depois pela bateria
e ficou idêntica.

| # | Teste | Comando / ferramenta | Resultado | Evidência |
|---|---|---|---|---|
| 1 | Recuperação do checkpoint M01 | `_audit/out/m01/scripts/validar_restauracao_m01.sh` | **PASS** (todos os itens) | `_audit/out/m01/checkpoint/validar_restauracao_20261128-135112.log` |
| 2 | Integridade do Git | `git fsck --no-dangling` (projeto, SDK e clones restaurados) | **PASS** | idem |
| 3 | Build limpo do SDK + gerador | `tools\build_port.cmd sdk` em 2 clones isolados | **PASS** 2/2 (364 s) | `_audit/out/m01/iso/{A,B}.log` |
| 4 | Codegen completo | `tools\build_port.cmd codegen` (principal e clones) | **PASS**; saída idêntica 50/50 entre as 3 árvores | `_audit/out/m01/codegen/` |
| 5 | Build nativo (runtime + jogo) | `tools\build_native.cmd` do zero em 2 clones + principal | **PASS** 3/3 | `_audit/out/m01/iso/*/build_native_*.log`, `_audit/out/m01/build/` |
| 6 | Build do launcher + pacote portátil | `tools/build_launcher.ps1` (via `build_native`) | **PASS** (44 arquivos, ZIP 13,9 MB) | idem |
| 7 | Builds independentes comparados | `comparar_builds.py`, `diff_bytes.py` | funcionalmente equivalentes; não byte a byte (caminhos + carimbos) | `BUILD_REPRODUCIBILITY.md` §4 |
| 8 | Self-test com binários de A e de B | `--screenshot` + `--self-test` | **11/11** e código 0 nos dois | `_audit/out/m01/iso/teste_{A,B}/` |
| 9 | Descoberta da toolchain | `tools\toolchain_env.cmd` normal, PATH mínimo, `BANJO_VSROOT` inválido | mesma toolchain; 10 com mensagem nos negativos | `BUILD_REPRODUCIBILITY.md` §2 |
| 10 | `smoke_port.ps1` | `-ShotSeconds 75` | **PASS 8/8** (captura 3840×2160, falha provocada com minidump, 36/36) | `_audit/out/m01/build/smoke.txt` |
| 11 | `--self-test` | bateria (`tools/m04/bateria.py --so autoteste,…`) | **10/10**, código 0, registro de sessão completo | `_audit/out/m04/F/bateria-20261128-232338/` |
| 12 | `--screenshot` | `testes_saida.sh` | **código 0**, PNG gravado | `_audit/out/m01/testes_saida/` |
| 13 | `--screenshot` + `--self-test` | idem | **código 0, 11/11** (antes: 0xC0000005, código 0, sem JSON) | idem; `SHUTDOWN_ROOT_CAUSE.md` |
| 14 | `--self-test-f1` | idem | **código 0, 10/10** | idem |
| 15 | Códigos de saída (negativos) | captura impossível; `--smoke_seconds 12` + self-test; janela fechada aos 25 s | **5**; **14** + JSON `interrupted`; **14** + JSON | `_audit/out/m01/crash/`, `testes_saida/` |
| 16 | Encerramento | 12 execuções curtas seguidas | **12/12** código 0, 7,6–9,1 s, sem travamento nem relatório de falha | `testes_saida/resumo.txt` |
| 17 | `test_saves.py` | `--rapido` (via bateria) | **PASS** | bateria `…232338` |
| 18 | Conquistas | bateria (`conquistas`) | **PASS** (menu principal e pausa; painel do Xbox chamado 0 vezes) | idem |
| 19 | Monitores / DPI | bateria (`monitores`) | **PASS** | idem |
| 20 | Distância de desenho nos 18 mapas | bateria (`mundos`) | **PASS 18/18** | idem |
| 21 | `test_traducao.ps1` | bateria `--longos --so traducao` | **PASS**: estático 17/0/3, memória 29/0/0, menus, diálogos, 4b (código 0), **regressão visual 15/15**, 36/36 | `_audit/out/m04/F/bateria-20261128-233222/`, `_audit/out/m02/teste-20261128-233223/` |
| 22 | Física 30×60 | bateria `--longos --so fisica` | **FAIL** geral, igual ao histórico: 74/84 comparações e 4/8 imagens dentro da tolerância (histórico 14/11, mesmos mapas: 71/80 e 3/8) | `_audit/out/m04/D/fisica-20261128-233825/` |
| 23 | `test_display_modes.py` (matriz de vídeo 3×3) | bateria `--longos --so matriz` | **PASS** (código 2 = só limite físico do monitor) | `_audit/out/m04/F/bateria-20261128-234840/` |
| 24 | Launcher portátil | `tools/launcher/testar_launcher.py --jogo …` | **PASS 64/64** | `_audit/out/m01/build/launcher_testes.txt`, `_audit/out/launcher/resultado.json` |
| 25 | Desempenho | `perf_run.ps1` × 9 | ver `FRAME_PACING_BASELINE.md` | `_audit/out/m01/perf/` |
| 26 | Integridade dos 36 arquivos originais | bateria (início e fim de cada parte) + smoke | **PASS 36/36** em todas | bateria, smoke |
| 27 | Pasta pessoal de saves | `tools/m04/foto_pessoa.py` (início/fim de cada parte da bateria) | **igual** em todas | bateria |
| 28 | `rebuild_check` (Craft Anything) | ferramenta do Craft | build, captura (2560×1440), self-test e créditos **PASS**; "mecânicas" **incompleto** (o Craft não mede comportamento contra a ficha; outra rodada não resolve) | relatório da ferramenta, 2026-11-29 |
| 29 | Revisão independente | subagentes 03 (diagnóstico) e 05 (revisão), somente leitura | causa confirmada; 10 apontamentos, os importantes corrigidos em `3543836`/`7598ecf` | `FINAL_REPORT.md` §6 |

Não executados:

| Teste | Estado | Motivo |
|---|---|---|
| Controle físico | **BLOCKED** | sem homologação com controle físico nesta sessão; controle virtual não prova o físico |
| Build em outro computador | **NOT_RUN** | não há outro computador; descoberta testada com PATH mínimo |
| Build com o CMake 3.31 do VS | **NOT_RUN** | a descoberta aceita, mas só o CMake 4.4.0-rc3 do PATH foi usado em builds completos |
| 1% low e percentis por quadro | **NÃO MENSURÁVEL** | o CSV por quadro do SDK depende do perfilador desligado (`FRAME_PACING_BASELINE.md` §4) |
| Self-test completo no modo 30 FPS | **FAIL conhecido** | orçamento de tempo calibrado para 60 FPS (limitação documentada) |
| Uma execução interrompida da bateria `--longos` inteira | **NOT_RUN** | a primeira tentativa caiu com o fim da sessão; a bateria foi refeita em quatro partes, cobrindo os mesmos itens |
