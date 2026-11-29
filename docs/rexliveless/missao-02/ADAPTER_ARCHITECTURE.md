# Arquitetura da camada de compatibilidade própria

Pasta: `banjotooie-recomp/src/pc/rexliveless/` (código **do port**; nenhuma linha de terceiros).
Namespace: `banjotooie::rexliveless` (os adaptadores de forma de API usam os namespaces que o RexLiveless
espera: `rex::system`, `rex::ui`, `rex::string`).

```
rexliveless/
  rexliveless.cmake        opção BANJOTOOIE_ENABLE_REXLIVELESS (OFF), biblioteca core, alvo de testes
  core/                    entra no jogo (biblioteca estática banjotooie_rexliveless_core)
    async_worker           trabalhador em segundo plano: fila limitada, cancelamento, prazo, sem detach
    achievement_bus        conquistas: vários consumidores + catálogo (nomes PT-BR, estado, ícones)
    input_gate             porta de entrada: várias fontes de bloqueio (substitui WantsUIInputMode)
    identity_policy        regras de XUID/perfil/saves + SHA-256 de árvores para provar saves intactos
    import_gate            portão dos 46 __imp__: verificação, autorização e encaminhamento ao original
    credential_store       DPAPI + arquivo protegido atômico (para o serviço online futuro)
  graphics/                entra no jogo (mesma biblioteca)
    image_decode           PNG/JPEG/BMP → RGBA8 por WIC, limites antes de alocar
    texture_registry       texturas do ImmediateDrawer: handles com geração, LRU, destruição adiada
  probe/compat_probe       sonda --probe-rexliveless-compat (só roda quando pedida)
  compat_include/          SÓ testes/futuro: forma de API que o RexLiveless ded903c inclui
    rex/system/achievement_manager.h, rex/ui/overlay/achievement_icon_cache.h,
    rexliveless_compat_prelude.h (copy_and_swap_truncating)
  glue/                    SÓ testes/futuro: implementação dessas APIs sobre o core
    achievement_manager_adapter.cpp, achievement_icon_cache_adapter.cpp
  tests/                   banjotooie_rexliveless_tests (fora do build padrão)
```

## Fluxos

**Conquistas.** Jogo → `XGIUserWriteAchievements` → callback **único** do SDK →
`pc::achievements::OnWritten` (grava `conquistas.txt`, registro de sessão; igual a antes) →
`AchievementBus::Publish` (só enfileira) → thread `rl-conquistas` → cada consumidor (Guide/serviço online
futuros; hoje nenhum). Leitura: `AchievementBus::ListAchievements` → `pc_achievements::CatalogRecords`
(XDBF + tabela PT-BR + datas) → `rex::system::AchievementManager` do port.

**Entrada.** SDK `InputSystem::IsBlocked()` (em `GetState`/`GetKeystroke`) → callback →
`InputGate::BlocksGameInput()` → fontes: `pc_menu` (menu de PC/aviso; único hoje) e, no futuro, o Guide.

**Ícones/texturas.** `AchievementIconCache::GetIcon(info)` → `AchievementBus::AchievementImage(image_id)`
(bytes do XDBF) → `DecodeImageToRgba8` → `TextureRegistry::Create` → `ImmediateDrawer::CreateTexture`.

**Imports.** Inicialização futura do RexLiveless → `ImportGate::Verify(kRexLivelessImports)` → só instala se
os 46 originais estiverem no `rexruntime.dll`; `Forward` chama o original.

## Contratos de ciclo de vida

- Singletons do processo (`AchievementBus::Instance()`, `InputGate::Instance()`) são criados sob demanda e
  **nunca destruídos** (o jogo pode sair por caminhos que não rodam destrutores estáticos em ordem); o
  desligamento ordenado está em `BanjotooieApp::OnShutdown`: `ClearCatalog()` (o catálogo lê o
  `kernel_state` do runtime) e `Shutdown(500 ms)` do barramento antes de o runtime cair, e o ponteiro do
  drawer da sonda é limpo. Instâncias de teste são objetos normais.
- A thread do barramento (`rl-conquistas`) só nasce no primeiro `Subscribe`: no build padrão, sem
  consumidores, nenhuma thread nova existe e um evento sem consumidor não é enfileirado nem marcado como
  visto (`no_consumers`).
- `AsyncWorker` nunca faz `detach`: o destrutor dá até 5 s ao `Shutdown` e depois espera a tarefa
  cooperativa terminar. Tarefas devem consultar o `CancellationToken`.
- `TextureRegistry` destrói texturas só em `CollectGarbage()` fora de um quadro e precisa ser destruído na
  thread da interface, antes do `ImmediateDrawer` (o D3D12 adia a liberação na GPU, mas o objeto C++ é
  usado no desenho do quadro: `d3d12_immediate_drawer.cpp:472-483`, `:593-608`).

## Regras de projeto seguidas

- Nada bloqueia a thread do jogo: `Publish` enfileira (medido 8 µs na sonda); consultas de entrada
  < 2 µs (teste de custo).
- Sem stub que finge sucesso: toda falha volta como `std::nullopt`/`false` e é contada (falhas de
  fábrica de textura, de fonte de entrada, de consumidor, de resolvedor).
- Exceções de componentes nunca atravessam para o jogo (capturadas e contadas).
- Build padrão: a única mudança de comportamento observável é nenhuma; a regressão completa está em
  `REGRESSION_REPORT.md`.
