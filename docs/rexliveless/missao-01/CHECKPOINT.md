# Checkpoint e recuperação — Missão 01 (plano RexLiveless)

Data: 2026-11-28. Caminhos relativos à raiz do repositório (`app/`, achada com `git rev-parse --show-toplevel`).
Todas as referências são **locais**; nada foi enviado ao GitHub.

## 1. Checkpoint anterior (Missão 00B) — validado

`checkpoint/pre-rexliveless-00b-20261127-104845`: projeto `45ae91c`, SDK `3f76c6c`. Existe e aponta para os
mesmos objetos registrados em `docs/rexliveless/CHECKPOINT_VALIDATION.md`; a restauração isolada dele
passou na 00B. Não foi sobrescrito.

## 2. Checkpoint da Missão 01 (antes de qualquer alteração)

Criado em 2026-11-28 13:51:12 por `_audit/out/m01/scripts/criar_checkpoint_m01.sh` (snapshots com
`git stash create` + índice temporário + `git commit-tree`; árvore de trabalho, índice e stash intactos).

| Repositório | Tag anotada | Commit | Conteúdo |
|---|---|---|---|
| Projeto | `checkpoint/pre-rexliveless-m01-20261128-135112` | `7cc9abf350f338c55368aee0156cc39145180e50` (pai `d4efda5`) | `pc_automation.cpp` não commitado + os 21 documentos não rastreados de `docs/rexliveless/` + gitlink do SDK → `d8fe790` |
| SDK | `checkpoint/pre-rexliveless-m01-20261128-135112` | `d8fe790226771f17c076f20c41d1386a269b4507` (pai `1830775`) | `src/ui/presenter.cpp` não commitado |
| libmspack, o1heap | (reaproveitados) `refs/checkpoints/pre-rexliveless-20261127-000849` | — | árvore materializada igual à do checkpoint de 00:08 |

Backup fora do Git: `_audit/out/backup-git/pre-rexliveless-m01-20261128-135112/` (ignorado): `app.bundle`,
`rexglue-sdk.bundle`, `libmspack.bundle`, `o1heap.bundle`, `app-trabalho-local.patch`,
`rexglue-sdk-trabalho-local.patch` e `SHA256SUMS.txt`. Log da criação:
`_audit/out/m01/checkpoint/criar_checkpoint_20261128-135112.log`.

## 3. Validação em ambiente isolado — PASS

Script `_audit/out/m01/scripts/validar_restauracao_m01.sh`; log
`_audit/out/m01/checkpoint/validar_restauracao_20261128-135112.log`; clones em
`_audit/out/m01/restauracao-20261128-135112/`.

| Verificação | Resultado |
|---|---|
| `SHA256SUMS.txt` e `git bundle verify` dos 4 bundles | PASS |
| Clone do projeto pelo bundle + checkout da tag; pai = HEAD vivo | PASS |
| SDK clonado no caminho do submódulo + checkout do gitlink = tag do SDK | PASS |
| `pc_automation.cpp` e cada um dos 21 documentos: blob = `git hash-object` do vivo e conteúdo igual | PASS |
| `presenter.cpp` restaurado = vivo | PASS |
| Árvore rastreada viva = snapshot (sem o gitlink e `docs/rexliveless/`) | PASS |
| libmspack/o1heap restaurados = árvores vivas materializadas | PASS |
| `git fsck --no-dangling` nos clones | PASS |

## 4. Depois das alterações

As mudanças da missão estão em commits locais (ver `GIT_HISTORY.md`): projeto `5035cb6..` sobre `d4efda5`,
SDK `003b418..5ff3dd2` sobre `1830775`. Os commits do SDK estão na branch local `ptbr-port-banjo3` do
submódulo (não publicada), e o gitlink do projeto aponta para `5ff3dd2`: nada depende de objeto solto.

## 5. Recuperação

Ver `ROLLBACK_PLAN.md`.
