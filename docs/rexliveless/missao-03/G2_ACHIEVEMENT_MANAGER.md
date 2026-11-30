# G2 — `KernelState::achievements()` e o gerenciador de conquistas

## Causa-raiz

O RexLiveless chama `REX_KERNEL_STATE()->achievements()` (`src/guide.cpp:99`; `src/guide_games.cpp:40,194,
260,288,314`) e usa no resultado `ListAchievements()`, `IsUnlocked(id)`, `GetUnlockTime(id)`,
`RegisterUnlockCallback(cb)` e `UnregisterCallback(h)` (callbacks vindos de qualquer thread; ele enfileira
sob trava). O `KernelState` do SDK local não tinha esse método, e C++ não permite acrescentar membros a uma
classe por fora — por isso a Missão 02 só conseguiu um cabeçalho com a forma da API e o acesso alternativo
`PortAchievementManager()`.

## Alternativas comparadas

| Alternativa | Resultado |
|---|---|
| 1. Reutilizar só a camada da M02 | insuficiente: o upstream chama `kernel->achievements()` |
| 2. Adaptador adicional do port | não alcança um método de `KernelState` |
| 3. **Interface genérica de extensão no SDK** | **escolhida**: o SDK define o contrato e o ponto de instalação; o port implementa |
| 4. Mudança no SDK com dados de conquistas | descartada: o SDK passaria a conhecer catálogo/arquivo do jogo |
| 5. Patch no upstream (`PortAchievementManager()`) | descartada: modificar código de terceiros sem licença |

## Solução

SDK (commit `7f753b9`):
- `include/rex/system/achievement_manager.h` (novo, genérico, só biblioteca padrão): `AchievementInfo`,
  `AchievementEvent`, `AchievementListenerHandle` (0 = inválido), `AchievementCallback`, classe abstrata
  `AchievementManager` (destrutor virtual; `ListAchievements`, `FindAchievement`, `IsUnlocked`,
  `GetUnlockTime`, `RegisterUnlockCallback`, `UnregisterCallback`) e `NullAchievementManager` (sem
  conquistas: lista vazia, `false`, `0`, inscrição recusada com `0` — estado honesto, não sucesso falso).
- `KernelState::achievements() const` devolve o gerenciador instalado ou o nulo estático;
  `KernelState::SetAchievementManager(AchievementManager*)` instala (o SDK **não é dono**; `nullptr` volta ao
  nulo; ponteiro `std::atomic`, release/acquire). Contrato documentado: quem instala garante a vida do objeto
  e para a entrega de eventos antes de trocar/zerar.

Port (commits `5e1e5f3`, `3117194`):
- `glue/achievement_manager_adapter.cpp`: `PortAchievementManagerImpl final : rex::system::AchievementManager`
  sobre o `AchievementBus` da M02 (catálogo PT-BR/XDBF, `conquistas.txt`, filtro `first_time = false`);
  acessor `banjotooie::rexliveless::PortAchievementManager()` (`glue/port_achievement_manager.h`), instância
  do processo nunca destruída. Agora entra no jogo (biblioteca `banjotooie_rexliveless_core`).
- `BanjotooieApp::OnPreLaunchModule`: `kernel_state()->SetAchievementManager(&PortAchievementManager())`
  depois de `pc::achievements::Install`.
- `BanjotooieApp::OnShutdown` (ordem corrigida pela revisão 05): 1) `AchievementBus::Shutdown(500 ms)` — para
  a entrega e solta as inscrições; 2) `SetAchievementManager(nullptr)`; 3) `ClearCatalog()` (o catálogo lê o
  `kernel_state`).
- O cabeçalho `compat_include/rex/system/achievement_manager.h` foi removido: o SDK o fornece.

Preservado: IDs originais (52–63), gamerscore do XDBF, nomes PT-BR do port (versão global: texto do XEX),
`conquistas.txt` (persistência local), o callback único do SDK (`SetAchievementWrittenCallback`, ainda do
port), funcionamento offline. Nenhuma sincronização online.

## ABI

`sizeof(KernelState)` cresce 8 bytes (membro no fim). Exports novos:
`?achievements@KernelState@system@rex@@QEBAAEAVAchievementManager@23@XZ` e
`?SetAchievementManager@KernelState@system@rex@@QEAAXPEAVAchievementManager@23@@Z` (o exe novo os importa; com
uma DLL antiga não carrega). Sem dependência circular: o SDK não inclui nada do port.

## Testes

| Teste | Resultado |
|---|---|
| Catch2 `tests/unit/system/achievement_manager_test.cpp` (nulo vazio/false/0/recusa; destrutor virtual; implementação de teste pela base) | PASS |
| Port `gerenciador: …` (8 casos: lista/busca PT-BR, callback e remoção provada com segundo inscrito, reinformada sem evento, uso pela referência do contrato, fora do catálogo, handles 0/desconhecido/repetido, callback que lança, reentrância) + `conquistas: …` (15, inclui Shutdown durante callback, concorrência, duplicados, ausência de consumidores, Shutdown solta capturas) | PASS (113/113 no total) |
| Sonda `g2_conquistas_sdk`: `kernel->achievements()` é o gerenciador do port, 12 conquistas, callback pelo SDK entregue, remoção efetiva com outro inscrito recebendo | PASS |
| Conquistas no jogo (menu principal e pausa) | bateria — ver `REGRESSION_REPORT.md` |
