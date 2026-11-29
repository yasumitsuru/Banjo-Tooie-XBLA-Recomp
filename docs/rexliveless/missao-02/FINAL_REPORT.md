# Relatório final — Missão 02: compatibilidade técnica do SolarCookies/RexLiveless com o ReXGlue SDK personalizado

Data: 2026-11-29. Projeto: Banjo-Tooie XBLA PT-BR Recompiled (C++ nativo, ReXGlue, Windows 11 x86-64,
DirectX 12). Revisão avaliada do RexLiveless: `ded903c` (o HEAD `885cab9` só muda o README).

## Classificação

**Técnica: `PARTIAL_COMPATIBILITY`.**
Permissão de terceiros (separada): **`LICENSE_PENDING`** (sem licença publicada; nada do RexLiveless
incorporado).

Por quê não `COMPATIBILITY_READY_WITH_RESTRICTIONS`: os fontes completos do upstream **não compilam** contra o
SDK local sem mudança no SDK ou patch no upstream — 21/38 compilam com os cabeçalhos do port (toda a parte
XAM/rede/Live/entrada); os 17 do Guide param em 4 lacunas do SDK (G1 `ImGuiDialog` sem destrutor virtual,
G2 `KernelState::achievements()`, G3/G4 `Runtime::FindMetadataPath/FindEmbeddedMetadata`). Tudo o que cabe ao
port oferecer está pronto e testado.

## O que foi entregue

1. **Checkpoint** local validado (`CHECKPOINT.md`): tags `checkpoint/pre-rexliveless-m02-20261129-005453`,
   4 bundles, restauração isolada, fsck.
2. **Compilação real do upstream** em ambiente isolado (`BUILD_COMPATIBILITY.md`): 20/38 → 21/38 com shims;
   evidência das 4 lacunas, das alternativas e de por que a mudança no SDK **não** foi feita.
3. **Matriz atualizada** (`COMPATIBILITY_MATRIX.md`) e **ABI/linkagem** (`ABI_AND_LINKAGE.md`): os 46
   `__imp__` existem no `rexruntime.dll` real; o exe não exporta nenhum.
4. **Camada própria** em `banjotooie-recomp/src/pc/rexliveless/` (`ADAPTER_ARCHITECTURE.md`):
   barramento de conquistas com vários consumidores e catálogo PT-BR (`ACHIEVEMENT_ADAPTER.md`), porta de
   entrada no lugar de `WantsUIInputMode()` (`INPUT_COMPATIBILITY.md`), contratos de XUID/perfil/saves
   (`PROFILE_XUID_SAFETY.md`), portão dos 46 imports com encaminhamento ao original, trabalhador assíncrono
   com cancelamento e prazo, armazenamento protegido DPAPI, decodificação WIC e registro de texturas
   (`GRAPHICS_COMPATIBILITY.md`), adaptadores de forma de API (`AchievementManager`,
   `AchievementIconCache`, `copy_and_swap_truncating`).
5. **CMake**: `BANJOTOOIE_ENABLE_REXLIVELESS` OFF por padrão (ON para com `FATAL_ERROR` explicando
   licença e lacunas); build padrão independente; sem downloads nem caminhos absolutos; alvo de testes fora
   do build padrão (`tools\test_rexliveless_compat.cmd`).
6. **Estratégia PT-BR** preparada (`INPUT_COMPATIBILITY.md` §PT-BR): conquistas já saem em PT-BR pelo
   catálogo do port; tabela de textos/`T()` para o Guide quando houver permissão.
7. **Testes**: 107 casos unitários (3 execuções, 0 falhas); sonda no jogo 7/7; regressão completa sem
   regressão atribuível (`TEST_RESULTS.md`, `REGRESSION_REPORT.md`).
8. **Commits locais** separados `f3dd479`…`7045e66` + documentação (`GIT_HISTORY.md`); SDK sem mudanças;
   nada enviado.
9. **Build de homologação** local com o RexLiveless desligado: `out/native/banjotooie.exe` (SHA-256 em
   `_audit/out/m02/binarios_homologacao.sha256`) e pacote portátil `out/portable/…-1.0.1-win64.zip`.

## Revisão independente (executor 05, somente leitura)

Resultado: **PASS condicional**, nenhum item crítico, nenhuma cópia de código do upstream, nenhum stub com
sucesso falso. Corrigidos antes do binário final:

| Item | Correção |
|---|---|
| `.tmp` podia sobrar quando a gravação de credenciais falhava (handle aberto no `DeleteFileW`) | ordem guarda/handle invertida + teste com falha de escrita injetada + até 3 tentativas no `MoveFileExW` |
| Encerramento não desligava o barramento; catálogo lia `kernel_state` | `OnShutdown`: `ClearCatalog()` + `Shutdown(500 ms)` + limpa o drawer da sonda |
| Fontes de entrada chamadas com trava segurada (SRWLOCK prioriza escritor) | lista copy-on-write; fontes chamadas sem trava; `RemoveSource(h, false)` |
| `Unsubscribe`/`Flush` podiam esperar o próprio callback | `Unsubscribe(h, false)`; `Flush` de dentro do consumidor volta na hora |
| Aviso repetido no Guide para conquista reinformada | adaptador descarta `first_time = false` |
| Catálogo reconstruído a cada consulta | cache invalidado por `Publish`/`SetCatalog`/`InvalidateCatalog` |
| `thread_local` zerado em vez de restaurado | escopos RAII |
| Exceção/`time_t` negativo na thread do jogo | `try/catch` em volta do `Publish`; `t < 0` → 0 |
| Thread do barramento criada sem consumidores | criada no primeiro `Subscribe`; evento sem consumidor não fica marcado |
| Codecs de terceiros do WIC instanciados antes do filtro; ícone decodificado até 4096² | assinatura conferida antes do WIC; limite 1024 aplicado antes de decodificar |
| `Forward` com mutex por chamada; includes genéricos no alvo do jogo | estado imutável atômico; include da camada `PRIVATE` |

## Limitações e riscos que continuam

- **G1–G4** exigem decisão: mudança mínima no SDK (G1: 1 linha, corrige UB latente) ou patch no upstream
  (precisa de permissão do autor). Não implementado (regra da missão).
- Compilação do upstream foi só `-fsyntax-only`: **linkagem e execução do RexLiveless: NOT_RUN /
  BLOCKED_LICENSE**.
- Reação do jogo a `XN_SYS_SIGNINCHANGED` (`unk_e547def5ab4f1605`) e comportamento com conta real: NOT_VERIFIED.
- Controle físico: BLOCKED (sem homologação nesta sessão).
- Física 30×60: FAIL preexistente (mesmas 5 falhas persistentes da M01/M04).
- Ocorrências durante a missão: (1) a primeira compilação exploratória escreveu na pasta vizinha
  `W:\Decomp\Banjo` por causa do espaço no caminho — arquivos devolvidos para `app/_audit`, script corrigido
  (`BUILD_COMPATIBILITY.md`); (2) dois subagentes pararam no limite de uso da plataforma (HTTP 429) — o
  trabalho foi retomado em sequência e depois com novos subagentes; (3) uma regressão em andamento foi
  interrompida de propósito para aplicar a revisão e refeita do zero no binário final.

## Subagentes (paralelismo real)

| Papel | Situação |
|---|---|
| 01 APIs/ABI, 02 compilação/CMake, 03 XAM/XUID/saves/conquistas | feitos pelo orquestrador (sequencial; ver ocorrência 2) |
| 04 ImGui/D3D12/texturas | 1ª tentativa parou no 429; 2ª entregou `texture_registry`, cache de ícones e testes |
| 05 assíncrono/segurança | 1ª tentativa parou no 429; 2ª entregou `credential_store` e testes |
| 05 revisão independente | somente leitura; PASS condicional; achados corrigidos |

Até 3 subagentes simultâneos foram usados; todas as entregas foram revisadas, compiladas e testadas pelo
orquestrador antes de entrar nos commits.

## Memória/fila

Item novo em `.understory/queue/pending/MISSAO-02-REXLIVELESS-COMPATIBILIDADE.json` (papel EXECUTOR; não
publicado). Estado: **`SYNC_PENDING`** (MCP do Understory não disponível nesta sessão; nenhum mutador usado).

## Próxima missão recomendada

**Missão 03 — Decisão de licença e resolução das lacunas G1–G4** (sem integrar ainda):
1. Pedir ao autor (SolarCookies) permissão escrita/licença; registrar a resposta.
2. Com permissão: preparar o patch mínimo no upstream (trocar `kernel->achievements()` por
   `PortAchievementManager()`, metadados pelo catálogo do port, destrutor/`delete this` do Guide) **ou**
   apresentar para aprovação a mudança de 1 linha no SDK (destrutor virtual do `ImGuiDialog`).
3. Só então compilar e linkar o upstream com `BANJOTOOIE_ENABLE_REXLIVELESS=ON` num build separado e
   repetir esta mesma bateria.

A Missão 03 **não foi iniciada**.
