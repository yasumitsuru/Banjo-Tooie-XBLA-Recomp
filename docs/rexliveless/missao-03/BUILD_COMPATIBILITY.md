# Compilação e linkedição do RexLiveless contra o SDK com G1–G4

Revisão: SolarCookies/RexLiveless `ded903c` (clone só leitura `_audit/out/m00b/upstream/RexLiveless`, sem
modificação). Tudo em ambiente isolado (`_audit/out/m03/`, ignorado pelo Git). Ferramentas próprias:
`_audit/out/m03/scripts/compilar_upstream_m03.{py,cmd}` (flags tiradas do próprio build do jogo pelo
`ninja -t compdb`, modelo `pc_menu.cpp`; `-I` do clone, dos `.inc` gerados dos assets e de `compat_include`;
prelúdio por `-include`) e `linkar_experimental.{py,cmd}` (comando de link do `banjotooie.exe` tirado do
`ninja -t commands`, com todas as saídas redirecionadas para `_audit/out/m03/experimental/<nome>/`).

## Etapas separadas

| Etapa | M02 | M03 | Evidência |
|---|---|---|---|
| Verificação sintática (`-fsyntax-only`) | 21/38 (4 erros distintos, 17 fontes do Guide) | **38/38**, 0 erros | `_audit/out/m03/compile/m03_sintaxe/resultado.json` |
| Compilação de objetos (`-c`) | não feita | **38/38** objetos | `_audit/out/m03/compile/m03_obj/` |
| Linkedição (só objetos do upstream) | não feita | 3 não resolvidos: `rex::ui::AchievementIconCache` (ctor, dtor, `GetIcon`) — a implementação do port só entrava no executável de testes | `_audit/out/m03/experimental/exp1/` |
| Linkedição (+ adaptador próprio `glue/achievement_icon_cache_adapter.cpp`) | — | **0 não resolvidos, 0 duplicados, 0 avisos**; exe gerado (38,2 MB) | `_audit/out/m03/experimental/exp2/` |
| Carregamento no runtime / execução | — | **NOT_RUN — BLOCKED_LICENSE** | — |

O que ainda vem dos cabeçalhos de compatibilidade do port (código próprio, `compat_include/`): o prelúdio
`copy_and_swap_truncating` e `rex/ui/overlay/achievement_icon_cache.h` (+ adaptador). O
`rex/system/achievement_manager.h` saiu do `compat_include`: agora é do SDK.

Comparação do modo sintaxe com a M02 (feita pela própria ferramenta): 17 fontes melhoraram, nenhuma piorou,
as 4 mensagens (`override`, `achievements`, `FindMetadataPath`, `FindEmbeddedMetadata`) sumiram. A ferramenta
foi validada reprocessando os logs da M02 (mesmas contagens) e com um erro injetado (código 1).

## Por que o executável experimental não foi executado

Ele contém código de terceiros sem licença integrado ao jogo e pode acessar a rede (backend do RexLiveless).
Executá-lo é integração funcional, fora do escopo e dependente de permissão. Por isso: não executado, não
copiado para `Build/`/`out/portable`, não versionado. "Xbox Guide funcional" **não** é afirmado.

## Build principal (RexLiveless desligado)

| Item | Resultado |
|---|---|
| `tools\build_native.cmd` (= `npm run build`) no commit `50833e6` | código 0; SDK `0.8.1.28-dev.g10a85dd`; carimbo do codegen OK; `[abi] OK` no empacotamento |
| Build limpo isolado (clone do HEAD, submódulos clonados dos repositórios locais, `build_port.cmd sdk` + `codegen` + `build_native.cmd`) | ver `TEST_RESULTS.md` |
| `BANJOTOOIE_ENABLE_REXLIVELESS` | OFF por padrão; ON → `FATAL_ERROR` só pela licença (a mensagem diz que G1–G4 foram resolvidas) |
| Testes do SDK (`REXGLUE_BUILD_TESTS=ON`, build limpo em `out/sdk_tests`) | 38 casos novos sem falha (1 pulado por privilégio); as 15 falhas de `MigrationScan`/`FunctionDispatcher` são idênticas no SDK do checkpoint (`_audit/out/m03/sdk_testes_comparacao.txt`) |

Downloads: nenhum. Caminhos absolutos: nenhum nos arquivos versionados (os scripts de `_audit` descobrem a
raiz pelo próprio caminho). Autenticação/serviços online: nenhum.
