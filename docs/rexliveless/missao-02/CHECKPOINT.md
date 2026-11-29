# Checkpoint da Missão 02

Data: 2026-11-29 00:54 (horário local). Script: `_audit/out/m02/scripts/checkpoint_m02.sh 20261129-005453`.
Registro completo: `_audit/out/m02/checkpoint_20261129-005453.log` (**RESULTADO=PASS**).

## Ponto de partida (linha de base da Missão 01)

| Item | Valor |
|---|---|
| Projeto (`app/`) | `ad4b3097b2c6eb7e41f25c1d3f87db8b6101187c` (árvore `9da4571d…`), "Missao 01 (plano RexLiveless): documentacao da linha de base estabilizada" |
| ReXGlue SDK personalizado (`rexglue-sdk/`) | `5ff3dd2ac43eb834a29fb8a78a3f78af09d109c1` (árvore `5110f37d…`), versão 0.8.1.24-dev.g5ff3dd2 |
| Gitlink do SDK no projeto | igual ao HEAD do SDK |
| Submódulos do SDK | 25, nenhum fora do commit gravado |
| `libmspack` e `o1heap` materializados | iguais a `refs/checkpoints/pre-rexliveless-20261127-000849` (Missão 00B) |
| Árvores de trabalho | limpas (projeto e SDK) |

## O que foi criado

- Tag anotada **local** `checkpoint/pre-rexliveless-m02-20261129-005453` no projeto (objeto `05f71d77…`) e
  no SDK (objeto `1ec4cc7e…`), apontando para os HEADs acima. Nenhuma tag ou referência anterior foi
  sobrescrita. Nada foi enviado ao GitHub.
- Bundles `app.bundle`, `rexglue-sdk.bundle`, `libmspack.bundle`, `o1heap.bundle` + `submodulos.txt` +
  `SHA256SUMS.txt` em `_audit/out/backup-git/pre-rexliveless-m02-20261129-005453/` (todos com
  `git bundle verify` PASS).

## Validação da restauração (clones isolados)

Em `_audit/out/m02/restauracao-20261129-005453/`: projeto e SDK restaurados dos bundles, árvore restaurada
= árvore viva = tag, gitlink restaurado, `git fsck` PASS nos restaurados e nos vivos.

## Como voltar a este ponto

Ver `ROLLBACK_PLAN.md`. Resumo: `git switch -c volta-m02 checkpoint/pre-rexliveless-m02-20261129-005453`
(projeto) e o mesmo no SDK — sem `reset --hard`, sem `clean`, sem apagar nada.
