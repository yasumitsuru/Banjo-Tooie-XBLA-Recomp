# Conquistas e Gamerscore — Missão 00B

Data: 2026-11-28. Caminhos relativos à raiz `app/`. Só análise; nada foi alterado. (Frente do subagente 03,
interrompido por limite de uso da API; concluída pelo orquestrador.)

## 1. Sistema atual do port (fonte da verdade)

| Peça | Comportamento (FATO) | Onde |
|---|---|---|
| Origem do desbloqueio | o jogo chama `XGIUserWriteAchievements`; chega ao app XGI do runtime como mensagem `0x000B0008`; o runtime chama um **único** ponteiro de função global para cada (usuário, id) | `rexglue-sdk/src/kernel/xam/apps/xgi_app.cpp:25-28,63-77` (commit `1bf6e6d`) |
| Quem recebe | `pc::achievements::Install()` registra `OnWritten` com `SetAchievementWrittenCallback` | `banjotooie-recomp/src/pc/pc_achievements.cpp:107-121`; chamado em `src/banjotooie_app.cpp:489` |
| Registro | `<dados do usuário>/conquistas.txt`, uma linha por conquista: `id<TAB>AAAA-MM-DD HH:MM` (hora **local**, sem fuso); gravação atômica por `.tmp` + `rename`; só a primeira vez conta | `pc_achievements.cpp:28-77` |
| Catálogo | lido do XDBF do `default.xex` (`title_xdbf()`): ids, gamerscore; nomes do idioma pedido | `pc_achievements.cpp:123-150` |
| PT-BR | o XDBF tem o idioma 9 com texto em inglês; o port usa uma tabela própria `kPtBr` com nomes e descrições curtos (12 entradas visíveis no trecho final; ex. 59–63) | `pc_achievements.cpp:81-105` |
| Onde aparece | lista CONQUISTAS do menu do jogo (gancho `0x822DD628`) e menu de PC; testes em `pc_automation.cpp:3986-4064` | `pc_menu.cpp:1782-1787` |
| Notificação na hora | **nenhuma** (só uma linha no registro de sessão, `pc::log::Event`) | `pc_achievements.cpp:66-77` |
| Por conta | não existe: um arquivo por pasta de dados (perfil offline único) | — |

## 2. Sistema do RexLiveless `ded903c`

| Peça | Comportamento (FATO) | Onde (clone) |
|---|---|---|
| Fonte dos dados | o **gerenciador de conquistas do SDK upstream** (`kernel->achievements()`: `ListAchievements`, `IsUnlocked`, `GetUnlockTime`, `RegisterUnlockCallback`, `UnregisterCallback`) — **ausente no SDK local** | `src/guide_games.cpp:40-41,194,260-330`; `src/guide.cpp:99` |
| Pop-up | ao receber um `AchievementEvent`, mostra toast "Achievement unlocked" + "<G>G - <nome>" com o ícone | `guide_games.cpp:270-290` |
| Envio ao servidor | a cada 5 s (`ReportTitle`), com a conta conectada, reporta título, totais e **todas** as conquistas desbloqueadas com a hora de desbloqueio (`ReportAchievements(title_id, unlocked)`), além de enviar ícones | `guide_games.cpp:292-330`; `src/server_backend.cpp:254` (`/api/achievements`) |
| Sincronização retroativa | **existe na prática**: o que o gerenciador local disser que está desbloqueado (com a data) é enviado, inclusive o que foi obtido antes da conta | mesmo trecho; aceitação de datas antigas pelo servidor: **NOT_VERIFIED** |
| Ícones | `rex::ui::AchievementIconCache` (upstream `a7351450`), ausente no SDK local | `guide_games.cpp:338-346` |
| Jogadores | "as conquistas são do jogador 1 (o perfil do runtime)" | `guide_games.cpp:300-302` |
| Interceptação de XGI | o `XMsgStartIORequest` do Guide trata sessões e estatísticas (`0x000B0011`–`0x000B0025`) e **repassa** o resto ao runtime, inclusive `0x000B0008` (conquistas) | `src/live_sessions.cpp:560-638` |

## 3. Conflitos

| Conflito | Situação | Consequência |
|---|---|---|
| Callback único do SDK | `SetAchievementWrittenCallback` guarda um ponteiro; um segundo registro apagaria o do port | se o Guide (ou um adaptador ingênuo) registrar o próprio, `conquistas.txt` para de ser gravado |
| API ausente | o Guide espera `kernel->achievements()` | não compila sem adaptador |
| Duas fontes da verdade | upstream guarda desbloqueios no gerenciador do SDK; o port, em `conquistas.txt` | divergência se ambos gravarem |
| Hooks | o Guide não intercepta `0x000B0008` | sem conflito de hook |
| Notificação duplicada | o port não mostra nada hoje; o Guide mostraria o único toast | sem duplicação; mas o toast está em inglês e com o nome do XDBF (inglês) |
| Separação entre contas | o port não separa; o Guide envia o que o perfil 1 tem para a conta ativa | trocar de conta envia o mesmo progresso local para a outra conta (aceitável para 1 jogador; documentar) |
| Falha de autenticação/rede | o envio roda na thread de trabalho HTTP; falha → tentativa no próximo ciclo | sem perda local (o arquivo do port não depende do servidor) |

## 4. Arquitetura proposta

```
jogo ──XGIUserWriteAchievements──▶ runtime (xgi_app 0x000B0008)
                                         │ ponteiro único
                                         ▼
                         pc::achievements (dono; grava conquistas.txt)
                                         │ evento interno (lista de ouvintes do port)
                                         ▼
          adaptador "AchievementManager" (camada de compatibilidade do port)
           ├─ ListAchievements(): catálogo XDBF + nomes PT-BR/EN conforme o idioma do port
           ├─ IsUnlocked/GetUnlockTime(): lidos de conquistas.txt (hora local → FILETIME)
           └─ RegisterUnlockCallback/UnregisterCallback: lista de ouvintes
                                         │
                                         ▼
                         RexLiveless (toast + ReportAchievements)
```

Regras:

1. O port continua **único dono** do ponteiro do SDK; nada no Guide chama `SetAchievementWrittenCallback`.
2. `conquistas.txt` é a fonte da verdade; o servidor é um espelho. Nada que venha do servidor desbloqueia
   localmente.
3. O adaptador expõe a interface que o `ded903c` usa (nomes do upstream) a partir dos dados do port, para
   alterar o mínimo do RexLiveless (estratégia B/D em `INTEGRATION_STRATEGY.md`).
4. Nomes no toast e no Guide vêm de `pc::achievements::List()` (já em PT-BR); textos fixos do toast entram
   na tabela de localização (`UI_INPUT_LOCALIZATION.md`).
5. Envio retroativo: permitido só depois de um aviso ao jogador na primeira conexão ("enviar N conquistas
   já obtidas?"), porque as datas são locais e sem fuso.
6. Ícones: cache próprio lendo as imagens do XDBF (`XdbfSection::kImage` existe no SDK local) ou backport
   isolado do `AchievementIconCache`.
7. Gamerscore: soma dos `gamerscore` do XDBF; o total do jogo e o do jogador são calculados localmente.

## 5. Testes (detalhe em `TEST_PLAN.md`)

- Desbloqueio simulado (`pc::achievements::SimulateUnlock`, já usado pelos testes) com e sem RexLiveless:
  `conquistas.txt` igual nos dois casos.
- Com `REXLIVELESS_MOCK=1` e servidor falso local: toast aparece uma vez; o relatório enviado contém o id e
  a data; nenhum id inventado.
- Sem rede: desbloqueio registrado localmente; envio pendente sem travar o jogo.
- Troca de conta: o arquivo local não muda.

## 6. NOT_VERIFIED

- Se o servidor aceita desbloqueios com data passada e como trata duplicatas.
- Quantidade total de conquistas no XDBF do Banjo e se todas têm imagem.
- Comportamento do toast do Guide durante cenas e no menu de pausa.
