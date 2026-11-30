# Relatório final — Missão 03: resolução das incompatibilidades G1–G4 e homologação de compilação

Datas: 2026-11-29/30. Projeto `port-pc-4k60`; SDK `ptbr-port-banjo3`; RexLiveless `ded903c` (sem modificação).

## Classificação

**Técnica: `SDK_COMPATIBILITY_READY_WITH_RESTRICTIONS`.**
**Licenciamento (separado): `LICENSE_PENDING`.**

As quatro lacunas estão resolvidas no SDK com correções mínimas e testadas; os 38 fontes do RexLiveless passam na
sintaxe, compilam em objetos e linkam com o jogo sem nenhum símbolo pendente ou duplicado. Restrições: o
executável com o RexLiveless **não foi carregado nem executado** (licença pendente; código de terceiros com
rede), a integração ON continua bloqueada pela licença, e o `AchievementIconCache` ainda depende de um
cabeçalho de compatibilidade + adaptador próprios (resolvido, mas fora do SDK).

## Entrega

| Item | Resultado |
|---|---|
| Checkpoint | `checkpoint/pre-rexliveless-m03-20261129-211217` (projeto `461a5ba`, SDK `5ff3dd2`), bundles verificados, recuperação isolada PASS (`CHECKPOINT.md`) |
| Git inicial → final | projeto `461a5ba` → `50833e6` + docs; SDK `5ff3dd2` → `10a85dd` (`GIT_HISTORY.md`) |
| Commits locais | SDK: `15c1f2d` (G1), `7f753b9` (G2), `f9b5370` (G3/G4), `10a85dd` (testes). Projeto: `0141991` (gitlink), `5e1e5f3` (integração), `3117194` (barramento/testes), `50833e6` (par exe/DLL), docs |
| Versão final do SDK | `0.8.1.28-dev.g10a85dd` |
| G1 | `virtual ~ImGuiDialog()` — corrige UB preexistente do `delete this` (`G1_IMGUI_LIFECYCLE.md`) |
| G2 | contrato genérico `rex::system::AchievementManager` + `KernelState::achievements()/SetAchievementManager()`; o port instala `PortAchievementManager` (`G2_ACHIEVEMENT_MANAGER.md`) |
| G3 | `MetadataRegistry` + `Runtime::FindMetadataPath` com raízes só-leitura e validação contra travessia/junction (`G3_METADATA_PATH.md`) |
| G4 | `Runtime::FindEmbeddedMetadata` com bytes mantidos por `shared_ptr`; o port não embute nada (`G4_EMBEDDED_METADATA.md`) |
| RexLiveless — sintaxe | **38/38** (M02: 21/38) |
| RexLiveless — objetos | **38/38** |
| Linkedição | **0 não resolvidos, 0 duplicados** (com o adaptador próprio do ícone); os 46 `__imp__` passam a ser do exe, o exe exporta 0 (sem recursão) |
| ABI | destrutor `QEAA`→`UEAA` + vtable; `KernelState`/`Runtime` +8 bytes; pares exe/DLL cruzados recusados (`ABI_VALIDATION.md`) |
| Adaptadores | **113/113**; sonda no jogo **11/11** |
| Testes do SDK | 38 casos novos sem falha (1 pulado por privilégio); 15 falhas preexistentes idênticas no checkpoint |
| Regressão | smoke 8/8, self-test 10/10, +captura 11/11, F1 10/10, encerramento 12/12, PT-BR 15/15, launcher 64/64, DD 18/18, saves/conquistas/monitores/matriz PASS, originais 36/36 (`REGRESSION_REPORT.md`) |
| Desempenho | comparável; o quadro isolado de ~33 ms a 60 FPS aparece também no binário da M01 no A/B intercalado (ambiente) |
| Física 30×60 | FAIL preexistente; caso a caso sem regressão atribuível |
| Build de homologação (RexLiveless OFF) | `out/native` + `out/portable/…-1.0.1-win64.zip` (par conferido). A regressão usou `99596eca…`/`70f9cbab…`; o `rebuild_check` recompilou o mesmo commit (`7eee696a…`/`3e11b22b…`, `_audit/out/m03/binarios_apos_rebuild_check.sha256`) — builds do mesmo código não são idênticos byte a byte (carimbos), como já registrado na M01 |
| Build experimental (RexLiveless ON) | linkado em isolamento: `_audit/out/m03/experimental/exp2/banjotooie.exe` — **não executado**, não versionado, não empacotado |
| Build limpo isolado | PASS (SDK + codegen + nativo; código gerado idêntico) |
| `rebuild_check` | build, captura, self-test, créditos PASS; mecânicas incompleto (limite da ferramenta) |

## Revisão independente (subagente 05)

PASS condicional, nenhum crítico, nenhuma cópia do upstream, nenhum stub com sucesso falso. Corrigidos antes
dos commits: guarda de pasta isolada na sonda (G3 escreve só em `--user_data_root`); ordem do encerramento
(barramento para → gerenciador sai → catálogo sai); conferência exe×DLL no empacotamento
(`tools/check_abi_pair.py`); `Shutdown` do barramento solta as inscrições; checagens da sonda/testes que eram
vácuas (segundo inscrito; isca fora da raiz; nomes inválidos testados com raiz presente); comentários (ABI da
Microsoft, SDK sem citar o jogo, CMake). Executável de testes reconstruído a cada execução do script.

## Bloqueadores restantes

1. **Licença** do RexLiveless (`LICENSE_PENDING`): impede carregar/executar, ligar a opção ON e distribuir.
2. Integração funcional (instalar os 46 interceptadores pela porta de imports, Guide, rede) — escopo de missão
   futura, depois da licença.
3. Preexistentes registrados, não tocados: diálogos XAM criados na thread do jogo; `~ImGuiDrawer` sem checar
   diálogos restantes; 15 testes antigos do SDK falhando (`MigrationScan`, `FunctionDispatcher`); a pasta de
   saída do SDK é compartilhada entre builds (`SDK_CHANGES.md`); física 30×60.

## Subagentes

Máximo simultâneo: **4** (01 G1, 02 G2, 03 G3/G4, 04 compilação/linkedição), depois **1** (05 revisão). Sem
HTTP 429 nesta missão. Todas as entregas foram revisadas, compiladas e testadas pelo orquestrador; o Git foi
centralizado no orquestrador.

## Memória e fila

Item novo em `.understory/queue/pending/MISSAO-03-REXLIVELESS-G1-G4.json` (papel EXECUTOR). Understory MCP
indisponível nesta sessão: **`BLOCKED_MCP`**, estado **`SYNC_PENDING`**; nada foi declarado sincronizado.

## Documentos

`CHECKPOINT.md`, `G1_IMGUI_LIFECYCLE.md`, `G2_ACHIEVEMENT_MANAGER.md`, `G3_METADATA_PATH.md`,
`G4_EMBEDDED_METADATA.md`, `SDK_CHANGES.md`, `COMPATIBILITY_MATRIX.md`, `BUILD_COMPATIBILITY.md`,
`ABI_VALIDATION.md`, `TEST_RESULTS.md`, `REGRESSION_REPORT.md`, `SECURITY_AND_LICENSE.md`, `GIT_HISTORY.md`,
`ROLLBACK_PLAN.md`, `FINAL_REPORT.md` (15).

## Próxima missão recomendada

**Missão 04 — Permissão do autor e integração funcional controlada**: registrar a resposta do SolarCookies
sobre a licença; com permissão, ligar `BANJOTOOIE_ENABLE_REXLIVELESS` num build separado (adaptador do ícone
entra no alvo), instalar os interceptadores pela `ImportGate` com verificação 46/46 na abertura, executar o
Guide offline em cópias isoladas de saves e validar XUID/`is_creator`, entrada (porta) e encerramento. A
Missão 04 **não foi iniciada**.
