# Adaptador de conquistas (vários consumidores)

## Problema

O SDK do port tem **um único** callback de conquista (`SetAchievementWrittenCallback`, ponteiro global em
`rexglue-sdk/src/kernel/xam/apps/xgi_app.cpp:25-28`), já usado por `pc::achievements`. O RexLiveless quer o
mesmo evento (aviso do Guide, envio online) e chama `kernel->achievements()`, que não existe no SDK local.

## Solução

1. **O port continua dono do callback do SDK.** `pc_achievements.cpp::Record` faz tudo o que fazia (grava
   `conquistas.txt` com data local, registro de sessão) e **depois** chama
   `AchievementBus::Instance().Publish({id, FILETIME, first_time})`.
2. **`core/achievement_bus`**: vários consumidores (`Subscribe`/`Unsubscribe`), entrega numa thread própria
   (`AsyncWorker` `rl-conquistas`, fila de 256), em ordem.
   - `Publish` nunca bloqueia (sonda: 8 µs); duplicada na sessão é entregue uma vez (`ResetDuplicates` para
     troca de perfil); fila cheia/desligado → `false` e contado; sem consumidores → não enfileira, não marca
     como visto (`no_consumers`) e a thread nem é criada.
   - `Unsubscribe(h, false)` nunca espera; `Flush` de dentro de um consumidor devolve `false` na hora.
   - Catálogo em cache (o Guide consulta a cada quadro): descartado por `SetCatalog`, `Publish` e
     `InvalidateCatalog`; listas vazias (tabela do jogo ainda não carregada) não são guardadas.
   - Exceção de um consumidor é capturada e contada; os outros recebem o evento.
   - `Unsubscribe` de outra thread espera o callback em andamento daquele consumidor; de dentro do próprio
     callback não espera (sem deadlock).
   - `Shutdown(espera)`: para de aceitar, descarta pendentes, espera o callback atual.
   - Catálogo: `SetCatalog(lista, imagem)` registrado por `pc::achievements::Install` —
     `CatalogRecords()` (XDBF do jogo + nomes PT-BR do port + `conquistas.txt`) e `CatalogImage()` (bytes
     da seção de imagens do XDBF).
3. **`glue/achievement_manager_adapter.cpp`**: implementa `rex::system::AchievementManager` (forma de API do
   upstream, em `compat_include/rex/system/achievement_manager.h`) sobre o barramento:
   `ListAchievements`, `FindAchievement`, `IsUnlocked`, `GetUnlockTime` (FILETIME), `RegisterUnlockCallback`,
   `UnregisterCallback`; acesso por `rex::system::PortAchievementManager()` no lugar de
   `kernel->achievements()` (lacuna G2). Eventos com `first_time = false` (o jogo reinformou uma conquista
   já obtida neste PC) não chegam aos callbacks: o Guide não repete o aviso.

## Datas

`conquistas.txt` guarda "AAAA-MM-DD HH:MM" em hora **local** (formato da M04, mantido). A conversão para
FILETIME UTC (`WhenToFiletime`) usa `mktime` (hora local → UTC) e tem resolução de minuto.

## PT-BR

Os nomes curtos da tabela `kPtBr` (12 conquistas, ids 52–63) valem também para o catálogo; a sonda leu
"KLUNGO NOCAUTEADO", "CAÇA AO TESOURO", "SURRA GERAL"… (`_audit/out/m02/sonda/r2/compat.json`). A versão
global usa o texto do XEX. A tabela do port tem um texto só por conquista, usado como descrição obtida e
bloqueada. Estratégia de localização do Guide: `INPUT_COMPATIBILITY.md` §PT-BR.

## Evidências

- Testes: `conquistas: …` (14 casos: vários consumidores, duplicadas, Unsubscribe, exceção, não bloqueio,
  auto-remoção, espera do callback, Shutdown durante callback, concorrência 4 threads × 50, catálogo com
  fonte que lança) e `gerenciador: …` (3 casos, inclusive conquista reinformada sem aviso).
- Sonda no jogo: `catalogo` (12 conquistas com nome), `icones` (12/12 decodificados 64×64), `barramento`
  (evento sintético 0xFFFE entregue 1 vez em outra thread).
- Regressão: bateria `conquistas` (menu principal e pausa) — ver `REGRESSION_REPORT.md`.
