# Alterações no ReXGlue SDK personalizado (Missão 03)

Repositório: `rexglue-sdk/` (branch `ptbr-port-banjo3`). Base: `5ff3dd2ac43eb834a29fb8a78a3f78af09d109c1`
(0.8.1.24-dev.g5ff3dd2). Final: `10a85dd1ba0bfadecef7be2ff001adfe61378e05` (**0.8.1.28-dev.g10a85dd**).
Só commits locais; nada enviado. Nenhuma atualização ampla nem migração (`rex::app::TitleApp` não foi tocado).

| Commit (completo) | Lacuna | Arquivos | Por que no SDK |
|---|---|---|---|
| `15c1f2daaa333926891ed4afb177e6b10006030c` | G1 | `include/rex/ui/imgui_dialog.h` (destrutor virtual + comentário), `src/ui/imgui_dialog.cpp` (comentário), `tests/unit/ui/imgui_dialog_test.cpp` (novo) | um cabeçalho externo não torna virtual o destrutor de uma classe do SDK; corrige UB preexistente |
| `7f753b93b68996264013d1a2c199165bf66b8bd9` | G2 | `include/rex/system/achievement_manager.h` (novo), `include/rex/system/kernel_state.h`, `src/system/kernel_state.cpp`, `tests/unit/system/achievement_manager_test.cpp` (novo) | `kernel->achievements()` é método do `KernelState`; o SDK ganha só o contrato e o ponto de instalação, sem dados de jogo |
| `f9b537074e598a89c8ce55a95ba602b3b15dfe69` | G3 e G4 | `include/rex/metadata.h` (novo), `src/system/metadata.cpp` (novo), `include/rex/runtime.h`, `src/system/runtime.cpp`, `src/system/CMakeLists.txt` (+1 linha), `tests/unit/system/metadata_test.cpp` (novo) | métodos do `rex::Runtime`; G3 e G4 usam o mesmo registro (`MetadataRegistry`), por isso no mesmo commit |
| `10a85dd1ba0bfadecef7be2ff001adfe61378e05` | testes | `tests/unit/CMakeLists.txt`: os 3 testes novos; include do ImGui só para o teste do `ImGuiDialog`; `ws2_32` no `unit_tests` | o alvo de testes (desligado por padrão) não ligava: `rexcore` usa Winsock sem ligar `ws2_32` (defeito antigo) |

Tamanho: 14 arquivos, +2110/−2 (incluindo ~1385 linhas de testes).

## Impacto de ABI (todos os consumidores recompilados juntos)

| Mudança | Efeito |
|---|---|
| `virtual ~ImGuiDialog()` | nome decorado `QEAA`→`UEAA`; destrutor no slot 0 do vtable (`OnShow/OnClose/OnDraw` deslocados) |
| membro `std::atomic<AchievementManager*>` no fim do `KernelState` | `sizeof(KernelState)` +8 |
| membro `std::unique_ptr<MetadataRegistry>` no fim do `Runtime` | `sizeof(Runtime)` +8 (o exe aloca `Runtime` via `rex_app.cpp` compilado no exe) |
| exports novos | `achievements`, `SetAchievementManager`, `FindMetadataPath`, `FindEmbeddedMetadata`, `MetadataRegistry::*`, `ResolveMetadataPath`, `NormalizeMetadataName` |

Proteções: o exe novo importa símbolos que só a DLL nova tem e o exe antigo importa o destrutor `QEAA` que a
DLL nova não tem — nenhum dos dois carrega com o par errado; e `tools/check_abi_pair.py` (chamado pelo
`tools/build_launcher.ps1`) recusa empacotar um par incoerente (ver `ABI_VALIDATION.md`).

## O que não mudou

Nenhuma outra classe, nenhuma dependência nova, nenhum download, nenhum caminho absoluto, nenhum submódulo
(25, iguais ao checkpoint). Avisos preexistentes vistos durante as checagens e não tocados (fora do mínimo):
`-Wdelete-non-abstract-non-virtual-dtor` em `FunctionDispatcher` e em `UserProfile::Setting`.

## Nota sobre a pasta de saída do SDK

O SDK fixa `CMAKE_RUNTIME_OUTPUT_DIRECTORY` em `rexglue-sdk/out/win-amd64` (`CMakeLists.txt:176`). Qualquer
outro build do SDK (ex.: os testes, `_audit/out/m03/scripts/sdk_testes.cmd`) escreve o `rexruntime.dll` na
mesma pasta que o build do jogo usa. Depois de rodar os testes do SDK, force o build do jogo a religar a DLL
(alterar a data de um fonte do SDK, como foi feito antes do build de homologação) — o `check_abi_pair.py` pega
o caso em que nomes divergem.
