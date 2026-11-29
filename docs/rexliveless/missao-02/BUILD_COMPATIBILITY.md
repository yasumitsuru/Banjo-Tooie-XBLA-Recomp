# Compilação do RexLiveless contra o ReXGlue SDK personalizado

## Método (ambiente isolado, nada linkado)

- Driver: `_audit/out/m02/scripts/compilar_upstream.py` (+ `compilar_upstream.cmd`, que chama
  `tools\toolchain_env.cmd` e o `vcvars64` do VS). A lista de fontes vem do próprio `CMakeLists.txt` do
  upstream (`rexglue_guide_attach`: 38 `.cpp`); os `.inc` dos assets são gerados como o CMake do upstream
  faria, só dentro da pasta de saída.
- Mesmo compilador e flags do build do jogo (`out/native/build.ninja`): clang-cl do VS 2022
  (`--target=x86_64-pc-windows-msvc`, `-std=gnu++23`, `-march=x86-64-v3`, `-msse4.1`, `-D_DLL -D_MT`,
  `REX_HAS_D3D12=1`, `SPDLOG_*`), cabeçalhos do SDK local (`rexglue-sdk/include`, `src`, ImGui, fmt,
  spdlog, SDL3, simde, toml++, dxc) e do clone.
- `-fsyntax-only -ferror-limit=0`: análise semântica completa (tipos, sobrecargas, templates), **sem gerar
  objeto nem linkar**. Nada do upstream entra no build; o clone é lido como dado.
- Saídas: `_audit/out/m02/compile/<rodada>/` (`resultado.json` + um `.log` por fonte).

## Resultados

| Rodada | Fontes que compilam | Erros | Mensagens distintas | Pasta |
|---|---|---|---|---|
| Upstream puro | **20/38** | 18 | 3 | `compile/puro/` |
| Com os cabeçalhos de compatibilidade do port (`compat_include`) | **21/38** | 26 | 4 | `compile/com_shim_final/` (= `compile/com_shim/`) |

Sem shims, faltam dois cabeçalhos que só existiram no rexglue-sdk público (15+2 fontes) e um nome de
função (1 fonte). Com os shims do port, **todos os 21 fontes de XAM/rede/Live/entrada compilam**
(inclusive `xam_live.cpp`) e restam **4 lacunas, todas nos 17 fontes do Guide (ImGui)**:

| # | Erro | Onde (upstream) | Causa no SDK local | Alcance |
|---|---|---|---|---|
| G1 | `only virtual member functions can be marked 'override'` | `src/guide_dialog.h:48` (`~GuideDialog() override`) | `rex::ui::ImGuiDialog` tem destrutor **não virtual** (`rexglue-sdk/include/rex/ui/imgui_dialog.h:29`) e se apaga com `delete this` (`src/ui/imgui_dialog.cpp:51`) | 17 fontes (cabeçalho comum) |
| G2 | `no member named 'achievements' in 'rex::system::KernelState'` | `src/guide.cpp:99`, `src/guide_games.cpp:40,194,260` | o `KernelState` local não tem gerenciador de conquistas | 2 fontes |
| G3 | `no member named 'FindMetadataPath' in 'rex::Runtime'` | `src/guide_games.cpp:352` | API de metadados do rexglue-sdk público, ausente | 1 fonte |
| G4 | `no member named 'FindEmbeddedMetadata' in 'rex::Runtime'` | `src/guide_games.cpp:357` | idem | 1 fonte |

## Por que as 4 lacunas não se resolvem só do lado do port

- **G1** é também um defeito real: com destrutor não virtual, `delete this` num `GuideDialog` destruiria só
  a parte base (comportamento indefinido). Um cabeçalho do port não pode tornar virtual o destrutor de uma
  classe do SDK; reescrever a hierarquia do Guide seria modificar código de terceiros (`LICENSE_PENDING`).
- **G2–G4** são métodos de classes do SDK (`KernelState`, `Runtime`). C++ não permite acrescentar membros a
  uma classe existente por fora. O port já tem o equivalente (`rex::system::PortAchievementManager()`,
  `AchievementBus` com catálogo e ícones do XDBF), mas o upstream precisa mudar a chamada.

Alternativas avaliadas e descartadas: macro `#define achievements() …` (frágil, quebra outras classes);
subclasse do `KernelState` (o runtime cria o objeto; não há como trocá-lo); cópia modificada dos fontes
do Guide (proibido sem licença).

**Mudança estrutural no SDK: não implementada** (regra da missão). Evidência técnica de necessidade, para
decisão futura (Missão de integração, depois da licença):

| Lacuna | Mudança mínima no SDK | Alternativa sem mudar o SDK |
|---|---|---|
| G1 | `virtual ~ImGuiDialog();` (1 linha; corrige UB latente) | patch no upstream removendo `override` **e** sem `delete this` polimórfico — exige permissão do autor |
| G2 | acessor `KernelState::achievements()` devolvendo um gerenciador | patch no upstream trocando por `rex::system::PortAchievementManager()` (o adaptador já existe e é testado) |
| G3/G4 | `Runtime::FindMetadataPath/FindEmbeddedMetadata` | patch no upstream usando o catálogo do port (`AchievementBus::AchievementImage`, ícones do XDBF) |

## O que não foi verificado

- **Linkagem e execução do upstream: NOT_RUN / BLOCKED_LICENSE.** `-fsyntax-only` não acha símbolos
  declarados em cabeçalhos do SDK mas não exportados pelo `rexruntime.dll`. Os 46 `__imp__` que ele
  substitui foram conferidos no runtime real (`ABI_AND_LINKAGE.md`).

## Incidente durante a missão (registrado)

A primeira versão de `compilar_upstream.cmd` recebia a pasta de saída pela linha de comando; o espaço em
`Banjo 3` quebrou o argumento e a rodada escreveu 38 `.log`, `resultado.json` e `inc/` na pasta
**vizinha** `W:\Decomp\Banjo` (outro projeto da pessoa, fora de `app/`). Correção: exatamente esses
arquivos novos (data ≥ 2026-11-29 00:50) foram movidos de volta para
`_audit/out/m02/compile/puro_tentativa1_saida_movida/`, e o `.cmd` passou a receber só um nome e montar o
caminho internamente. Conferido depois: na pasta vizinha só resta o `build-activity.log` dela, de
2026-11-09 (anterior à missão). Nenhum arquivo do outro projeto foi alterado.
