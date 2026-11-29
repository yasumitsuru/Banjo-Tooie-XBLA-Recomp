# Matriz de compatibilidade atualizada — Missão 02

Base: `docs/rexliveless/COMPATIBILITY_MATRIX.md` (Missão 00B). Aqui só o que **mudou** com as evidências da
Missão 02 (compilação real `-fsyntax-only`, camada própria, testes e sonda no runtime). As linhas não
repetidas continuam como na 00B.

Legenda de evidência: **C** = compilação exploratória (`_audit/out/m02/compile/`), **U** = teste unitário
(`banjotooie_rexliveless_tests`, 107 casos), **S** = sonda no jogo real (`--probe-rexliveless-compat`),
**L** = leitura de código.

| Componente | Status 00B | Status M02 | O que o port tem agora | Evidência | Risco restante |
|---|---|---|---|---|---|
| Bloqueio de entrada (`WantsUIInputMode`) | REQUIRES_ADAPTER | **ADAPTER_READY** | `InputGate` (várias fontes; o Guide entraria como fonte); `SetBlockedCallback` já passa por ela, mesmo comportamento | U (13 casos), S (`entrada`) | baixo |
| Texturas (`ImmediateDrawer`) | COMPATIBLE | **COMPATIBLE (provado)** | `TextureRegistry` (handles com geração, LRU 64 MiB, quadro protegido, destruição adiada) | U (18), S (`texturas`: 33 criadas/33 destruídas) | baixo |
| Conquistas (dados, `KernelState::achievements()`) | REQUIRES_ADAPTER | **ADAPTER_READY + SDK_GAP** | `AchievementBus` (vários consumidores) + `rex::system::AchievementManager` do port (`PortAchievementManager()`); o port continua dono do callback do SDK | U (17), S (`catalogo`, `barramento`); C: G2 | médio: o upstream chama `kernel->achievements()` (G2) |
| Conquistas (ícones, `AchievementIconCache`) | REQUIRES_BACKPORT | **ADAPTER_READY** | implementação própria: imagem do XDBF → WIC → textura, cache positivo e negativo | U, S (`icones`: 12/12 64×64) | baixo |
| Metadados (`Runtime::FindMetadataPath/FindEmbeddedMetadata`) | não listado | **SDK_GAP** (G3/G4) | ícones vêm do catálogo do port | C | médio |
| Diálogos (`ImGuiDialog`) | COMPATIBLE | **INCOMPATIBLE (G1)** | — (classe do SDK) | C: 17 fontes; L: `imgui_dialog.h:29` destrutor não virtual + `imgui_dialog.cpp:51` `delete this` | **alto**: além do erro de compilação, UB latente ao apagar um `GuideDialog` |
| Strings (`copy_and_swap_truncating`) | REQUIRES_ADAPTER | **ADAPTER_READY** | prelúdio `rexliveless_compat_prelude.h` (encaminha para `util_copy_and_swap_truncating`) | C: `xam_live.cpp` passa a compilar | baixo |
| `X_USER_XUID_ONLINE` | REQUIRES_ADAPTER | **COMPATIBLE** | o próprio upstream define (`src/account_info.h:35`, 0x02); o port usa o mesmo valor em `identity_policy.h` | C, L | baixo |
| `X_CREATE_FRIENDS_ENUMERATOR`, `X_ONLINE_FRIEND` | REQUIRES_BACKPORT | **COMPATIBLE** | definidos no próprio upstream (`src/xlivebase_app.h:75,144`) | C | baixo |
| Exports do runtime (46 `__imp__`) | COMPATIBLE | **COMPATIBLE (provado no runtime)** | `ImportGate`: só autoriza instalar com os 46 resolvidos no `rexruntime.dll`; desligada por padrão | S (`imports`: 46/46; exe exporta 0) | baixo |
| Dono do save (`XamContentGetCreator`) | COMPATIBLE, risco alto | **POLÍTICA PRONTA** | `IdentityPolicy::CreatorOverride`: sem o original resolvido → não instala; com ele, mantém `is_creator` e XUID do runtime | U (8 cenários em cópias isoladas) | médio até teste com conta real |
| Identidade / XUID | COMPATIBLE (link), risco alto | **POLÍTICA PRONTA** | XUID de dados sempre o offline `B13EBABEBABEBABE`; online só quando o jogo pede o tipo online | U, S (`identidade`) | médio |
| Notificação de sign-in | COMPATIBLE, risco alto | **POLÍTICA PRONTA** | `ShouldNotifySigninChange`: só na tela de título/menu | U | médio (reação do jogo NOT_VERIFIED) |
| Assíncrono / rede | — | **INFRA PRONTA** | `AsyncWorker` (fila limitada, cancelamento, prazo, sem detach); nenhuma rede implementada | U (22) | baixo |
| Credenciais | — | **INFRA PRONTA** | `credential_store` (DPAPI do usuário, arquivo atômico com cabeçalho, zeragem) | U (23) | baixo |
| CMake | PARTIALLY_COMPATIBLE | **PRONTO (OFF)** | `BANJOTOOIE_ENABLE_REXLIVELESS` OFF por padrão; ON para com `FATAL_ERROR` (licença + G1–G4); alvo de testes fora do build padrão | build padrão PASS | baixo |
| Compilação dos fontes do upstream | NOT_VERIFIED | **PARTIAL: 21/38 com shims** | — | C | ver G1–G4 |
| Linkagem/execução do upstream | NOT_VERIFIED | **BLOCKED_LICENSE** | — | — | — |

## Resumo

- 21 dos 38 fontes (toda a parte XAM/rede/Live/entrada) compilam contra o SDK local com os cabeçalhos do
  port; os 17 do Guide param em 4 lacunas que exigem mudança no SDK **ou** patch no upstream
  (`BUILD_COMPATIBILITY.md`).
- Tudo o que o port precisa oferecer ao RexLiveless (conquistas com vários consumidores, ícones, texturas,
  entrada, identidade, portão de imports, assíncrono, credenciais) existe, é código próprio e está testado.
