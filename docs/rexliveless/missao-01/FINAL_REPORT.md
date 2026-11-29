# Relatório final — Missão 01 (plano RexLiveless): estabilização da linha de base e build reproduzível

Período: 2026-11-28 13:51 – 2026-11-29. Caminhos relativos à raiz `app/`. O RexLiveless **não** foi
incorporado nem modificado (continua `BLOCKED_LICENSE`).

## 1. Classificação

**`BASELINE_READY_WITH_RESTRICTIONS`.** Licenciamento do RexLiveless: **`BLOCKED_LICENSE`** (inalterado).

Restrições: fork do SDK privado e 3 commits do SDK só locais (terceiros não conseguem clonar); build
reproduzível **funcionalmente**, não byte a byte; outro computador e controle físico não testados; 4K/60
provado só no trecho de jogo livre do self-test; self-test não cabe no orçamento no modo de 30 FPS; física
30×60 com as diferenças já conhecidas. A aprovação da linha de base **não** autoriza integrar o RexLiveless.

## 2. Resumo das alterações

| Área | O que mudou | Commits |
|---|---|---|
| Alterações locais | preservadas e versionadas: `presenter.cpp` (SDK), `frame_pacing` (projeto); docs da 00B commitadas; `_audit/missao00/` ignorada | `003b418`, `5ce6fec`, `5035cb6`, `6b081df` |
| SDK | versão correta (`0.8.1.24-dev.g5ff3dd2`), submódulos aninhados normalizados (`ignore = dirty`), gitlink atualizado | `965382b`, `5ff3dd2`, `cb8f115`, `a45e15d` |
| Build | ferramentas descobertas (sem caminhos fixos), carimbo do código gerado, links simbólicos também no `build_native` | `c36a53d`, `7598ecf` |
| Crash dos testes | `--screenshot` + `--self-test` corrigido; códigos de saída que refletem falhas; janela fechada e interrupção gravam o relatório | `b459986`, `3543836` |
| Medição | todas as janelas do `frame_pacing` no relatório; alvo correto no modo 30 FPS | `1f03882`, `74682a7` |
| Documentação | `docs/rexliveless/missao-01/` (11 documentos) | commit de documentação |

## 3. Checkpoints

`checkpoint/pre-rexliveless-m01-20261128-135112` (projeto `7cc9abf`, SDK `d8fe790`) + bundles; validado em
clones isolados (PASS). O da 00B foi validado e preservado. Detalhes: `CHECKPOINT.md`, `ROLLBACK_PLAN.md`.

## 4. Causa-raiz do crash

`--screenshot` pertence ao app, que pedia a saída com 0 aos ~120 quadros; com `--self-test` junto o processo
encerrava no meio do teste, e a thread desanexada do auto-teste lia o estado do kernel já destruído
(`~KernelState` zera o ponteiro global; `memory_` em 0x8) → 0xC0000005; o fim normal do processo vencia o
filtro de falhas → código 0, sem JSON. Correção mínima: o self-test passa a ser o dono da saída
(`SHUTDOWN_ROOT_CAUSE.md`).

## 5. Build reproduzível

Procedimento em `BUILD_REPRODUCIBILITY.md`. Dois builds **do zero** em clones isolados (projeto, SDK e 25
submódulos aninhados dos repositórios locais, mesmos commits): PASS nas 7 etapas (SDK, gerador, codegen,
código recompilado, runtime, launcher, pacote). Código gerado idêntico 50/50 nas três árvores; binários com
o mesmo tamanho e diferenças só de caminho da pasta e carimbos de hora (classificadas); self-test 11/11 com
os binários de cada clone.

## 6. Subagentes

Concorrência máxima observada: **2 subagentes simultâneos** nesta missão (03 diagnóstico e 05 revisão,
somente leitura, sem escrita no Git) — as frentes 01, 02 e 04 (Git, toolchain, DX12/desempenho) dependiam
de operações Git coordenadas só pelo orquestrador e de execuções do jogo/builds que não podem rodar em
paralelo sem estragar as medições, então foram feitas em sequência pelo orquestrador. Os dois revisores
concluíram (sem limite de uso desta vez): o 03 confirmou a causa e apontou riscos (fechamento da janela,
`Finish` não único, sondas); o 05 apontou o código 6 duplicado, o orçamento das janelas extras, o carimbo
que sobrevivia a um codegen falho, o `vswhere` sem `-latest`, o `test_traducao.ps1` e o caminho
`--screenshot=`. Todos os importantes foram corrigidos (`3543836`, `7598ecf`); ficaram documentados os
menores (sondas `--probe-*` com `--screenshot`, `Finish` esperando a fila da interface quando chamado da
própria interface).

## 7. Testes e comparação

Tabela completa em `TEST_RESULTS.md`; comparação em `REGRESSION_REPORT.md`. Destaques: smoke **8/8**,
self-test **10/10** (11/11 com captura), regressão visual PT-BR **15/15**, integridade **36/36**, launcher
**64/64**, distância de desenho **18/18**, saves, conquistas, monitores e matriz de vídeo PASS, 12/12
encerramentos limpos, `rebuild_check` PASS em build/captura/self-test/créditos. **Nenhuma regressão.**

## 8. Desempenho (`FRAME_PACING_BASELINE.md`)

60 FPS: 1080p 60,0/s 16,67 ± 0,85 ms; 1440p 59,8/s 16,73 ± 1,31 ms; 4K 60,0/s 16,67 ± 0,94 ms (CPU ~22%,
GPU 3D 9–15%, RAM 1,3–1,8 GB, VRAM 0,6–1,0 GB). 30 FPS: 30,0/s de lógica e 60/s na tela com `lock60`
(150 quadros repetidos em 5 s). 1% low não mensurável com a instrumentação atual.

## 9. Bloqueadores restantes

| Bloqueador | Tipo |
|---|---|
| Licença do RexLiveless | BLOCKED_LICENSE (Missão 01B, pela pessoa) |
| Fork do SDK privado + commits só locais | distribuição/terceiros (publicar exige autorização) |
| Controle físico | homologação |
| 4K/60 sustentado no jogo inteiro | homologação (`unk_f254c06e094fb742`) |
| Self-test no modo 30 FPS | ferramenta (orçamento) |

## 10. Estado final

- Git: commits locais organizados (`GIT_HISTORY.md`), árvore limpa depois do commit de documentação, nenhum
  push. Submódulos nos commits gravados.
- Arquivos originais do jogo: **36/36 íntegros**. Saves reais: intocados (foto igual em todas as partes).
- Build local de homologação: `out/native/banjotooie.exe` + `out/portable/Banjo-Tooie-PT-BR-Recompiled/`
  e ZIP (não publicados).
- Memória (Understory): `BLOCKED_MCP` / `SYNC_PENDING`; item local em `.understory/queue/pending/`.

## 11. Próxima missão recomendada

**Missão 01B — licença e permissões** (pela pessoa, sem código), em paralelo com a **Missão 02 — camada de
compatibilidade com o SDK** do plano (`docs/rexliveless/IMPLEMENTATION_PLAN.md`), que pode começar porque a
linha de base agora está limpa e reproduzível: a primeira tarefa da 02 é o `-fsyntax-only` dos 38 fontes do
RexLiveless numa cópia isolada, sem incorporar nada. A integração de fato (Missão 03) continua bloqueada até a
01B ter resposta. Esta missão termina aqui; a Missão 02 não foi iniciada.
