# Validação de ABI

Evidências: `_audit/out/m03/abi_validacao.txt` (llvm-nm/llvm-readobj/llvm-objdump do LLVM do VS),
`_audit/out/m03/experimental/exp2/resumo_link.json`, `tools/check_abi_pair.py`.

## 1. G1 — vtable e destrutor

| Onde | Observado |
|---|---|
| `imgui_dialog.cpp.obj` (SDK) | `T ??1ImGuiDialog@ui@rex@@UEAA@XZ`, `R ??_7ImGuiDialog@ui@rex@@6B@`, `T ??_GImGuiDialog@ui@rex@@UEAAPEAXI@Z` |
| exports do `rexruntime.dll` | `??1ImGuiDialog@ui@rex@@UEAA@XZ`, `??_7ImGuiDialog@ui@rex@@6B@` (o `??_G` não é exportado — correto) |
| imports do `banjotooie.exe` | `??0ImGuiDialog…IEAA`, `??1ImGuiDialog@ui@rex@@UEAA@XZ`, `?Close@ImGuiDialog…` |
| `pc_menu.cpp.obj` (jogo) | `??_GFpsOverlay…`, `??_GCollectibleOverlay…`, `??_GPcSettingsDialog…` (cada derivado tem o seu "deleting destructor") |
| Execução | sonda `g1_dialogos`: 24/24 destrutores de derivados por `delete this` e por `delete` pela base no ImGuiDrawer real; testes Catch2 do `ImGuiDialog` PASS |

## 2. G2/G3/G4 — exports novos e layout

Exports do `rexruntime.dll`: `?achievements@KernelState…QEBAAEAVAchievementManager@23@XZ`,
`?SetAchievementManager@KernelState…`, `?FindMetadataPath@Runtime…`, `?FindEmbeddedMetadata@Runtime…`, as
duas sobrecargas de `?ResolveMetadataPath@rex…` e `MetadataRegistry::*`. O exe importa `achievements`,
`SetAchievementManager`, `MetadataRegistry::AddRoot/RegisterEmbedded/UnregisterEmbedded`, `FindMetadataPath`,
`FindEmbeddedMetadata`. `KernelState` e `Runtime` ganham um membro no fim (offsets dos membros existentes
inalterados; tamanhos +8).

## 3. Mistura de binários

`tools/check_abi_pair.py` (lê os cabeçalhos PE): todo import do exe vindo do `rexruntime.dll` precisa estar nos
exports da DLL.

| Par | Resultado |
|---|---|
| exe M03 + DLL M03 (`out/native`) | OK: 346 imports ⊂ 11251 exports |
| exe antigo (M01, `_audit/out/m01/iso/A`) + DLL M03 | **INCOERENTE**: 4 faltam (`??1ImGuiDialog…QEAA`, `??1ConsoleDialog…QEAA`, `??1DebugOverlayDialog…`, `??1SettingsDialog…`) |
| exe M03 + DLL antiga (M01) | **INCOERENTE**: 8 faltam (`??1ImGuiDialog…UEAA`, `achievements`, `SetAchievementManager`, `FindMetadataPath`, `FindEmbeddedMetadata`, `AddRoot`, `RegisterEmbedded`, `UnregisterEmbedded`) |

O `tools/build_launcher.ps1` para o empacotamento portátil nesses casos; o `build_native` final registrou
`[abi] OK`.

## 4. Imports interceptados (46) e encaminhamento

| Verificação | Resultado |
|---|---|
| Build padrão (RexLiveless desligado): os 46 `__imp__` no `rexruntime.dll` do runtime real | 46/46 resolvidos (sonda `imports`) |
| Build padrão: o exe define/exporta algum dos 46? | 0 (a porta de imports continua desligada; o jogo chama os originais do runtime) |
| Link experimental com os 38 objetos do upstream | os 46 passam a ser definidos no exe; os 11 que o jogo importava (`XamUserGetSigninState/Info/XUID/Name`, `XamContentGetCreator`, `XamInputGetState`, `XamShowSigninUI`, `XamShowGamerCardUIForXUID`, `XamUserCreateStatsEnumerator`, `XMsgInProcessCall`, `XMsgStartIORequest`) saem da tabela de imports do `rexruntime.dll` (346 → 388 imports no total, pelos símbolos de ImGui/SDK que o Guide usa) |
| Exports do exe experimental | 0 — o `CallOriginal` do upstream (`GetProcAddress` sobre os módulos) não acha a própria substituição: sem recursão |
| DLLs novas no experimental | `comdlg32`, `hid`, `iphlpapi`, `setupapi`, `winhttp`, `ws2_32` (as do upstream) |

Convenção de chamada: todo `__imp__` é `extern "C" void(PPCContext&, uint8_t*)` (`REX_FUNC`), igual no SDK e
no upstream; contexto PowerPC e endianness tratados pelos mesmos cabeçalhos do SDK (`rex/ppc/context.h`,
`load_and_swap`). Execução do experimental: **NOT_RUN** (BLOCKED_LICENSE).
