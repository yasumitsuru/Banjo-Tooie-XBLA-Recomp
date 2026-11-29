# Procedimento de recuperação — Missão 01 (plano RexLiveless)

Data: 2026-11-28. Caminhos relativos à raiz `app/`. Sem comandos destrutivos: sempre branch nova ou
`git revert`; antes de qualquer recuperação, commitar ou `git stash push` o que estiver em andamento.

## 1. Pontos de restauração

| Ponto | Projeto | SDK | Uso |
|---|---|---|---|
| `checkpoint/pre-rexliveless-m01-20261128-135112` (tag) | `7cc9abf` | `d8fe790` | estado exato antes da Missão 01 (trabalho não commitado incluído) |
| `checkpoint/pre-rexliveless-00b-20261127-104845` (tag) | `45ae91c` | `3f76c6c` | antes da Missão 00B |
| `checkpoint/pre-rexliveless-20261127-000849` (tag + branch `backup/…`) | `48f1d09` | `1830775` | antes da Missão 00 |
| bundles `_audit/out/backup-git/pre-rexliveless-m01-20261128-135112/` | `app.bundle` | `rexglue-sdk.bundle` | se o `.git` se perder |
| `d4efda5` (= `origin/port-pc-4k60`) | — | `1830775` (= `banjo/ptbr-port-banjo3`) | último estado publicado |

## 2. Cenários

| Cenário | Procedimento |
|---|---|
| Desfazer só a correção do shutdown | `git revert b459986` (e `1f03882` se quiser também o relatório das janelas) |
| Desfazer a infraestrutura de build | `git revert c36a53d`; os `.cmd` voltam aos caminhos fixos |
| Voltar o SDK a `1830775` | `git revert cb8f115` no projeto e `git -C rexglue-sdk switch -c volta-1830775 1830775`; depois `tools\build_port.cmd sdk` e `codegen` (o carimbo do codegen pede isso) |
| Comparar com o estado pré-missão | `git switch -c volta-m01 checkpoint/pre-rexliveless-m01-20261128-135112` e `git -C rexglue-sdk switch -c volta-m01 checkpoint/pre-rexliveless-m01-20261128-135112`; `python -I tools/materialize_symlinks.py rexglue-sdk` |
| Código gerado divergente / carimbo recusando | `tools\build_port.cmd codegen` (ou `sdk` + `codegen`); só para investigar: `set BANJO_ALLOW_STALE_GENERATED=1` |
| `.git` perdido | clonar `app.bundle`, clonar `rexglue-sdk.bundle` em `rexglue-sdk/`, checkout das tags; validação em `CHECKPOINT.md` §3 |
| Toolchain não encontrada noutro PC | `BANJO_VSROOT`, `BANJO_CMAKE`, `BANJO_NINJA`, `BANJO_PYTHON` (ver `tools/toolchain_env.cmd`) |

## 3. Regras

- Nunca enviar `checkpoint/*`, `backup/*` ou `refs/checkpoints/*` ao GitHub; nenhum push foi feito.
- Os commits do SDK (`003b418`, `965382b`, `5ff3dd2`) existem só no repositório local do submódulo: antes de
  um futuro push do projeto, o SDK precisa ser publicado primeiro no fork, senão o gitlink apontará para um
  commit inexistente no remoto.
- Não apagar os bundles nem `_audit/missao00/` (agora ignorada) sem decisão registrada.
