# Funcionamento offline e serviços online — Missão 00B

Data: 2026-11-28. Caminhos relativos à raiz `app/`; arquivos do RexLiveless relativos ao clone
`_audit/out/m00b/upstream/RexLiveless` (`ded903c`). Nada foi executado; o servidor `rexliveless.xyz` não foi
contatado. (Frente do subagente 03, interrompido por limite de uso; concluída pelo orquestrador.)

## 1. Requisito

O Banjo-Tooie tem de funcionar exatamente como hoje: sem internet, sem cadastro, sem autenticação, com o
servidor fora do ar, com a integração desligada e durante falhas e timeouts. O RexLiveless é opcional e
**desligado por padrão** até haver licença (`SECURITY_AND_LICENSE.md`).

## 2. Comportamento do RexLiveless por situação

| Situação | O que o código faz (FATO, salvo indicação) | Efeito no jogo |
|---|---|---|
| Integração **não compilada** (opção de build desligada) | nenhum `__imp__` do Guide no exe | idêntico a hoje (é a linha de base) |
| Compilada, mas **desligada em tempo de execução** | **não existe** no `ded903c`: `Install` sempre ativa o Guide e as substituições são definidas no exe | precisa de um interruptor nosso (cvar/argumento) que faça cada substituição chamar o original; ver `ARCHITECTURE.md` |
| Sem conta (primeira execução, ou recusou o login) | toda substituição vê `UserSnapshot(...).signed_in == false` e chama o original (`src/xam_live.cpp:150-275`, `src/live_stats.cpp:585`, `src/live_sessions.cpp:560-638`) | igual a hoje (INFERÊNCIA forte) |
| Tela de login ao iniciar | abre sozinha se não houver conta lembrada, salvo `Config::sign_in_at_startup` devolver `false`; `ready_for_sign_in` adia | **deve ficar desligada** (não abrir login sozinho no Banjo) |
| Sem internet / servidor fora do ar | requisições HTTP falham com mensagem ("Can't connect to the RexLiveless server."); o estado do Guide vem do último `Snapshot()` em memória | o jogo continua; Guide mostra erro |
| Timeout | 8000 ms por requisição na thread de trabalho (`src/http.h:33`, `WinHttpSetTimeouts`, `http.cpp:120`); 5000 ms nas chamadas de estatísticas e sessões (`live_stats.cpp:177`) | **risco:** `XUserReadStats`/enumerador de estatísticas fazem a requisição **na thread do jogo que chamou** (`live_stats.cpp:448-482`, `StatsEnumerator::WriteItems` → `Read` → `Api` síncrono): até 5 s parado por chamada com conta ativa e servidor lento. `XSessionWriteStats` usa `std::thread` (assíncrono) |
| Certificado inválido | WinHTTP recusa ("certificate isn't valid", `http.cpp:131-134`) | Guide mostra erro; jogo continua |
| Conta lembrada, token expirado | NOT_VERIFIED (resposta do servidor) | — |
| `REXLIVELESS_MOCK=1` | backend falso com amigos e mensagens de exemplo (`src/mock_backend.cpp`, 374 linhas) | só para desenvolvimento: **não** é modo offline do produto (dados fictícios aparecem no Guide e o jogo vê um perfil "LIVE" fictício) |

**Diferença entre offline definitivo e mock:** o modo offline do produto deve ser "sem conta" (todas as
substituições passam ao original) ou "integração desligada". O mock serve para testar a interface e os
fluxos sem servidor; não deve ser usado por jogadores.

## 3. Viabilidade por funcionalidade

Legenda: VIÁVEL · VIÁVEL_COM_ADAPTAÇÃO · DEPENDE_DO_JOGO · NÃO_APLICÁVEL · NOT_VERIFIED. "Genérico" = funciona
para qualquer título; "Banjo" = depende do código do jogo.

| Funcionalidade | Classificação | Genérico / Banjo | Base |
|---|---|---|---|
| Xbox Guide (blades, F10, botão Guide) | VIÁVEL_COM_ADAPTAÇÃO | genérico | API de UI compatível; `WantsUIInputMode` por adaptador (`COMPATIBILITY_MATRIX.md`) |
| Perfis (criar, entrar, sair) | VIÁVEL_COM_ADAPTAÇÃO | genérico | `src/guide_account.cpp`; data_dir portátil (`PORTABLE_LAUNCHER_PLAN.md`) |
| Gamertag | VIÁVEL | Banjo usa `XamUserGetName` | a gamertag aparece onde o jogo a mostra (NOT_VERIFIED onde) |
| Gamerpics | VIÁVEL (local) / NOT_VERIFIED (licença) | genérico | assets recriados sem licença; `xboxgamer.pics` externo |
| Conquistas (toast, lista, envio) | VIÁVEL_COM_ADAPTAÇÃO | Banjo grava via XGI | adaptador do gerenciador (`ACHIEVEMENTS_PLAN.md`) |
| Gamerscore | VIÁVEL_COM_ADAPTAÇÃO | — | soma do XDBF |
| Amigos | VIÁVEL (no Guide) | genérico; o Banjo não enumera amigos pelo XLiveBase (NOT_VERIFIED) | servidor |
| Solicitações de amizade | VIÁVEL (no Guide) | genérico | `/api/friends/*` |
| Mensagens | VIÁVEL (no Guide) | genérico | `/api/messages*` |
| Notificações | VIÁVEL (no Guide) | genérico | `/api/notifications/*` |
| Presença online | VIÁVEL | genérico ("jogando Banjo-Tooie") | `ReportTitle` a cada 5 s (`guide_games.cpp:292-302`) |
| Leaderboards | DEPENDE_DO_JOGO | **Banjo tem código de classificações**: lê por amigos/perto de mim/posição e grava 23 placas com o XUID (`FUN_002e0980`, `FUN_002e78c8`; `ev_8f076a23…`, `ev_48226cee…`) | o port removeu a entrada CLASSIFICAÇÕES da pausa (self-test M00 "CLASSIFICAÇÕES ausente"); não se sabe se é o jogo que a esconde sem LIVE ou a camada de PC (NOT_VERIFIED). Requer: definir se as pontuações do port a 60 FPS valem (justiça), bloqueio pelo `leaderboard_block`, leitura síncrona (§2) |
| Convites | NÃO_APLICÁVEL | Banjo-Tooie XBLA não tem multiplayer online conhecido | — |
| Sessões online | NÃO_APLICÁVEL / NOT_VERIFIED | o jogo usa XGI só para estatísticas (mensagens `0x000B0021`/`0x000B0025`); criação de sessão não localizada | o Guide responde `0x000B0010`–`0x000B001E` se o jogo pedir |
| System Link | NÃO_APLICÁVEL | o jogo não chama `NetDll_*`/`XNet*` (`SDK_COMPATIBILITY.md` §4) | — |
| Temas | VIÁVEL | genérico | `src/guide_themes.cpp`, `/api/themes` |
| Multiplayer online | NÃO_APLICÁVEL nesta integração | o multiplayer do Banjo-Tooie é local (tela dividida); transformá-lo em online exigiria trabalho de jogo que o RexLiveless não faz | só possibilidade técnica futura, fora do escopo |

## 4. Regras para a integração

1. Padrão do produto: **RexLiveless desligado**. Ligar exige ação do jogador (launcher ou menu de PC).
2. Ligado sem conta = comportamento original. Sem tela de login automática (`sign_in_at_startup = false`).
3. Nenhuma chamada de rede na thread do jogo: a leitura de estatísticas precisa virar assíncrona com
   overlapped (adaptação no RexLiveless) **ou** ficar desligada (`leaderboard_block`) até isso existir.
4. Classificações começam bloqueadas (`leaderboard_block` devolve motivo "60 FPS/port"), porque a física a
   60 FPS não é idêntica (pulo +3,6%, `docs/PLANO.md`) e as pontuações não seriam comparáveis às de outros.
5. Falha de rede nunca muda estado local (saves, conquistas, opções).
6. Interruptor de emergência por argumento de linha de comando, para o launcher e para os testes.

## 5. Testes negativos (detalhe em `TEST_PLAN.md`)

Rede cortada (adaptador desligado / firewall local para o exe de teste), servidor falso local em
`127.0.0.1` com respostas atrasadas (6 s), JSON inválido, HTTP 500, certificado inválido (servidor local
com certificado autoassinado), token expirado. Critério: o jogo não congela mais de 100 ms por quadro,
nenhum save ou `conquistas.txt` muda, o processo sai com código 0.
