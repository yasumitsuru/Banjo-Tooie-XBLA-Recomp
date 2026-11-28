# Compatibilidade do RexLiveless com o ReXGlue SDK local — Missão 00B

Data: 2026-11-28. Caminhos relativos à raiz do repositório (`app/`). Revisão analisada do RexLiveless:
`ded903c65213054df55eeda88cc935c5f47641c0` (`SolarCookies/RexLiveless` `main` = `0.10.1`), clone isolado em
`_audit/out/m00b/upstream/RexLiveless`. SDK comparado: o fork **local** `rexglue-sdk/` `1830775`
(`v0.8.0-21`, 16 commits do port sobre `035aa25`), não só o público. Convenções: **FATO** = verificado em
arquivo/comando citado; **INFERÊNCIA**; **NOT_VERIFIED**.

Autoria: o subagente 01 levantou os rascunhos (`_audit/out/m00b/agente-01/`: imports do jogo, `__imp__`
definidos pelo RexLiveless, cabeçalhos `rex/…`, exports do `rexruntime.dll`) e escreveu
`BUILD_BASELINE.md`; parou por limite de uso da API antes deste documento, que foi escrito pelo
orquestrador a partir desses rascunhos e de verificações próprias (comandos na §7).

## 1. Conclusão

**O main do RexLiveless (`ded903c`) não compila contra o SDK local sem adaptação, mas a distância é
pequena e localizada.** Dos 26 cabeçalhos `rex/…` que ele inclui, 24 existem com o mesmo caminho; as APIs
de memória, cvar, kernel, enumeradores, overlapped, ImGui, ImmediateDrawer e keybinds existem com a mesma
forma. Faltam três blocos:

1. **Gerenciador de conquistas** (`rex/system/achievement_manager.h`, `KernelState::achievements()`,
   `AchievementInfo`, `AchievementEvent`, `RegisterUnlockCallback`, `ListAchievements`, `IsUnlocked`,
   `GetUnlockTime`, `UnregisterCallback`) — **MISSING_API**. O SDK local tem só
   `SetAchievementWrittenCallback` (um único ponteiro de função), já ocupado pelo port.
2. **Cache de ícones de conquistas** (`rex/ui/overlay/achievement_icon_cache.h`,
   `rex::ui::AchievementIconCache`) — **MISSING_API**; entrou no rexglue público em `a7351450`
   ("feat(ui): add achievement icon cache").
3. **`ReXApp::WantsUIInputMode()`** — **MISSING_API**; o port já bloqueia a entrada por
   `InputSystem::SetBlockedCallback` (`banjotooie-recomp/src/banjotooie_app.cpp:521`), que serve de
   adaptador.

E detalhes de nome: `rex::string::copy_and_swap_truncating` (no SDK local:
`util_copy_and_swap_truncating`, `rexglue-sdk/include/rex/string/util.h:70`), constante
`rex::system::xam::X_USER_XUID_ONLINE` e estruturas `X_CREATE_FRIENDS_ENUMERATOR`/`X_ONLINE_FRIEND`
(ausentes). O cvar `xlive_web_enabled` não existe no SDK local; o RexLiveless o desliga com
`SetFlagByName` ("no-op em SDKs sem essa configuração", `guide.cpp:424`), então a ausência é inofensiva.

**A interceptação de imports funciona com o nosso linker** (teste isolado de linkedição, §5): uma definição
forte `extern "C"` no executável vence a biblioteca de importação do `rexruntime.dll`, sem erro de símbolo
duplicado. Os 46 nomes que o RexLiveless intercepta são exportados pelo `rexruntime.dll` local com o
mesmo nome, então o `CallOriginal` (`src/guest.cpp:23-50`, `GetProcAddress` em todos os módulos) acha a
implementação original.

**Revisão recomendada:** `ded903c`. O PR8/PR9 (`444ef71`, "updated for use with latest dev of rexglue") e o
fork `masterspike52/RexLiveless` `latest-sdk` trocam a API para `rex::ui::IUISystem`,
`rex::SettingsRegistry`, `rex::Result`, `ImTextureID` e `REX_RUNTIME()->GetMembase()`
(`UPSTREAM_AUDIT.md` §1.3) — o SDK pós-v0.10, **mais distante** do fork local. Além disso, `444ef71` não
contém `cc2ebc0` (RexGlass compat) nem `ded903c` (XNetRandom).

## 2. Que versão do SDK o `ded903c` espera

| Indício | Onde | Leitura |
|---|---|---|
| Usa `rex::ReXApp`, `ImGuiDrawer`, `ImmediateDrawer`, `OnConfigureFonts`, `OnCreateDialogs` | `include/rexglue_guide/guide.h:4-17` | API "app" que o fork local ainda tem (`rexglue-sdk/include/rex/rex_app.h:108,137,182`) |
| Inclui `rex/system/achievement_manager.h` e `rex/ui/overlay/achievement_icon_cache.h` | `_audit/out/m00b/agente-01/rl_rex_includes.txt` | recursos do rexglue público posteriores à base `035aa25` (o cache entrou em `a7351450`) |
| Chama `WantsUIInputMode()` e desliga `xlive_web_enabled` | `README.md` §3 e "What the Guide takes over" | também posteriores à base do fork |
| PR8 (2026-11-10) porta para `IUISystem`/`TitleApp` | `git diff 0bab9d2 444ef71` | o "latest dev" é o SDK ≥ v0.11 |

**INFERÊNCIA:** o `ded903c` foi escrito para um rexglue público intermediário (entre a base do fork e a
reestruturação de API do v0.11), com a API de app antiga mas já com o gerenciador de conquistas e o cache
de ícones. Por isso é a revisão mais próxima do SDK local: as diferenças são acréscimos, não
reestruturação. A versão exata (tag) do rexglue público que casa com `ded903c` ficou **NOT_VERIFIED** (o
subagente 01 clonou o rexglue público em `_audit/out/m00b/agente-01/rexglue-public.git`, mas não terminou o
`git log -S` de cada API).

## 3. Inventário das APIs do SDK usadas pelo RexLiveless

Levantado com `grep` nos fontes do clone e conferido no SDK local (§7). "SIM" = existe com a mesma forma.

| API usada | No SDK local? | Arquivo e linha (SDK local) |
|---|---|---|
| `REX_FUNC`, `REX_EXTERN` | SIM | `include/rex/ppc/context.h:50-51` |
| `REX_KERNEL_STATE()`, `REX_KERNEL_MEMORY()` | SIM | `include/rex/system/kernel_state.h:70-71` |
| `KernelState::title_id()`, `title_xdbf()`, `emulator()` | SIM | `kernel_state.h:189,194,195` |
| `BroadcastNotification(id, data)` | SIM | `kernel_state.h:291` |
| `CompleteOverlappedImmediate`, `CompleteOverlappedEx`, `CompleteOverlappedDeferredEx` | SIM | `kernel_state.h:296,299,307` |
| `XEnumerator`, `XStaticUntypedEnumerator` | SIM | `include/rex/system/xenumerator.h:74` |
| `XOverlappedSet*`, `XOverlappedGetEvent` | SIM | `include/rex/system/xio.h:83` (e vizinhas) |
| `XThread::GetCurrentThreadHandle` | SIM | `include/rex/system/xthread.h:314` |
| `XdbfSection::kImage/kMetadata` | SIM | `include/rex/system/util/xdbf_utils.h:28-30` |
| `rex::memory::load_and_swap/store_and_swap` | SIM | `include/rex/memory/utils.h` |
| `rex::cvar::SetFlagByName/GetFlagByName/GetFlagInfo/ListFlags/ResetToDefault/SaveConfig`, `FlagType::Command`, `Lifecycle::kRequiresRestart` | SIM | `include/rex/cvar.h:35-197` |
| `rex::filesystem::GetExecutableFolder` | SIM | `include/rex/filesystem.h:37` |
| `rex::ui::ImGuiDialog`, `ImGuiDrawer::AddDialog/RemoveDialog` | SIM | `include/rex/ui/imgui_dialog.h`, `imgui_drawer.h` |
| `rex::ui::ImmediateDrawer`, `ImmediateTexture`, `ImmediateTextureFilter::kLinear` | SIM | `include/rex/ui/immediate_drawer.h:21-24` |
| `rex::ui::RegisterBind/UnregisterBind` | SIM | `include/rex/ui/keybinds.h:14-21` |
| `ReXApp::immediate_drawer()`, `app_context()` | SIM | `include/rex/rex_app.h:182`, `include/rex/runtime.h:128` |
| `ReXApp::OnConfigureFonts(ImFontAtlas*)`, `OnCreateDialogs(ImGuiDrawer*)`, `OnShutdown()` | SIM | `rex_app.h:137,108,111` |
| cvar `guide_button` | SIM | `include/rex/input/flags.h:16` |
| `ReXApp::WantsUIInputMode()` | **NÃO** | — (adaptador: `SetBlockedCallback`) |
| `KernelState::achievements()` e tipos `AchievementInfo/Event/ListenerHandle` | **NÃO** | — |
| `rex::ui::AchievementIconCache` | **NÃO** | — |
| `rex::string::copy_and_swap_truncating` | **NÃO** (nome diferente) | `include/rex/string/util.h:70` (`util_copy_and_swap_truncating`) |
| `rex::system::xam::X_USER_XUID_ONLINE` | **NÃO** | — (constante 2 no XDK; trivial) |
| `rex::kernel::xam::apps::X_CREATE_FRIENDS_ENUMERATOR`, `X_ONLINE_FRIEND` | **NÃO** (o namespace `apps` existe: `include/rex/kernel/xam/apps/app.h:19`) | — |
| cvar `xlive_web_enabled` | **NÃO** (inofensivo) | — |
| ImGui (`imgui.h`, `imgui_internal.h`) | SIM, mas o include não propaga por `rex::runtime` no caminho `REXSDK_DIR` | `banjotooie-recomp/CMakeLists.txt:96-103` (regra por arquivo; ver `BUILD_BASELINE.md` §3.1) |
| SDL3 (`SDL_InitSubSystem(SDL_INIT_GAMEPAD)`, `SDL_OpenAudioDeviceStream`) | SIM, estático (`SDL3-static.lib`) | `out/native/build.ninja` (link do exe) |

## 4. Imports do jogo afetados

FATO (`_audit/out/m00b/agente-01/game_imp_used.txt`, `rl_imp_defs.txt`, `rl_imp_used_by_game.txt`): o
código gerado do Banjo-Tooie usa 181 imports `__imp__*`; o RexLiveless define 46; **11** estão na
interseção — `XamUserGetSigninState`, `XamUserGetSigninInfo`, `XamUserGetXUID`, `XamUserGetName`,
`XamContentGetCreator`, `XamInputGetState`, `XamShowSigninUI`, `XamShowGamerCardUIForXUID`,
`XamUserCreateStatsEnumerator`, `XMsgInProcessCall`, `XMsgStartIORequest`. Os 31 `NetDll_*`/`XNet*`,
`XamShowKeyboardUI`, `XamUserCheckPrivilege`, `XamUserAreUsersFriends` e `XamCreateEnumeratorHandle` não
são chamados pelo jogo: as substituições deles ficam inertes no Banjo. Detalhes por import e risco:
`PROFILE_XUID_SAVES.md`.

## 5. Interceptação de símbolos e ABI

| Fato | Evidência |
|---|---|
| O código gerado declara os imports como funções `extern "C"` comuns, sem `dllimport`: `DECLARE_REX_FUNC(__imp__XamUserGetXUID)` → `REX_EXTERN` → `extern "C" void __imp__XamUserGetXUID(PPCContext&, uint8_t*)` | `banjotooie-recomp/generated/default/banjotooie_init.h:51-57,22525`; `rexglue-sdk/include/rex/ppc/context.h:50-51` |
| O runtime define cada import com `REX_EXPORT(__imp__X, …)` (= `extern "C" REX_FUNC`) e o `rexruntime.dll` exporta todos os símbolos por um `.def` gerado (`cmake -E __create_def`) | `rexglue-sdk/include/rex/hook.h:36-47,72-74`; `out/native/build.ninja:10956-10960` |
| Linker: `lld-link` (Clang 19.1.5), exe ligado com `rexruntime.lib` (biblioteca de importação) | `BUILD_BASELINE.md` §2 |
| Os 46 nomes interceptados existem como exports do `rexruntime.dll` local | `_audit/out/m00b/agente-01/rexruntime_exports.txt` (comparação por nome exato: 46/46) |
| **Teste isolado de linkedição** (`_audit/out/m00b/linktest/`): `b.cpp` chama `__imp__XamUserGetXUID` e `__imp__XamUserGetName`; `a.cpp` define `__imp__XamUserGetXUID`. Com `a.o`: link exit 0, tabela de importação do exe só com `__imp__XamUserGetName`. Sem `a.o`: importa os dois. | `imports.txt`, `imports_sem_override.txt`, `link.log`, `SHA256SUMS.txt` na mesma pasta |

**Conclusão (FATO no nível de link):** a definição no executável substitui a do runtime para todas as
chamadas feitas pelo código do jogo (que está no executável), sem símbolo duplicado — o `lld-link` só puxa
o membro da biblioteca de importação para símbolos ainda indefinidos. Chamadas feitas **dentro** do
`rexruntime.dll` continuam indo à implementação do runtime (INFERÊNCIA pela estrutura; relevante: o
runtime não vê o XUID online).

ABI: a assinatura `void(PPCContext&, uint8_t*)` é a mesma nos dois lados (`REX_FUNC`); o RexLiveless lê
argumentos dos registradores do convidado (`ctx.r3..r7`) e escreve na memória do convidado em
big-endian (`store_and_swap`), como o runtime. **NOT_VERIFIED:** execução real (o teste não roda o
binário) e compatibilidade binária do `PPCContext` entre a revisão para a qual o `ded903c` foi escrito e a
nossa (ambas usam o mesmo cabeçalho; uma compilação real confirmará).

Risco específico: se um nome mudar no SDK, o `CallOriginal` não acha a função e **não faz nada**
(`src/guest.h:18-20`), deixando saídas sem escrever. Para `XamContentGetCreator` isso pode deixar
`is_creator` com lixo e o jogo oferecer **apagar o save** (`PROFILE_XUID_SAVES.md` §3). A integração
precisa de uma verificação na inicialização: todos os originais resolvidos, senão RexLiveless desligado.

## 6. Compilação e linkedição

| Item | Estado | Nota |
|---|---|---|
| Fontes compiladas dentro do exe (`rexglue_guide_attach`) | COMPATIBLE com a nossa estrutura (`rexglue_setup_target` existe em `generated/rexglue.cmake:45-54`) | precisa da mesma regra de include do ImGui por arquivo (`BUILD_BASELINE.md` §3.1, item 11 da §8) |
| `.inc` dos assets gerados no configure (`file(GLOB_RECURSE assets/*)`) | COMPATIBLE | gera `.inc` até de arquivos não usados (JPEG de 1 MB) |
| `comdlg32`, `ole32`, `#pragma comment(lib, ws2_32/winhttp/iphlpapi)` | COMPATIBLE com Clang em modo MSVC (pragmas valem) | INFERÊNCIA pelo alvo `x86_64-pc-windows-msvc` |
| C++20 designated initializers (`{.title_name = …}`) | COMPATIBLE (`-std=gnu++23`) | `build.ninja:73` |
| `src/http.cpp` com um byte NUL literal e CRLF | NOT_VERIFIED | Clang aceita NUL em literal com aviso (`UPSTREAM_AUDIT.md` §2.2) |
| Teste `-fsyntax-only` de cada `.cpp` | **NOT_RUN** | o subagente 01 parou antes; fica como primeira tarefa da Missão 02 do novo plano |

## 7. Comandos usados nesta verificação

- `grep -rn` de cada API no `rexglue-sdk/include` e `rexglue-sdk/src` (função `chk` registrada no
  relatório da sessão; resultados na §3).
- Comparação de `rl_imp_defs.txt` com `rexruntime_exports.txt` por nome exato.
- Teste de link: `clang++ --target=x86_64-pc-windows-msvc -O2 -ffreestanding -c a.cpp/b.cpp` e
  `lld-link -nologo -entry:entry -subsystem:console -nodefaultlib a.o b.o rexglue-sdk/out/win-amd64/rexruntime.lib`,
  depois `llvm-objdump -p` (Clang/LLD do VS 2022 Build Tools). Nada foi executado.
