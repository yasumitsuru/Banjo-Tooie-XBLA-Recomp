# G1 — Ciclo de vida do `ImGuiDialog` e destrutor virtual

## Causa-raiz

`rex::ui::ImGuiDialog` (`rexglue-sdk/include/rex/ui/imgui_dialog.h`) tinha métodos virtuais
(`OnShow`, `OnClose`, `OnDraw`) mas destrutor **não virtual**, e `ImGuiDialog::Draw()` faz
`OnClose(); delete this;` por um ponteiro do tipo da base (`src/ui/imgui_dialog.cpp`). O RexLiveless declara
`~GuideDialog() override;` (`src/guide_dialog.h:48`) — erro de compilação nos 17 fontes do Guide.

Não era só incompatibilidade: era **comportamento indefinido preexistente** no SDK. Todo diálogo que fecha
com `Close()` é apagado pela base, então o destrutor do derivado e de seus membros não rodava e o
`operator delete` recebia o tamanho da base:

| Derivado | Onde | Como é apagado | Situação antes |
|---|---|---|---|
| `MessageBoxDialog` (com `std::string`) | `src/ui/imgui_dialog.cpp` (`ShowMessageBox`) | `delete this` em `Draw()` | **UB** (hoje sem chamador) |
| `MessageBoxDialog` / `KeyboardInputDialog` do XAM (derivados de `XamDialog`, com `std::function`/strings) | `src/kernel/xam/xam_ui.cpp:61,215,363`, criados em `:348,505,548` | `delete this` ao fechar | **UB** |
| `DebugOverlayDialog`, `ConsoleDialog`, `SettingsDialog` | `rex_app.h:221-223` | `unique_ptr<Derivado>` | correto |
| `FpsOverlay`, `CollectibleOverlay`, `PcSettingsDialog` (jogo) | `pc_menu.cpp:1176-1178` | `unique_ptr<Derivado>` em `Destroy()` | correto |
| `TraceViewerDialog` | `trace_viewer.h:129` | `unique_ptr<Derivado>` | correto (fora do build) |

Ordem diálogo × drawer no encerramento: `ReXApp::OnDestroy` chama `OnShutdown()` (o port destrói seus
diálogos em `pc::menu::Destroy()`), depois os overlays do SDK e só então `imgui_drawer_.reset()`
(`rex_app.cpp:410-426`) — correta. `~ImGuiDrawer` não desanexa diálogos restantes; um diálogo que sobreviva
ao drawer usaria memória liberada (nenhum caso hoje; registrado como risco).

## Solução (alteração mínima no SDK)

```cpp
-  ~ImGuiDialog();
+  virtual ~ImGuiDialog();   // + comentário sobre o UB do delete this
```

A definição continua fora de linha em `imgui_dialog.cpp` (mais um comentário: o destrutor da base roda depois
do derivado e exige o drawer vivo). Nenhum outro membro mudou. Commit no SDK: ver `SDK_CHANGES.md`.

Alternativas descartadas: remover o `override` do upstream (exige modificar código de terceiros sem
licença e deixaria o UB); trocar `delete this` por um registro de dono (mudança grande no SDK).

## ABI

| Símbolo | Antes | Depois (medido, `_audit/out/m03/abi_validacao.txt`) |
|---|---|---|
| Destrutor | `??1ImGuiDialog@ui@rex@@QEAA@XZ` (não virtual) | `??1ImGuiDialog@ui@rex@@UEAA@XZ` (virtual), exportado |
| Vtable | `??_7ImGuiDialog@ui@rex@@6B@` sem destrutor | idem, com o "scalar deleting destructor" no slot 0 (`OnShow/OnClose/OnDraw` deslocados) |
| Deleting dtor | inexistente | `??_GImGuiDialog@ui@rex@@UEAAPEAXI@Z` no `.obj` do SDK; `??_GFpsOverlay…`, `??_GCollectibleOverlay…`, `??_GPcSettingsDialog…` no `pc_menu.cpp.obj` |
| Import do exe | `??1…QEAA` | `??1…UEAA` |

Como a decoração do nome mudou (`Q`→`U`), um `banjotooie.exe` antigo **não carrega** com o `rexruntime.dll`
novo (import ausente) em vez de rodar com vtable errado: não há mistura silenciosa de ABIs. Os dois são
sempre recompilados juntos (`tools\build_native.cmd`). Os "deleting destructors" não são exportados (correto:
cada módulo apaga o que criou pelo vtable).

## Testes

| Teste | Resultado |
|---|---|
| Catch2 `rexglue-sdk/tests/unit/ui/imgui_dialog_test.cpp` (7 casos: `has_virtual_destructor` da base e dos derivados do SDK; delete pela base e `unique_ptr<ImGuiDialog>` com `ImGuiDrawer` real sobre janela/contexto falsos; `Close()`+`Draw()`; fence de `Then()`; 3 ciclos de 8 diálogos; `ShowMessageBox`) | **PASS** (`_audit/out/m03/sdk_tests/unit_tests.xml`) |
| Sonda no jogo `g1_dialogos` (ImGuiDrawer real do app, thread da interface): 3 ciclos × 8 diálogos, metade `Close()` (apagados pelo `Draw` do quadro), metade `delete` pela base | **PASS**: 24 criados, 24 destrutores do derivado, 24 dos membros, 12 `OnClose`, 0 pendurados, drawer continua desenhando |
| Menu F1 (Configurações de PC) e START → AJUDA E OPÇÕES → CONFIGURAÇÕES DE PC | auto-teste (F1) e regressão visual PT-BR — ver `REGRESSION_REPORT.md` |
| Encerramentos repetidos | 12/12 — ver `REGRESSION_REPORT.md` |

Riscos restantes (não corrigidos, fora do mínimo): os diálogos XAM são criados/apagados na thread do jogo
(`xam_ui.cpp:99,141,348,505`), sem sincronização com o `ImGuiDrawer`; `~ImGuiDrawer` não verifica diálogos
restantes. Propostas registradas para missão futura.
