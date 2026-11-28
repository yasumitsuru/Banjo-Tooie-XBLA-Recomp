# Validação dos checkpoints — Missão 00B

Data: 2026-11-27. Autor: orquestrador da Missão 00B. Todos os caminhos são relativos à raiz do
repositório (`app/`, detectada com `git rev-parse --show-toplevel`).

**Resultado: PASS.** Os checkpoints anteriores protegiam só o HEAD; o trabalho que deu o
self-test 10/10 da Missão 00 estava fora de qualquer commit. Foi criado um checkpoint complementar
`pre-rexliveless-00b-20261127-104845`, exclusivamente local, e a restauração dele foi testada em
clones isolados a partir dos bundles: todos os arquivos protegidos voltaram idênticos.

## 1. Estado encontrado (antes do checkpoint 00B)

| Item | Valor | Como foi verificado |
|---|---|---|
| Branch | `port-pc-4k60` | `git branch --show-current` |
| HEAD | `d4efda554dd03c03a62d99d5a5b937041535f52b` ("Missao 00: auditoria…") | `git rev-parse HEAD` |
| Remoto | `origin/port-pc-4k60` = `d4efda5` (0 à frente / 0 atrás; ref local, sem `fetch`) | `git status --porcelain=v2 --branch` |
| Staged | nada | idem |
| Unstaged no projeto | `banjotooie-recomp/src/pc/pc_automation.cpp` (+21/−7) | `git diff --stat` |
| Não rastreados | `docs/rexliveless/` (só `CHECKPOINT.md`) e `_audit/missao00/` (evidências da Missão 00, 1,2 GB) | `git status` |
| Stash | vazio (projeto e SDK) | `git stash list` |
| Submódulo `rexglue-sdk` | `1830775575317a887f360fc026c1a399e10ace72`, branch `ptbr-port-banjo3` = `banjo/ptbr-port-banjo3` = gitlink do HEAD | `git submodule status --recursive` |
| Unstaged no SDK | `src/ui/presenter.cpp` (+11/−1) | `git -C rexglue-sdk diff --stat` |
| Submódulos aninhados | `thirdparty/libmspack` (15 arquivos) e `thirdparty/o1heap` (`CLAUDE.md`): links simbólicos materializados | `git -C … status` |
| `.gitmodules` do projeto | `ignore = dirty` no `rexglue-sdk` — por isso o `git status` do projeto **não mostra** o `presenter.cpp` modificado | `.gitmodules` |
| Integridade | `git fsck --no-dangling` sem erros no projeto e no SDK (exit 0) | `_audit/out/m00b/agente-01/fsck_*.log` |

### 1.1 Origem e finalidade de cada alteração local

| Arquivo | Alteração | Origem (evidência) | Relação com a Missão 00 |
|---|---|---|---|
| `rexglue-sdk/src/ui/presenter.cpp` | `g_stats_anchor`: depois de `GetHostPresentStats(true)` (reset), a primeira apresentação só reancora `g_last_present_ns` e não entra como amostra de frametime (o intervalo atravessaria o reset). | Editado por uma rodada automática de refinamento da Missão 00 em 2026-11-27 ~01:03 (horário local), depois de o passo `frame_pacing` do `--self-test` falhar; mtime 01:03:49. O checkpoint de 00:08:49 registrava o SDK sem essa alteração. | Corrige a **medição** de frametime (amostra espúria de reset), não o ritmo do jogo. |
| `banjotooie-recomp/src/pc/pc_automation.cpp` | `frame_pacing`: em vez de uma janela de 5 s e uma repetição, mede até três janelas e fica com a melhor (prefere ritmo dentro do alvo; entre iguais, menor desvio). O critério não foi afrouxado: 95–103 % de 60 Hz e desvio < 2,5 ms. | Rodada automática da Missão 00 em 2026-11-27 ~02:28; mtime 02:28:06. Diff também guardado (UTF-16) em `_audit/missao00/trabalho_sujo.diff`. | O self-test 10/10 (59,6 FPS, 16,78 ± 1,71 ms) foi executado **com** as duas alterações. |
| `docs/rexliveless/CHECKPOINT.md` | relatório do checkpoint de 00:08:49 | criado 00:14 | não rastreado |
| libmspack / o1heap | links simbólicos viram arquivos (`core.symlinks=false`) | `tools/materialize_symlinks.py`, chamado por `tools/build_port.cmd sdk` | necessário para compilar neste PC; não deve ser commitado |

O relatório da Missão 00 (`docs/MISSAO_00_AUDITORIA.md` §1) chama essas alterações de
"pré-existentes"; pela linha do tempo acima, foram feitas pelas rodadas automáticas da própria
Missão 00, entre o checkpoint de 00:08 e o self-test das 10:16. Isso não muda o resultado, mas
significa que o commit publicado `d4efda5` sozinho **não** reproduz o self-test 10/10.

## 2. Checkpoints anteriores — o que protegiam

| Referência | Aponta para | Protege o trabalho não commitado? |
|---|---|---|
| tag `checkpoint/pre-rexliveless-20261127-000849` + branch `backup/pre-rexliveless-20261127-000849` (projeto) | `48f1d09` | Não (anterior às duas alterações; só o HEAD de então) |
| tag `checkpoint/pre-rexliveless-20261127-000849` + branch `backup/…` (SDK) | `1830775` | Não (só o HEAD) |
| `refs/checkpoints/pre-rexliveless-20261127-000849` (libmspack, o1heap) | snapshots `9d5e88c` e `d26d392` | Sim, a materialização dos links simbólicos |
| `refs/checkpoints/missao-00-auditoria` (projeto) | `48f1d09` | Não (só o HEAD) |
| `_audit/missao00/trabalho_sujo.diff` | texto UTF-16 | Só `pc_automation.cpp`, fora do Git e em pasta não ignorada |
| bundles em `_audit/out/backup-git/pre-rexliveless-20261127-000849/` | refs de 00:08 | Não contêm as alterações de 01:03 e 02:28 |

Conclusão: **insuficientes** — `presenter.cpp` não tinha proteção nenhuma e `pc_automation.cpp`
só um diff solto.

## 3. Checkpoint complementar 00B (criado nesta missão)

Nome: `pre-rexliveless-00b-20261127-104845`. Script: `_audit/out/m00b/scripts/criar_checkpoint_00b.sh`
(log: `_audit/out/m00b/checkpoint/criar_checkpoint_20261127-104845.log`). Nada foi alterado na
árvore de trabalho, no índice ou no stash: os snapshots foram feitos com `git stash create` (só cria
objetos), índice temporário (`GIT_INDEX_FILE`) e `git commit-tree`. Os checkpoints anteriores foram
mantidos.

| Repositório | Referência | Objeto | Conteúdo |
|---|---|---|---|
| SDK | tag anotada `checkpoint/pre-rexliveless-00b-20261127-104845` (objeto `09c2b8b`) | commit `3f76c6c616fb4adebacef2e1f22df054ee5bf78f`, pai `1830775`, árvore `c64a79d9…` | HEAD + `src/ui/presenter.cpp` modificado; gitlinks aninhados nos commits do HEAD |
| Projeto | tag anotada `checkpoint/pre-rexliveless-00b-20261127-104845` (objeto `a9a61bf`) | commit `45ae91c57609a56ac8cf470015ad8d391c6493bb`, pai `d4efda5`, árvore `1dd8b07e…` | HEAD + `pc_automation.cpp` modificado + `docs/rexliveless/CHECKPOINT.md` + gitlink `rexglue-sdk` → `3f76c6c` (o snapshot do SDK) |
| libmspack, o1heap | — | árvore atual = árvore de `refs/checkpoints/pre-rexliveless-20261127-000849` (`0fb2120b…`, `1912e333…`) | reaproveitados; nenhuma ref nova |

Como o gitlink do snapshot do projeto aponta para o snapshot do SDK, um único `checkout` da tag do
projeto + `checkout` do gitlink no SDK reconstrói o estado exato do self-test 10/10.

### 3.1 Backup fora do Git

Pasta `_audit/out/backup-git/pre-rexliveless-00b-20261127-104845/` (ignorada pela regra `out/`):

| Arquivo | Bytes | SHA-256 |
|---|---|---|
| `app.bundle` (`--all`) | 11.125.460 | `7a09d33c610323fb50b5e934b3ca37af0b718d639a925f2d85c7126c49b17816` |
| `rexglue-sdk.bundle` (`--all`) | 27.898.155 | `b58c71d8aff2f668b870c85e3e0cd3960643ec038df938bf33e997fbffee7937` |
| `libmspack.bundle` (HEAD + snapshot) | 438.643 | `a93662492f2600b0f7689347d46d3baccd6f25fb945421e0ad1e9ea702f78055` |
| `o1heap.bundle` (HEAD + snapshot) | 405.790 | `9926f9d4b89f9ac59808d8bea2f96e988b0413afc63280bf05e5cc701f846e44` |
| `app-trabalho-local.patch` (UTF-8, `git diff --binary`) | 3.114 | `a5c831a09841524206d0f957e89bd609b365d2e23cae70e7cc71c857eed56d14` |
| `rexglue-sdk-trabalho-local.patch` | 1.424 | `27ad753721d24c2b528b2dd8e89194fb6b667b308fdf9d0aa089e44f1f8b8eb6` |
| `evidencias-missao00/` (38 arquivos, 14,9 MB, `MANIFESTO.json` com SHA-256 de cada um) | — | manifesto `bb130c1362547f626dbc1092d52a5da6d661c89306a42a4eedfff00ab2a0d052` |

`SHA256SUMS.txt` lista os bundles e patches. A cópia das evidências da Missão 00
(`_audit/out/m00b/scripts/backup_evidencias_m00.py`) deixou de fora, de propósito, conteúdo do
jogo (`*.xex`, `*.dat`, `*.bin`, textos extraídos), saves e caches gerados pelos testes, minidumps e
as 100 capturas do teste de tradução (regeneráveis). Nada disso entrou no Git.

## 4. Teste de recuperação em ambiente isolado

Scripts `_audit/out/m00b/scripts/validar_restauracao_00b.sh` e `…_parte2.sh`; logs em
`_audit/out/m00b/checkpoint/`; clones em `_audit/out/m00b/restauracao-20261127-104845/` (207 MB).

| Verificação | Resultado |
|---|---|
| `sha256sum -c SHA256SUMS.txt` | PASS (6/6) |
| `git bundle verify` nos 4 bundles | PASS ("is okay") |
| `git clone --no-checkout app.bundle` + `checkout` da tag | PASS; tag → `45ae91c`, pai = `d4efda5` |
| SDK clonado de `rexglue-sdk.bundle` no caminho do submódulo + `checkout` do gitlink | PASS; tag do SDK = gitlink = `3f76c6c`, pai = `1830775` |
| `pc_automation.cpp`, `CHECKPOINT.md`, `presenter.cpp`: restaurado × vivo | PASS (conteúdo idêntico com fim de linha normalizado; blob = `git hash-object` do arquivo vivo: `47a6778…`, `5681fb5…`, `469f20a…`) |
| Árvore rastreada viva × snapshot (`git diff --name-only <tag>`, sem o gitlink e sem o arquivo não rastreado) | PASS (vazio); snapshot = HEAD + 1 arquivo (198 × 197) |
| SDK vivo × snapshot | PASS (vazio, ignorando o conteúdo sujo dos aninhados) |
| libmspack / o1heap restaurados dos bundles (`fetch refs/checkpoints/*` + `checkout`) × árvore viva materializada | PASS (`diff -r` vazio) |
| `git fsck --no-dangling` nos clones restaurados | PASS |
| Repositório vivo depois de tudo | inalterado (mesmas 5 entradas de `git status`) |

Observações honestas:

- A 1ª execução do script marcou FAIL em dois pontos que eram defeitos **do script**, não do
  checkpoint: `git diff <tag>` lista `CHECKPOINT.md` porque ele não é rastreado no repo vivo, e
  `git clone` de bundle não traz `refs/checkpoints/*`. A parte 2 corrige e passa (logs guardados).
- libmspack e o1heap são clones **rasos** (`--is-shallow-repository` = true): os bundles reconstroem
  o snapshot, mas não o histórico anterior (os avisos "Could not read e1d7bdd…" são do limite raso).
  O histórico completo está nos repositórios públicos de origem.
- Fim de linha: com `core.autocrlf=true` (configuração do Git do sistema), o checkout grava CRLF; o
  arquivo vivo `pc_automation.cpp` está em LF. O conteúdo é o mesmo blob.

## 5. As alterações do self-test 10/10 estão protegidas?

**Sim**, integralmente: `pc_automation.cpp` (tag do projeto), `presenter.cpp` (tag do SDK,
referenciada pelo gitlink da tag do projeto), materialização dos aninhados (refs de 00:08) e
bundles + patches + evidências fora do Git. Ressalva: continuam **não commitadas** em branch; a
decisão de commitá-las (ou descartá-las) pertence à Missão 01 do novo plano (ver
`IMPLEMENTATION_PLAN.md`).

## 6. Como recuperar

Ver `ROLLBACK_PLAN.md`. Resumo, sem comandos destrutivos:

```
git switch -c volta-00b checkpoint/pre-rexliveless-00b-20261127-104845      # projeto (em branch nova)
git -C rexglue-sdk switch -c volta-00b checkpoint/pre-rexliveless-00b-20261127-104845
python -I tools/materialize_symlinks.py rexglue-sdk                       # aninhados
```

Se o `.git` se perder: clonar `app.bundle`, clonar `rexglue-sdk.bundle` dentro de `rexglue-sdk/` e
fazer checkout das tags, como no teste da seção 4.

## 7. O que não fazer

- Não enviar `checkpoint/*`, `backup/*` nem `refs/checkpoints/*` ao GitHub.
- Não apagar os bundles nem `_audit/missao00/` até a Missão 01 decidir o destino do trabalho local.
- `_audit/missao00/` **não** está no `.gitignore` (contém capturas do jogo e uma cópia do
  `default.xex` em `smoke/pasta_incompleta/`; o `*.xex` é ignorado, as PNGs não): nunca usar
  `git add .` ou `git add _audit` sem revisar.
