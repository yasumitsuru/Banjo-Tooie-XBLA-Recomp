# Estado estabilizado do ReXGlue SDK — Missão 01 (plano RexLiveless)

Data: 2026-11-28. Caminhos relativos à raiz `app/`. O SDK personalizado foi **preservado**: nenhuma
atualização para o upstream, nenhum backport ligado ao RexLiveless.

## 1. Commit efetivo

| Item | Valor |
|---|---|
| Submódulo | `rexglue-sdk/`, branch local `ptbr-port-banjo3` |
| HEAD | **`5ff3dd2`** (gitlink do projeto desde `cb8f115`) |
| Versão calculada | **`0.8.1.24-dev.g5ff3dd2`** (`rexglue.exe --version`; `out/native/rexglue-sdk/include/rex/version.h`) |
| Base pública | `035aa25` (`iron-jay/rexglue-sdk` `main`); 19 commits do port por cima (16 anteriores + 3 desta missão) |
| Remoto `banjo/ptbr-port-banjo3` | `1830775`: os 3 commits novos são **só locais** (não publicados) |
| Licença | BSD-3-Clause (inalterada) |

Commits desta missão no SDK:

| Commit | O quê | Por quê |
|---|---|---|
| `003b418` | `src/ui/presenter.cpp`: `g_stats_anchor` (a 1ª apresentação depois do reset das estatísticas só reancora o relógio) | correção legítima de medição herdada da Missão 00 (`LOCAL_CHANGES_AUDIT.md`) |
| `965382b` | `CMakeLists.txt`: `rex_resolve_version(... SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")` | com o SDK incluído por `add_subdirectory`, o `git describe` rodava no repositório do jogo e o runtime saía `0.8.0.0-dev.unknown` (`docs/rexliveless/BUILD_BASELINE.md` §4) |
| `5ff3dd2` | `.gitmodules`: `ignore = dirty` em `thirdparty/libmspack` e `thirdparty/o1heap` | a materialização dos links simbólicos é sujeira esperada; o `git status` do SDK fica limpo |

## 2. Versão (`rex_version`)

| Antes | Depois |
|---|---|
| runtime do jogo: `0.8.0.0-dev.unknown` + aviso do CMake; gerador: `0.8.1.18-dev.g6c2355b` (hash anterior à reescrita do histórico, que não existe mais) | runtime **e** gerador: `0.8.1.24-dev.g5ff3dd2`; sem aviso (`_audit/out/m01/build/build_native_*.log`) |

O codegen grava a versão do gerador em `banjotooie-recomp/banjotooie_manifest.toml` (`sdk_version`) e em
`generated/rexglue.cmake`; por isso o manifesto mudou para `0.8.1.24` (`a45e15d`).

## 3. Submódulos aninhados

- 22 submódulos diretos + 3 aninhados neles (`simde/test/munit`, `snappy/third_party/{benchmark,googletest}`),
  todos clones **rasos** e no commit gravado (`git submodule status --recursive` sem `+`/`-`).
- `libmspack` (15 arquivos) e `o1heap` (`CLAUDE.md`) ficam com os links simbólicos materializados por
  `tools/materialize_symlinks.py`, agora chamado também pelo `tools/build_native.cmd`. Num clone novo o script
  copiou os 16 destinos sozinho (`links copiados=16 ja_ok=0`, build isolado A).

## 4. Binários do SDK

| Binário | Onde | Gerado por |
|---|---|---|
| `rexglue.exe` (gerador/recompilador) | `rexglue-sdk/out/win-amd64/` | `tools\build_port.cmd sdk` (árvore `out/sdk`) |
| `rexruntime.dll` / `.lib` | `rexglue-sdk/out/win-amd64/` e cópia em `out/native/` | `tools\build_native.cmd` (o SDK entra por `add_subdirectory` em `out/native`) |

As duas árvores (`out/sdk` e `out/native`) gravam no mesmo `rexglue-sdk/out/win-amd64/` (comportamento do
SDK, `rexglue-sdk/CMakeLists.txt:172-174`); não houve conflito porque usam as mesmas opções. Fica registrado
como ponto de atenção (não alterado para não mexer na estrutura do SDK).

## 5. Configuração do runtime

Inalterada: D3D12 ligado, Vulkan desligado, Tracy desligado (Kaspersky remove a `TracyClient.dll`),
`REXGLUE_BUILD_TESTS=OFF`, `-march=x86-64-v3`. Os cvars de runtime (`host_vsync`, `host_present_fps_cap`,
`vsync`, `video_mode_fixed`) não foram tocados.

## 6. Restrições para terceiros (caráter privado do SDK)

- O fork `yasumitsuru/Banjo-Tooie-XBLA-Recomp-rexglue-sdk` é **privado** (`docs/PUBLICACAO-GITHUB.md`):
  quem não tem acesso não consegue o submódulo; o fallback público `iron-jay/rexglue-sdk@035aa25` não tem as
  correções do port (logo XBLA, `vaddsws`, `host_vsync`, journal de saves, versão…).
- Os 3 commits desta missão nem estão no fork ainda: um push do projeto sem antes publicar o SDK deixaria o
  gitlink apontando para um commit inexistente no remoto. Publicar exige autorização específica (não feito).
- Os submódulos aninhados vêm de URLs de terceiros (ex.: fork `wmarti/FFmpeg`), clonados rasos.
