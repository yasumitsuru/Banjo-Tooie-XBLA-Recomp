# Commits, referências e submódulos — Missão 01 (plano RexLiveless)

Data: 2026-11-29. Todos os commits são **locais**; nenhum push, merge ou release.

## 1. Projeto (`app/`, branch `port-pc-4k60`, sobre `d4efda5` = `origin/port-pc-4k60`)

| Commit | Escopo |
|---|---|
| `5035cb6` | documentação da Missão 00B (`docs/rexliveless/`, 21 arquivos) |
| `5ce6fec` | correção legítima herdada: `frame_pacing` com até 3 janelas (blob exato do checkpoint, `47a6778`) |
| `cb8f115` | SDK `1830775 → 5ff3dd2` + `sdk_version 0.8.1.23` no manifesto |
| `c36a53d` | build: `tools/toolchain_env.cmd`, `tools/check_generated.py`, `build_native.cmd`/`build_port.cmd` sem caminhos fixos, links simbólicos no `build_native` |
| `b459986` | shutdown: `--screenshot` + `--self-test`, códigos de saída |
| `1f03882` | diagnóstico: `frame_pacing` lista todas as janelas |
| `6b081df` | `.gitignore`: `_audit/missao00/` |
| `3543836` | shutdown (revisão): código 14, `Finish` único, janela fechada, orçamento das janelas extras |
| `7598ecf` | ferramentas (revisão): carimbo limpo antes do codegen, `vswhere -latest`, Python sem atalho da loja, `test_traducao.ps1` com o código 16 |
| `a45e15d` | codegen com o gerador do SDK `5ff3dd2` (`sdk_version 0.8.1.24`) |
| `74682a7` | `frame_pacing` usa o ritmo da tela como alvo (`lock60`) no modo 30 FPS |
| (seguinte) | documentação da Missão 01 (`docs/rexliveless/missao-01/`) |

Cada commit foi conferido antes (`git diff --cached --stat`); nenhum contém arquivos do jogo, saves,
credenciais, código recompilado ou dados pessoais (o `.gitignore` já exclui `*.xex`, `*.cmp`, `generated/`,
`out/`, `savegame.dat*`, e agora `_audit/missao00/`).

## 2. SDK (`rexglue-sdk/`, branch `ptbr-port-banjo3`, sobre `1830775` = `banjo/ptbr-port-banjo3`)

| Commit | Escopo |
|---|---|
| `003b418` | `presenter.cpp`: estatísticas de frametime reancoram depois do reset (herdada da Missão 00) |
| `965382b` | `CMakeLists.txt`: versão calculada no repositório do SDK |
| `5ff3dd2` | `.gitmodules`: `ignore = dirty` em libmspack e o1heap |

O gitlink do projeto aponta para `5ff3dd2`. Antes de qualquer push futuro do projeto, o SDK precisa ser
publicado primeiro (o fork é privado e os 3 commits estão só aqui).

## 3. Referências locais

| Repositório | Referência | Aponta para |
|---|---|---|
| projeto | tag `checkpoint/pre-rexliveless-m01-20261128-135112` | `7cc9abf` (novo, desta missão) |
| projeto | tag `checkpoint/pre-rexliveless-00b-20261127-104845` | `45ae91c` |
| projeto | tag `checkpoint/pre-rexliveless-20261127-000849` + branch `backup/…` | `48f1d09` |
| SDK | tag `checkpoint/pre-rexliveless-m01-20261128-135112` | `d8fe790` (novo) |
| SDK | tags 00B e 000849, branch `backup/…` | `3f76c6c`, `1830775` |
| libmspack, o1heap | `refs/checkpoints/pre-rexliveless-20261127-000849` | snapshots da materialização |

## 4. Estado final da árvore

`git status` do projeto: só `docs/rexliveless/missao-01/` até o commit de documentação; depois, limpo.
`git status` do SDK: limpo (a sujeira esperada de libmspack/o1heap deixou de aparecer com `ignore = dirty`).
Submódulos: 22 + 3 aninhados nos commits gravados (`git submodule status --recursive` sem `+`/`-`).
Arquivos gerados e saídas (`generated/`, `out/`, `_audit/out/`, `src/pc/mechanics_values.h`) continuam
ignorados.
