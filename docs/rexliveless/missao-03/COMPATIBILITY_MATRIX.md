# Matriz de compatibilidade — Missão 03

Base: `docs/rexliveless/missao-02/COMPATIBILITY_MATRIX.md` (e a da 00B). Só as linhas que mudaram ou que a
missão pediu para revalidar. Evidência: **C** compilação (`_audit/out/m03/compile/`), **L** linkedição
experimental, **U** testes (camada 113/113; SDK Catch2), **S** sonda no jogo (11/11), **A** ABI.

| Componente | M02 | M03 | Solução | Evidência | Risco restante |
|---|---|---|---|---|---|
| G1 `ImGuiDialog` (destrutor) | INCOMPATIBLE | **RESOLVED (SDK)** | `virtual ~ImGuiDialog()`; corrige UB preexistente | C 38/38; U; S `g1_dialogos`; A | diálogos XAM criados na thread do jogo (preexistente, registrado) |
| G2 `KernelState::achievements()` | ADAPTER_READY + SDK_GAP | **RESOLVED (SDK + port)** | contrato genérico no SDK + `PortAchievementManager` instalado | C; U; S `g2_conquistas_sdk`; A | troca de gerenciador com callbacks ativos é responsabilidade do app (documentado) |
| G3 `Runtime::FindMetadataPath` | SDK_GAP | **RESOLVED (SDK)** | `MetadataRegistry` com raízes só-leitura e validação forte | C; U; S `g3_metadados` | TOCTOU entre resolver e abrir (aceito) |
| G4 `Runtime::FindEmbeddedMetadata` | SDK_GAP | **RESOLVED (SDK)** | blobs com `shared_ptr` + `span`; port não embute nada | C; U; S `g4_embutidos` | — |
| `AchievementManager` (forma de API) | compat_include | **SDK** (genérico) | cabeçalho de compat removido | C | — |
| `AchievementIconCache` | ADAPTER_READY | ADAPTER_READY (compat_include + glue) | adaptador próprio entra no link experimental | L (resolve os 3 símbolos) | precisa entrar no build ON quando permitido |
| `copy_and_swap_truncating` | ADAPTER_READY | ADAPTER_READY (prelúdio) | — | C | — |
| Compilação dos fontes do upstream | PARTIAL 21/38 | **38/38 sintaxe, 38/38 objetos** | — | C | — |
| Linkedição | NOT_VERIFIED | **0 não resolvidos / 0 duplicados** | — | L | — |
| Imports (46) | COMPATIBLE (runtime 46/46) | **COMPATIBLE**; no experimental os 46 são do exe, os 11 usados pelo jogo saem dos imports, exe exporta 0 (sem recursão do `CallOriginal`) | `ImportGate` desligado no build padrão | S `imports`; L | instalação real exige a porta ligada (missão futura) |
| Par exe/DLL | — | **PROTEGIDO** | `check_abi_pair.py` no empacotamento | A | — |
| Carregamento/execução do RexLiveless | — | **BLOCKED_LICENSE** | — | — | — |
| CMake ON | FATAL_ERROR (licença + G1–G4) | FATAL_ERROR (**só licença**) | — | — | — |
| Licença | LICENSE_PENDING | **LICENSE_PENDING** | — | — | — |

Linhas sem mudança (entrada, identidade/XUID, texturas, assíncrono, credenciais, saves): continuam como na
M02 e passaram de novo nos testes e na sonda (`TEST_RESULTS.md`).
