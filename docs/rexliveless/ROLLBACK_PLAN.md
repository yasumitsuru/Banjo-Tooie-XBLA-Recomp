# Procedimentos de recuperação — integração do RexLiveless

Data: 2026-11-28. Caminhos relativos à raiz `app/`. Sem comandos destrutivos (`reset --hard`, `clean -fd`,
checkout forçado): sempre branch nova ou `git revert`.

## 1. Pontos de restauração existentes

| Ponto | Projeto | SDK | Conteúdo |
|---|---|---|---|
| `checkpoint/pre-rexliveless-20261127-000849` (tag + branch `backup/…`) | `48f1d09` | `1830775` | antes da Missão 00 (árvore limpa) |
| `refs/checkpoints/missao-00-auditoria` | `48f1d09` | — | só o HEAD |
| **`checkpoint/pre-rexliveless-00b-20261127-104845`** (tag) | `45ae91c` (= `d4efda5` + trabalho local + `CHECKPOINT.md`; gitlink → `3f76c6c`) | `3f76c6c` (= `1830775` + `presenter.cpp`) | estado exato do self-test 10/10 |
| bundles `_audit/out/backup-git/pre-rexliveless-00b-20261127-104845/` | `app.bundle` | `rexglue-sdk.bundle` | + `libmspack.bundle`, `o1heap.bundle`, patches, evidências da M00 |

Validação da restauração: `CHECKPOINT_VALIDATION.md` §4 (PASS).

## 2. Cenários

| Cenário | Procedimento |
|---|---|
| Desligar o RexLiveless sem rebuild | argumento `--rexliveless=false` (padrão) ou desmarcar no launcher (a partir da Missão 04/11) |
| Remover do build | `-DBANJO_WITH_REXLIVELESS=OFF` (padrão) e `tools\build_native.cmd` |
| Desfazer commits de uma missão | `git revert <commits>` na branch de trabalho; o mesmo no SDK se houver |
| Voltar ao estado pré-integração para comparar | `git switch -c volta-00b checkpoint/pre-rexliveless-00b-20261127-104845`; `git -C rexglue-sdk switch -c volta-00b checkpoint/pre-rexliveless-00b-20261127-104845`; `python -I tools/materialize_symlinks.py rexglue-sdk` |
| `.git` perdido | `git clone app.bundle app-restaurado`; `git clone rexglue-sdk.bundle app-restaurado/rexglue-sdk`; checkout das tags (como em `CHECKPOINT_VALIDATION.md` §4) |
| Conta/token comprometido | apagar `<user_data>/guide/account.json` (sair da conta) e trocar a senha no serviço; nada no jogo depende disso |
| Save afetado num teste | os testes usam cópias isoladas; restaurar da cópia de origem do cenário ou de `<user_data>/backups`; a pasta pessoal nunca entra em teste (snapshot SHA-256 antes/depois) |
| Conquistas divergentes | `conquistas.txt` é a fonte da verdade e não é escrito pelo Guide; restaurar do backup do cenário |
| Código gerado divergente | `tools\build_port.cmd codegen` a partir do `default.xex` do usuário |

## 3. Regras

- Checkpoint (`refs/checkpoints/rlNN-inicio`) antes de cada missão do novo plano e commit local por mudança.
- Nunca enviar `checkpoint/*`, `backup/*` ou `refs/checkpoints/*` ao GitHub.
- Não apagar bundles nem `_audit/missao00/` antes de a Missão 01 decidir o destino do trabalho local.
- Antes de qualquer rollback, guardar o estado atual (commit ou `git stash push`), como pede
  `docs/rexliveless/CHECKPOINT.md` §4.
