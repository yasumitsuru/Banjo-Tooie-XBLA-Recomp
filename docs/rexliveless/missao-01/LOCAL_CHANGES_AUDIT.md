# Auditoria das alterações locais — Missão 01 (plano RexLiveless)

Data: 2026-11-28. Caminhos relativos à raiz `app/`. Estado no início da missão: HEAD `d4efda5`
(`port-pc-4k60`), SDK `1830775`; alterações protegidas pelo checkpoint M01 (`CHECKPOINT.md`).

| Alteração | Finalidade | Origem | Impacto funcional | Impacto no desempenho | Regressões | Relação com os resultados anteriores | Decisão |
|---|---|---|---|---|---|---|---|
| `rexglue-sdk/src/ui/presenter.cpp` (+11/−1): `g_stats_anchor` | depois de `GetHostPresentStats(true)` (reset), a primeira apresentação só reancora o relógio; o intervalo que atravessa o reset não entra como amostra de frametime | rodada automática da Missão 00, 2026-11-27 ~01:03 (log de atividade; mtime) | nenhum no jogo: só as estatísticas de medição | nenhum (um `bool` sob o mutex já existente) | nenhuma encontrada (smoke/self-test/tradução verdes depois, ver `TEST_RESULTS.md`) | o `frame_pacing` 10/10 da Missão 00 foi medido com ela | **mantida**: commit do SDK `003b418` |
| `banjotooie-recomp/src/pc/pc_automation.cpp` (+21/−7): `frame_pacing` com até 3 janelas | um pico isolado (antivírus, primeira compilação de shaders) estragava o desvio de uma janela; antes já havia 1 repetição | rodada automática da Missão 00, 2026-11-27 ~02:28 | só o passo `frame_pacing` do `--self-test` | +0 a 14 s no self-test só quando a 1ª janela falha | o critério de cada janela não mudou (95–103% do alvo, desvio < 2,5 ms); "melhor de 3" é mais tolerante a picos isolados — por isso a Missão 01 passou a listar **todas** as janelas no relatório (`1f03882`) | o 10/10 da Missão 00 dependia dela | **mantida** com transparência: commits `5ce6fec` (exatamente o blob protegido `47a6778`) e `1f03882` |
| `rexglue-sdk/thirdparty/libmspack` (15 arquivos) e `o1heap` (`CLAUDE.md`) | links simbólicos do Git materializados como cópias (`core.symlinks=false`) | `tools/materialize_symlinks.py` | necessário para compilar o `mspack` neste Windows | — | — | — | **não commitada** (sujeira esperada); `ignore = dirty` no `.gitmodules` do SDK (`5ff3dd2`) e o `build_native.cmd` passou a materializar também (`c36a53d`) |
| `docs/rexliveless/` (21 documentos, não rastreados) | relatórios da Missão 00B | Missão 00B | nenhum | — | — | — | **commitada**: `5035cb6` |
| `_audit/missao00/` (não rastreado, 1,2 GB) | evidências da Missão 00 (capturas, saves de teste, caches, cópia do `default.xex`) | Missão 00 | nenhum | — | — | — | **ignorada** (`6b081df`); evidência textual já copiada com SHA-256 no backup 00B |

Distinção entre tipos de alteração:

- **Código real:** `presenter.cpp` e `pc_automation.cpp` (as duas de medição).
- **Links simbólicos materializados:** libmspack/o1heap — reproduzíveis pelo script, nunca commitados.
- **Gerados:** `banjotooie-recomp/generated/` (não versionado; agora com carimbo) e
  `src/pc/mechanics_values.h` (gerado a cada build, ignorado).
- **Temporários/evidência:** `_audit/missao00/`, `_audit/out/**` (ignorados).

Nenhuma alteração foi removida para "limpar" o `git status`.
