# Perfis, XUID e saves — Missão 00B

Data: 2026-11-28. Caminhos relativos à raiz `app/`. Endereços `0x82…` são do jogo (código gerado
`banjotooie-recomp/generated/default/`, função `sub_8XXXXXXX`); no Ghidra (Craft Anything, alvo
`_audit/out/xex_image.bin`) o endereço é o real − `0x82000000`. Evidências `ev_…` são do registro do Craft
Anything. O subagente 03 começou esta frente (varredura de imports em `_audit/out/m00b/agente-03/`) e parou
por limite de uso da API depois de apontar o risco de exclusão do save; o orquestrador confirmou e
concluiu. Nenhum save pessoal foi lido ou alterado; só a pasta de teste isolada `_audit/missao00/selftest_user/`
foi listada.

## 1. Resumo

- **Identidade atual:** o runtime tem um único perfil offline, XUID fixo `0xB13EBABEBABEBABE`
  (`rexglue-sdk/src/system/xam/user_profile.cpp:28`). Não há conta, login nem troca de perfil.
- **O XUID faz parte do caminho do save:** `<dados do usuário>/B13EBABEBABEBABE/58410955/00000001/BanjoSave.bin/savegame.dat`
  (`rexglue-sdk/src/system/xam/content_manager.cpp:88-113`; árvore real em `_audit/missao00/selftest_user/`).
  Os backups da camada de PC ficam fora dela, em `<dados>/backups/save-<data>-<hash>.dat`.
- **O RexLiveless não muda o XUID do runtime.** Ele muda o que o **jogo** vê: com uma conta RexLiveless
  ativa, o jogador 1 aparece como "logado no LIVE", com gamertag e XUID **online** do servidor, mas
  pedidos só do XUID offline continuam com o do runtime (`src/xam_live.cpp:150-161`). O conteúdo continua
  sendo resolvido pelo runtime com o XUID do perfil dele → **os saves não mudam de pasta**.
- **Risco crítico confirmado no código do jogo:** se o runtime (ou uma substituição) disser que o perfil
  **não** é o dono de um save, o jogo mostra a mensagem `0xA3` e, conforme a escolha, **apaga o save**
  com `XamContentDelete` ou desliga o salvamento (§3). O SDK local e o RexLiveless `ded903c` hoje
  preservam "é o dono"; qualquer adaptação que mexa nisso é bloqueante.
- **Sem internet / sem conta:** todas as substituições do RexLiveless caem no original do runtime quando
  ninguém está logado (`UserSnapshot(...).signed_in == false` → `CallOriginal`), ou seja, o jogo se
  comporta como hoje (INFERÊNCIA forte pelo código; teste real pendente).

## 2. Imports de identidade, perfil e save

Fonte: `_audit/out/m00b/agente-01/game_imp_used.txt` (181 imports usados), `rl_imp_defs.txt` (46 do
RexLiveless) e as funções do jogo que embrulham cada import (wrappers do XDK em `0x825B2…`).

| Import | Usado pelo Banjo? | Implementação atual (SDK local) | Interceptado pelo RexLiveless? | Risco |
|---|---|---|---|---|
| `XamUserGetSigninState` | Sim (wrapper `0x825B24A0`; ≥ 8 chamadores, ex. `sub_822E5E30`) | perfil local "logado" | Sim, `src/xam_live.cpp:186-190`: com conta, devolve o estado LIVE | médio: o jogo passa a ver "logado no LIVE" e pode habilitar caminhos online (classificações) |
| `XamUserGetSigninInfo` | Sim | perfil local | Sim, `xam_live.cpp:197-218`: chama o original e põe XUID online (exceto se só o offline foi pedido), bit "LIVE enabled" e gamertag | médio |
| `XamUserGetXUID` | Sim (wrapper `0x825B26E8` com máscara 7; chamadores: classificações `sub_822E0978`, gravação de estatísticas `sub_822E78C8`) | `0xB13EBABEBABEBABE` | Sim, `xam_live.cpp:150-161`: máscara com o bit online → XUID online | médio: estatísticas passam a usar o XUID online (ver `OFFLINE_ONLINE_PLAN.md`) |
| `XamUserGetName` | Sim | gamertag do perfil local | Sim, `xam_live.cpp:220-231`: gamertag da conta | baixo (texto exibido; ver limites de 15 caracteres + glifos) |
| `XamContentGetCreator` | Sim (wrapper `0x825B2C08`, chamado por `sub_822E9470`, abertura do save) | sempre `is_creator`=1 e XUID do perfil para save existente (`rexglue-sdk/src/kernel/xam/xam_content.cpp:293-320`) | Sim, `xam_live.cpp:263-275`: chama o original e só troca o XUID do criador **se** `is_creator` = 1 | **crítico** se `is_creator` mudar (§3) |
| `XamContentCreateEnumerator`, `XamEnumerate`, `XamContentDelete`, `XamContentCreate*` | Sim (wrappers `0x825B2C18`, `0x825B2A68`, `0x825B2BF0`) | runtime | Não | — |
| `XamUserCheckPrivilege` | **Não** chamado pelo jogo | — | Sim (inerte no Banjo) | nenhum |
| `XamUserAreUsersFriends` | Não | — | Sim (inerte) | nenhum |
| `XamShowSigninUI` | Sim | stub do runtime | Sim, abre a tela de login do Guide (PR4) | médio: o jogo pode pedir login e abrir o Guide sozinho |
| `XamShowGamerCardUIForXUID` | Sim | stub | Sim, abre o cartão no Guide | baixo |
| `XamUserCreateStatsEnumerator` | Sim (`0x825B25E8`, `0x825B2588`) | runtime | Sim, `src/live_stats.cpp:585`: com conta, responde pelo servidor | médio |
| `XMsgInProcessCall`, `XMsgStartIORequest` | Sim (`0x825B24A8` = leitura de estatísticas) | runtime (XLiveBase/XGI) | Sim (`xam_live.cpp:403`, `live_sessions.cpp:637`) | médio |
| `XamInputGetState` | Sim | runtime | Sim, só observa (`src/input.cpp:369-386`) | baixo |
| `XGIUserWriteAchievements` (via XMsg/XGI) | Sim (conquistas) | `xgi_app.cpp` + aviso ao port | Não diretamente (o RexLiveless lê o gerenciador de conquistas do SDK) | ver `ACHIEVEMENTS_PLAN.md` |
| `NetDll_*`, `XNet*` (31) | **Não** | — | Sim (inertes) | nenhum para o Banjo |

## 3. Como o jogo decide se pode usar um save (descompilado)

| Função | O que faz | Evidência |
|---|---|---|
| `sub_822E9470` (Ghidra `0x2E9478`, corpo depois do prólogo) | enumera o conteúdo do usuário (`XamContentCreateEnumerator` + `XamEnumerate`), chama `XamContentGetCreator(usuário, dados, &is_creator, &xuid, 0)` e **só abre o save** (`0x825B2CA8`, raiz `0x82005DB4`) se `is_creator != 0`; senão chama `sub_822E8C20` | `ev_5b53b3090862cb552889441f593e134db529cbbccaeb89d45166de1409690eaf` |
| `sub_822E8C20` | mostra a mensagem `0xA3` e espera a resposta; resposta 2 → `XamContentDelete` (wrapper `0x825B2BF0`) do save; resposta 3 → marca "não salvar" (`+0x35 = 1`) | `ev_5953aad20d59536cf8bb7503258a59d8e9a83a5ab8f272f0e12660c7b9d8a295` |

Conclusão: o jogo usa apenas o **sinal** `is_creator`, não compara XUIDs. O XUID devolvido não é usado
depois nessa função. Enquanto `is_creator` vier do runtime (sempre 1 para save existente), trocar o XUID
online é seguro para a abertura do save. Os riscos reais são:

1. **`CallOriginal` sem achar a função** (nome de export mudado num SDK futuro): `is_creator` não é
   escrito, fica com o que havia na pilha do jogo → pode ser 0 → o jogo oferece apagar o save. Mitigação
   obrigatória: verificação na inicialização (todos os 46 originais resolvidos; senão o RexLiveless não
   instala).
2. **Uma revisão futura do RexLiveless** que passe a calcular `is_creator` pelo XUID online. Mitigação:
   teste de regressão de saves com conta ativa em toda atualização.
3. **`XamUserGetSigninInfo` com XUID online** usado pelo jogo para montar dados de conteúdo: o runtime
   resolve o caminho pelo `xuid` do `XCONTENT_AGGREGATE_DATA` quando ele vem preenchido
   (`content_manager.cpp:104`). Não há indício de que o Banjo faça isso, mas é **NOT_VERIFIED**; um teste
   com cópia de save e conta ativa resolve.

## 4. Sign-in durante a partida

O RexLiveless transmite `XN_SYS_SIGNINCHANGED` (`0x0000000A`) com a máscara de usuários logados quando o
login muda (`src/xam_live.cpp:70-80`, chamado de `src/guide.cpp:151`). Títulos costumam reler o perfil e,
alguns, voltar à tela inicial ou descartar progresso não salvo. **NOT_VERIFIED** como o Banjo reage
(não foi localizada a leitura de notificações no código do jogo nesta missão). Plano: na integração,
**não** transmitir troca de sign-in com o jogo em andamento por padrão — o login no Guide fica para a tela
de título, ou a notificação é adiada até o jogo voltar ao menu; testar as duas situações em cópia isolada.

## 5. Plano de preservação (para as Missões 07 e 08 do novo plano)

| Requisito | Como preservar |
|---|---|
| Saves existentes | O caminho continua `<dados>/B13EBABEBABEBABE/…`: o RexLiveless não pode mudar o XUID do **runtime** nem o `user_profile`; nada de migração de pasta. |
| Backups e restauração | Continuam da camada de PC (`<dados>/backups`, `savegame.dat.port-prev`), independentes de conta. Antes de cada teste com conta, snapshot SHA-256 da pasta de teste. |
| Identidade local | O XUID offline segue sendo a identidade do save. A conta RexLiveless é um "rótulo online" sobreposto, guardado em `data_dir` próprio, nunca dentro da pasta do save. |
| Progresso da campanha | INFERÊNCIA: o formato descrito em `MECHANICS.md` §19 (linha 842 em diante; checksums 0, 4 blocos alternados) não menciona XUID; não foi conferido byte a byte. Teste: mesma cópia de save com e sem conta → mesmo SHA-256 depois de carregar e salvar a mesma cena (com exceção do contador de blocos alternados). |
| PT-BR e versão global | A pasta de dados é por instalação/versão (launcher e `--user_data_root`); a conta é a mesma para as duas; nada muda nos dados do jogo. |
| Funcionamento offline | Sem conta, todas as substituições chamam o original (§1). Com conta e sem rede, o estado vem do último `Snapshot()` (cache em memória) e as requisições falham em segundo plano (`OFFLINE_ONLINE_PLAN.md`). |
| Troca de perfis | Um só perfil local; a troca de conta no Guide não muda a pasta do save. Jogadores 2–4 (o Banjo é de um jogador) ficam desligados na integração. |
| Desconexão | Nenhum dado de save depende do servidor. |
| Corrupção / migrações irreversíveis | Proibido migrar, renomear ou converter saves. Toda escrita continua pelo VFS com journal (`c37e63a`). |

## 6. Testes necessários (cópias isoladas)

Ver `TEST_PLAN.md` (linhas XUID, saves, troca de perfil, logout, offline). Corpus: saves gerados pelo
próprio projeto (`tools/test_saves.py --corpus _audit/out/m04/B/corpus-reais`) copiados para uma pasta
nova por cenário; nunca a pasta pessoal `Documentos\My Games\Banjo-Tooie XBLA`.

## 7. NOT_VERIFIED

- Reação do jogo a `XN_SYS_SIGNINCHANGED` com partida em andamento.
- Uso do XUID de `XamUserGetSigninInfo` em dados de conteúdo.
- Comportamento real de todas as substituições em execução (nada foi executado nesta missão).
