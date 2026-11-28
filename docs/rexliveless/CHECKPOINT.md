# Checkpoint antes da missão RexLiveless

Criado em 2026-11-27 00:08:49 (hora local), **antes** de qualquer análise técnica. Nenhum arquivo
de código foi alterado para criá-lo: só referências Git novas e cópias (bundles) em pasta ignorada.

## 1. Estado encontrado

| Item | Valor |
|---|---|
| Raiz do repositório | detectada com `git rev-parse --show-toplevel` (pasta `app/`) |
| Branch atual | `port-pc-4k60` (rastreando `origin/port-pc-4k60`, sem commits à frente/atrás) |
| HEAD | `48f1d0934839911e931f11073ce4c0299c3b0340` — "README: download da release pública 1.0.1" |
| Árvore do HEAD | `cd9b5a329e1d5680eeeeace5b9c2ef214100e3d5` |
| Staged | nada |
| Unstaged no projeto | nada (só ` M rexglue-sdk`, que vem dos submódulos aninhados abaixo) |
| Não rastreados | nenhum fora do `.gitignore` |
| Stash | vazio |
| Submódulo `rexglue-sdk` | branch `ptbr-port-banjo3`, HEAD `1830775575317a887f360fc026c1a399e10ace72` (`git describe`: `v0.8.0-21-g1830775`), árvore `9018c7be87f97b99458e7f6d4c3d5327c9f2d0b9`; igual ao gitlink gravado no HEAD do projeto e ao remoto `banjo/ptbr-port-banjo3` |
| Commits locais do SDK | 16 por cima da base pública `035aa25` (iron-jay/rexglue-sdk `main`) — lista em `CURRENT_STATE.md` |
| Alterações locais dentro do SDK | só em dois submódulos aninhados (ver 1.1) |

### 1.1 Alterações locais nos submódulos aninhados do SDK

| Submódulo | Commit | Alteração | Origem |
|---|---|---|---|
| `rexglue-sdk/thirdparty/libmspack` | `305907723a4e7ab2018e58040059ffb5e77db837` | 15 arquivos de `cabextract/mspack/` modificados | os links simbólicos do Git viram arquivos com o conteúdo do destino (`core.symlinks=false` nesta máquina); feito por `tools/materialize_symlinks.py`, chamado pelo `tools/build_port.cmd sdk` |
| `rexglue-sdk/thirdparty/o1heap` | `388a73fd9007300e5130c5fe352d9ce3288b6dde` | `CLAUDE.md` (link simbólico → `AGENTS.md`) virou arquivo | o mesmo |

Essas alterações são necessárias para compilar neste PC e podem ser recriadas a qualquer momento
com `tools/materialize_symlinks.py`. **Não** devem ser commitadas nos submódulos (trocariam links
simbólicos por cópias). Mesmo assim, foram guardadas (ver 2.3).

## 2. Referências criadas (todas locais; nada foi enviado ao GitHub)

Nome comum: `pre-rexliveless-20261127-000849`.

### 2.1 Projeto (`app/`)

| Referência | Aponta para |
|---|---|
| tag anotada `checkpoint/pre-rexliveless-20261127-000849` | objeto da tag `7f49101d49ca0eb19f726dfc6d4d379221978c9f` → commit `48f1d0934839911e931f11073ce4c0299c3b0340` |
| branch `backup/pre-rexliveless-20261127-000849` | `48f1d0934839911e931f11073ce4c0299c3b0340` |

### 2.2 SDK (`rexglue-sdk/`)

| Referência | Aponta para |
|---|---|
| tag anotada `checkpoint/pre-rexliveless-20261127-000849` | objeto da tag `6a6209f8d1ab04f51867688bdfde5d2a61533d4e` → commit `1830775575317a887f360fc026c1a399e10ace72` |
| branch `backup/pre-rexliveless-20261127-000849` | `1830775575317a887f360fc026c1a399e10ace72` |

### 2.3 Submódulos aninhados (snapshot sem mexer na árvore de trabalho)

Feito com `git stash create` (cria o commit do estado atual **sem** alterar arquivos, índice ou
stash) + `git update-ref`:

| Submódulo | Referência | Commit do snapshot | Base |
|---|---|---|---|
| `rexglue-sdk/thirdparty/libmspack` | `refs/checkpoints/pre-rexliveless-20261127-000849` | `9d5e88ca72e927d3e0468b5a3f80336357dd6448` | `305907723a4e…` |
| `rexglue-sdk/thirdparty/o1heap` | `refs/checkpoints/pre-rexliveless-20261127-000849` | `d26d392a4971aa9498367e2133ec6a912f454342` | `388a73fd9007…` |

### 2.4 Backup complementar fora do Git (bundles)

Pasta `_audit/out/backup-git/pre-rexliveless-20261127-000849/` (ignorada pelo `.gitignore`, regra `out/`):

| Arquivo | Conteúdo | Bytes | SHA-256 |
|---|---|---|---|
| `app.bundle` | todas as referências do projeto (`--all`) | 4.098.453 | `a011d108b6628c726353b86fd9124d94251a4427e6ebea1e55a37c94edfb20c3` |
| `rexglue-sdk.bundle` | todas as referências do SDK (`--all`) | 27.894.884 | `65970daea04c02605213af962544588abf37bae990841ce5cd27a148e5caf1c7` |
| `libmspack-checkpoint.bundle` | snapshot 2.3 + HEAD | 438.643 | `0bc075858001bdb92beb396f32f3d3d58981e565195ae0957c12f1394d2210a0` |
| `o1heap-checkpoint.bundle` | snapshot 2.3 + HEAD | 405.790 | `7038eddbec8c64bb61dbe4880a1928d4b8a173e9b35573ddcc3e74df94c96ddd` |

Ficam fora do Git: arquivos do jogo (pasta irmã, só leitura), saves pessoais (`Documentos\My
Games\Banjo-Tooie XBLA`, nunca tocados), saídas de build (`out/`, recriadas pelo build) e o código
gerado (`banjotooie-recomp/generated/`, recriado por `tools/build_port.cmd codegen` a partir do
`default.xex` do próprio jogador). Nenhum deles foi copiado para o checkpoint, de propósito
(conteúdo do jogo/dados pessoais).

## 3. Validação

| Verificação | Resultado |
|---|---|
| `git bundle verify` nos 4 bundles | os 4 "is okay" |
| Restauração de teste: `git clone --no-checkout` de `app.bundle` e `rexglue-sdk.bundle` em `_audit/out/checkpoint-restauracao-20261127-000849/` | clones criados |
| Árvore da tag no clone vs. HEAD atual | `cd9b5a32…` = `cd9b5a32…` |
| Gitlink do SDK dentro da tag | `160000 commit 1830775…` |
| Commit/árvore da tag do SDK no clone vs. SDK atual | `1830775…` / `9018c7be…` = `9018c7be…` |
| `git fsck --connectivity-only` no clone | sem erros (só commits "dangling" = checkpoints antigos `refs/checkpoints/*`, esperados) |
| Estado preservado depois do checkpoint | branch `port-pc-4k60`, índice vazio, mesmas alterações dos submódulos aninhados |
| Build do estado do checkpoint (`tools/build_native.cmd`, verificação não destrutiva) | código de saída 0 em 20 s |

## 4. Como recuperar

Sem comandos destrutivos; escolha o caso.

**Ver ou comparar o estado do checkpoint** (não muda nada):

```
git diff checkpoint/pre-rexliveless-20261127-000849 -- <arquivo>
git -C rexglue-sdk diff checkpoint/pre-rexliveless-20261127-000849
```

**Voltar a trabalhar a partir do checkpoint** sem perder o trabalho novo: commite (ou guarde com
`git stash push`) o que houver, depois

```
git switch -c volta-pre-rexliveless checkpoint/pre-rexliveless-20261127-000849
git submodule update --init rexglue-sdk        # leva o SDK ao gitlink 1830775
```

**Desfazer uma integração já commitada** num branch de trabalho: `git revert <commits>` (mantém o
histórico) ou abra um branch novo a partir da tag, como acima.

**Recriar as alterações dos submódulos aninhados**: `python -I tools/materialize_symlinks.py rexglue-sdk`
ou, para o estado exato, `git -C rexglue-sdk/thirdparty/libmspack checkout refs/checkpoints/pre-rexliveless-20261127-000849 -- .`
(idem `o1heap`; só sobre uma árvore limpa).

**Se o `.git` se perder**: `git clone app.bundle app-restaurado` e
`git clone rexglue-sdk.bundle app-restaurado/rexglue-sdk`, depois `git -C app-restaurado/rexglue-sdk switch ptbr-port-banjo3`.

## 5. O que não fazer

- Não enviar `checkpoint/*`, `backup/*` nem `refs/checkpoints/*` ao GitHub (são locais).
- Não apagar os bundles enquanto a integração não estiver aprovada.
