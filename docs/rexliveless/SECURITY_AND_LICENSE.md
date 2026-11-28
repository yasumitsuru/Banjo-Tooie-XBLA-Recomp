# Missão 00B — Segurança e Licenciamento (RexLiveless)

Status: **CONCLUÍDO**. Seções 1–4 pelo subagente 05 (2026-11-27); 5–7 pelo orquestrador (2026-11-28).

> **Aviso.** Este documento é análise técnica de engenharia. **Não é aconselhamento jurídico.**
> Toda conclusão sobre licença abaixo precisa ser **confirmada com os titulares** (autores do
> RexLiveless, Xenia Canary, Microsoft/Rare, u/EKAJ13, Kenney etc.). Convenções: **FATO** = verificado
> em arquivo/commit citado; **INFERÊNCIA** = dedução minha; **NOT_VERIFIED** = não verificado.
> Nenhum arquivo do clone foi executado; o servidor `rexliveless.xyz` não foi acessado.

Fonte examinada: clone isolado `_audit/out/m00b/upstream/RexLiveless` (origem
`https://github.com/SolarCookies/RexLiveless`), `main` = `ded903c` (2026-11-09), 29 commits
alcançáveis por `git rev-list --all`, refs `origin/pr/1..9` e `origin/0.10.1` (mesmo commit `ded903c`).
Autores nos commits (só nomes de exibição, sem e-mails): SolarCookies (17), MadLadMikael (6),
Marco Andronaco (5), MaxDeadBear (1).

---

## 1. Licenciamento do código do RexLiveless

### 1.1 Resultado da varredura (FATO)

| Verificação | Comando (somente leitura) | Resultado |
|---|---|---|
| Arquivo LICENSE/LICENCE/COPYING/NOTICE/UNLICENSE **na raiz**, em cada um dos 29 commits | `for c in $(git rev-list --all); do git ls-tree --name-only $c \| grep -iE '^(LICENSE\|LICENCE\|COPYING\|NOTICE\|UNLICENSE)'; done` | **0 ocorrências em 29/29 commits** |
| Menção a licença/copyright/MIT/GPL/BSD/Apache no `README.md` em cada commit | `git show $c:README.md \| grep -ciE 'licen[sc]e\|GPL\|BSD\|Apache\|copyright\|MIT License'` | **0 em 29/29 commits** |
| Qualquer caminho com nome de licença que já tenha existido | `git log --all --name-only --format= \| sort -u \| grep -iE 'licen[sc]e\|copying\|notice\|copyright\|authors'` | só `assets/fonts/OFL.txt` e `assets/keys/LICENSE.txt` (ambos de **assets**, não do código); ambos adicionados em `ac03dc0` "Clean Slate" |
| `SPDX-License-Identifier` nos fontes próprios (`src/`, `include/`, `CMakeLists.txt`) em todas as revisões | `git grep -l SPDX-License $(git rev-list --all) -- src include CMakeLists.txt README.md` | **nenhum** (o único SPDX é de `third_party/nlohmann/json.hpp`) |
| `CMakeLists.txt` (HEAD) | leitura | sem cabeçalho de licença (`CMakeLists.txt:1-9`) |
| PRs 1–9 (`origin/pr/1..9`) | `git ls-tree` de cada ref | nenhuma raiz com LICENSE; nenhum PR adiciona licença |
| Repositório do RexGlass (companheiro, `_audit/out/m00b/agente-04/upstream/RexGlass-*`) | `git ls-tree HEAD` | também **sem LICENSE** na raiz (clones rasos, 1 commit cada) |

**Conclusão (FATO):** o código do RexLiveless **não declara nenhuma licença** em nenhuma revisão nem PR
verificados. O README não diz nada sobre licença de uso; apenas instrui a usar o repositório como
submódulo (`README.md`, seção "1. Add the sources": `git submodule add https://github.com/masterspike52/RexLiveless.git thirdparty/rexglue_guide`;
note que a URL do exemplo é de um *fork* de um colaborador, não do repositório `SolarCookies/RexLiveless`).

### 1.2 Cabeçalhos que indicam código derivado do Xenia Canary (FATO)

Dois arquivos trazem cabeçalho de terceiros, apontando para uma licença que **não está** no repositório:

- `src/account_info.h:1-11`: "Xenia : Xbox 360 Emulator Research Project … Copyright 2025 Xenia Canary.
  All rights reserved. Released under the BSD license - see LICENSE in the root for more details."
  e "ported from xenia-canary netplay (src/xenia/kernel/xam/xam.h). @modified 2026 - Adapted for ReXGlue runtime".
- `src/xlivebase_app.h:1-12`: "Copyright 2026 Xenia Canary … BSD license … @modified Tom Clay, 2026 - Adapted for
  ReXGlue runtime; Message coverage ported from xenia-canary netplay (xlivebase_app.h/.cc)".
- Ambos entraram em `ac03dc0` ("Clean Slate", 2026-10-29). O "LICENSE in the root" citado nesses cabeçalhos
  **é o do Xenia**, e **não existe** no RexLiveless.
- Há outras referências a "netplay" em comentários do mesmo arquivo (`src/xlivebase_app.h:24,37,62,105`).

**INFERÊNCIA:** a lógica de XAM/XLive/netplay do RexLiveless (`xam_live.cpp`, `net.cpp`, `live_*.cpp`,
`xlivebase_app.h`) provavelmente deriva, total ou parcialmente, de código BSD-3-Clause do Xenia Canary
(netplay). Mesmo assim, o RexLiveless como um todo não cumpre a exigência de BSD-3 de "reter o aviso de
copyright, a lista de condições e o aviso de isenção" (nenhum texto de licença acompanha). **NOT_VERIFIED:**
quais outras linhas além dos dois cabeçalhos são derivadas; qual a licença exata do fork "Xenia Canary netplay"
no ponto copiado.

### 1.3 O que a ausência de licença significa (análise técnica, não jurídica)

Em geral, código publicado **sem licença** mantém **todos os direitos reservados** aos autores por padrão
(a plataforma de hospedagem dá apenas o direito de ver e de "fork" dentro da própria plataforma, conforme os
termos dela — **NOT_VERIFIED** na versão atual dos termos do GitHub). Consequências práticas para este projeto:

| Ato | Sem licença | Consequência para o port |
|---|---|---|
| Ler e estudar o código (auditoria) | tolerado em repositório público | Missão 00B é só leitura: ok |
| Compilar para **uso estritamente local e privado** | zona cinzenta; não há concessão expressa | risco baixo mas sem base explícita; pedir permissão por escrito |
| Modificar (adaptar ao nosso SDK 0.8.0+16 / portar para 0.11) | exige permissão (obra derivada) | **BLOQUEIO de autorização** para qualquer patch local mantido |
| Incorporar ao binário do port (rexglue_guide_attach) | exige permissão | idem |
| Redistribuir fontes ou binários (ZIP portátil, GitHub público) | exige permissão | **bloqueia release público** |
| Submeter PRs ao upstream | contribuição vira obra derivada do autor | ok se o autor aceitar; sem política de contribuição escrita (**NOT_VERIFIED**) |

Não há como inferir licença implícita a partir de PRs aceitos/mesclados de terceiros (MadLadMikael, Marco
Andronaco, MaxDeadBear): o histórico não registra "contributor agreement" nem DCO (0 linhas `Signed-off-by` em todas as mensagens de commit:
`git log --all --format=%B | grep -ci signed-off-by` = 0).

---

## 2. Licenças por asset e por dependência (RexLiveless)

| Item | Onde (HEAD `ded903c`) | Licença/direitos declarados (FATO) | Observação / risco |
|---|---|---|---|
| Fonte **Selawik** (light/regular/semibold) | `assets/fonts/selawik_*.ttf`, `assets/fonts/OFL.txt` (adicionado em `ac03dc0`) | OFL.txt:1: "Copyright 2015, Microsoft Corporation … Reserved Font Name Selawik … SIL Open Font License 1.1". `tools/prepare_assets.py:1-10` copia TTFs "with their license" | OFL 1.1 permite empacotar/redistribuir **sem modificar** junto com o texto da licença, sem vender a fonte isoladamente. Nome reservado "Selawik": modificações não podem usar o nome. **O OFL.txt precisa acompanhar o binário/ZIP** (exigência de aviso). Baixo risco. Origem do `.ttf` é "Selawik release" externa (`prepare_assets.py` arg 2): integridade não verificada contra o original (**NOT_VERIFIED**) |
| **Ícones de teclas/botões** | `assets/keys/*.png` (53 PNGs: keyboard_*, mouse, playstation*, steamdeck*, switch*, xbox*) + `assets/keys/LICENSE.txt` | LICENSE.txt: "Input Prompts (1.5A) — Kenney (www.kenney.nl) — 11-07-2026 — Creative Commons Zero (CC0)… personal, educational, and commercial purposes; credit not required" (`src/key_icons.cpp:2`: "(CC0, assets/keys/LICENSE.txt), 128 px") | **CC0 do conjunto "Input Prompts" da Kenney: livre.** Ressalva (INFERÊNCIA): são desenhos *de botões* de consoles; CC0 cobre o direito autoral da arte da Kenney, **não** neutraliza marcas dos fabricantes (PlayStation, Nintendo Switch, Steam Deck, Xbox). Uso identificativo de botões é comum, mas **NOT_VERIFIED** juridicamente. A origem do pacote "Input Prompts 1.5A" não foi conferida contra o site da Kenney (**NOT_VERIFIED**) |
| **Gamerpics 0–8** (padrão) | `assets/gamerpics/0..8.png` (256 px) + `assets/gamerpics/README.md` | README.md:1: "Credit for 0-8 go to u/EKAJ13 on reddit … *recreating some of the old Xbox 360* [gamerpics]". README raiz (final): "recreations of the 360's by u/EKAJ13". **Sem licença do autor da recriação.** | Dois níveis de direito: (a) do(a) autor(a) da recriação (u/EKAJ13): **nenhuma licença declarada** — todos os direitos reservados por padrão; (b) dos originais do Xbox 360 (Microsoft e licenciantes de jogos): recriação ≠ licença. Inspeção visual de `0.png` (um personagem de gorro com bolha de chiclete, ícone de estilo semelhante aos gamerpics do 360): INFERÊNCIA de que são recriações de arte da Microsoft/jogos; não comparei com os originais. **Risco ALTO para distribuição pública**; ok só para uso local privado mediante aceitação do risco |
| **`assets/gamerpics/Jlnrtht.jpeg`** (3600x3600, 1 MB) | `assets/gamerpics/Jlnrtht.jpeg` (adicionado em `ac03dc0`) | **Sem crédito**: o README de `gamerpics/` só cobre 0–8. Imagem de pirata (tapa-olho, dente de ouro) | **Não é referenciada** por nenhum `#include`/código (`git grep Jlnrtht` → só o próprio arquivo; `src/assets.cpp:72-96` inclui apenas `0..8.png`). Mas `CMakeLists.txt` (HEAD) faz `file(GLOB_RECURSE asset_files … assets/*)` e **gera `.inc` para todo arquivo de `assets/`** (inclusive este de 1 MB → ~6 MB de texto hexadecimal por build; e README/LICENSE/OFL). Proveniência desconhecida (nome parece id de imgur): **NOT_VERIFIED**. Recomendação: excluir ou substituir antes de qualquer cópia nossa |
| **Ícones de plataforma** | `assets/icons/playstation.png`, `switch.png`, `apple.png`, `android.png`, `linux.png` | Sem licença/crédito declarados | Logos/marcas (Sony, Nintendo, Apple, Google, Linux/Tux). Embutidos em `src/assets.cpp:56-68` (`kIconApple/Linux/Android/Switch/PlayStation`) e desenhados como "selo de plataforma" ao lado de cada perfil (`src/guide_draw_list.cpp:401-403`, `profile.platforms`, `src/backend.h:28`). O ícone do Windows não aparece na lista (INFERÊNCIA: Windows não tem selo). Marcas registradas de terceiros sem licença. Risco médio em distribuição pública; irrelevante para uso local |
| **Ícones de blades `*_n.png`** (account, apps, friends, key_*, music, pin, preferences, privacy, system, turnoff) | `assets/icons/*_n.png` | Sem licença/crédito. `README.md` (HEAD): "The 360's look and sounds … assets/layouts/sounds are recreations and not rips" | Estilo "360 blades". Alegação dos autores (`src/guide_draw.cpp:330` `DrawDisclaimer`): "RexLiveless is not affiliated with Microsoft … All assets/layouts/sounds are recreations and not rips of original content." **Recriação de aparência/layout de produto da Microsoft**: risco de *trade dress*/direito autoral — **NOT_VERIFIED**; não consigo comprovar que não sejam rips |
| **Layout/aparência "Xbox 360 Guide"**, "Xbox LIVE", "gamerpic", "gamertag", "Ring of Light" | UI inteira (`src/guide_*.cpp`) | n/a | Marcas e aparência da Microsoft. O disclaimer de não afiliação **não é licença** |
| **Sons** | "No sounds ship with the Guide" (README) | n/a | Bom: sem áudio da Microsoft. O usuário poderia colocar WAVs ripados em `assets/sounds/`: **nunca fazer isso no nosso pacote** |
| **nlohmann/json** | `third_party/nlohmann/json.hpp` | `NLOHMANN_JSON_VERSION 3.11.x` (`json.hpp:68-69`); `SPDX-License-Identifier: MIT`, `SPDX-FileCopyrightText: 2013-2023 Niels Lohmann` (`json.hpp:6-7`) | MIT: exige manter o aviso de copyright e a licença em cópias substanciais. **O texto MIT completo não acompanha** (só o SPDX do cabeçalho) — suficiente se o cabeçalho for preservado, mas melhor incluir `LICENSES/MIT` ao empacotar |
| **stb_image.h** v2.29 / **stb_image_write.h** v1.16 | `third_party/stb/` | "public domain" no topo; no rodapé `ALTERNATIVE A - MIT / ALTERNATIVE B - Public Domain (unlicense)` (`stb_image.h:7949,7967`; `stb_image_write.h:1688,1706`) | Dupla licença à escolha: baixo risco |
| **Servidor `rexliveless.xyz`** e **CDN `assets.xboxgamer.pics`** | `src/server_backend.cpp:36-37`, `src/server_backend.cpp:857` | **Sem termos de uso/privacidade** achados no repositório (README não os cita) | Serviço de terceiros, de uma parte só; disponibilidade e termos desconhecidos (**NOT_VERIFIED**: não acessei o site) |
| **Conteúdo do `xboxgamer.pics`** (arquivo de gamerpics do 360 por jogo) | baixado em tempo de execução (`src/guide_game_gamerpics.cpp:1`; `src/backend.h:132,206`) | README: "Gamerpic Database: xboxgamer.pics, an archive of the 360's gamerpics by game" | Arte dos publicadores dos jogos/Microsoft hospedada por terceiro; direitos de uso do **cliente** ao baixar não são licenciados por nós. Como é baixada em tempo de execução, **não** vai no nosso pacote (+ para distribuição), mas cria **dependência externa** e exposição de IP/horário ao CDN (ver §5). **NOT_VERIFIED:** termos do site |

**Créditos obrigatórios ao aderir (se permitido):** o README manda: "The Guide always lists both credits in
Settings > Credits" (u/EKAJ13 e xboxgamer.pics). Qualquer integração deve **preservar esses dois créditos**
e acrescentar Kenney (cortesia, não obrigatório), Microsoft/Selawik (obrigatório via OFL), nlohmann (MIT) e Xenia.

---

## 3. Compatibilidade com as licenças do nosso projeto

| Componente nosso | Licença | Compatibilidade com RexLiveless (sem licença) |
|---|---|---|
| **ReXGlue SDK** (fork `ptbr-port-banjo3`, `rexglue-sdk/LICENSE:1-12`) | BSD-3-Clause: "Copyright (c) 2026, Tom Clay … derived from the Xenia project: Copyright (c) 2022, Ben Vanik and Xenia project contributors" | BSD-3 permite que **código sem licença seja ligado** tecnicamente, mas a licença **BSD do SDK não cobre** o RexLiveless. O binário combinado SDK+RexLiveless teria 2 regimes: BSD-3 (SDK) e "todos os direitos reservados" (RexLiveless). Só é permitido se os autores do RexLiveless concederem licença. O RexLiveless é **projetado para estar no mesmo executável** (README: "The sources have to compile into the executable itself. The Guide defines `__imp__Xam*` and `__imp__NetDll_*`"), logo não dá para isolá-lo como biblioteca dinâmica separada sem redesenhar |
| **Launcher** `launcher/` | GPL-3.0-or-later (`launcher/LICENSE-GPL-3.0.txt`; `launcher/Core.cs:4-6`) | O launcher é processo **separado** do jogo (`.exe` distinto); GPL não contamina o jogo se não houver *linking*. Mas **GPL-3.0 não pode incorporar código sem licença**; nem o contrário: não carregar RexLiveless dentro do launcher. Interação apenas por linha de comando/arquivos é segura (INFERÊNCIA; confirmar com jurídico) |
| **Base `iron-jay/banjo_tooie_xbla_recomp` @ `72c2397`** | **Sem licença declarada** (`CREDITS.md`, tabela "Código e ferramentas de terceiros": "sem licença declarada: uso só pessoal; para distribuir, é preciso pedir permissão ao autor"; `README.md:132-136`; `docs/PUBLICACAO-GITHUB.md:42-44,76`). Não há `LICENSE` em `banjotooie-recomp/` (verificado: nenhum `LICENSE*` em `banjotooie-recomp/`) | **Já é um bloqueio preexistente de distribuição pública** (ver RISK-P04). Somar RexLiveless sem licença **duplica** o bloqueio de redistribuição |
| **Código recompilado** (`banjotooie-recomp/generated/`, derivado de `default.xex`) | Propriedade de Microsoft/Rare (`CREDITS.md:3`); **não é versionado**; `bin\banjotooie.exe` contém código recompilado | O RexLiveless **não altera** esse status. O requisito do projeto (não distribuir arquivos do jogo) continua. **Acrescentar um serviço online que identifica o jogo (title id, XUID) a um servidor de terceiros** não muda direitos sobre o jogo, mas aumenta a exposição pública do uso de um binário derivado; **NOT_VERIFIED** nos termos da Microsoft sobre o XBLA |
| **SDL3, imgui, fmt, spdlog, FFmpeg, etc.** (`rexglue-sdk/thirdparty/`) | licenças próprias | sem conflito novo com o RexLiveless |
| **Selawik (OFL)** | OFL 1.1 | compatível com qualquer um dos nossos regimes, desde que o aviso acompanhe |
| **Kenney (CC0)** | CC0 | compatível |
| **nlohmann (MIT) / stb (MIT ou PD)** | permissivas | compatíveis |

**Resumo de compatibilidade (INFERÊNCIA):** nenhuma incompatibilidade *técnica de licença* entre BSD-3, GPL-3 do launcher
(processo separado), OFL, CC0, MIT e PD. O problema é **um único componente sem licença (RexLiveless) e um segundo
(base do port)**. Sem permissão expressa, a integração só seria viável como **uso local e privado**, aceitando o risco.

---

## 4. Permissões a obter — separadas por finalidade

> Quem: os **autores do histórico** do RexLiveless (SolarCookies, MadLadMikael, Marco Andronaco, MaxDeadBear).
> Cada contribuição mesclada de terceiros (PR #1, #3, #4, #6, #7; PR #2 de MadLadMikael) pode exigir a
> concordância do respectivo autor, a menos que o mantenedor principal tenha cessão/licença. **NOT_VERIFIED:**
> contratos de contribuição. Pedir sempre por escrito e guardar a resposta junto da licença no repositório.

### 4.1 Impedimento técnico (nada a ver com licença)

Ver `docs/rexliveless/SDK_COMPATIBILITY.md` e `UPSTREAM_AUDIT.md` (outros subagentes). Resumo do que afeta a licença:
o RexLiveless inclui `rex/system/achievement_manager.h` e `rex/ui/overlay/achievement_icon_cache.h`, ausentes no nosso SDK
(v0.8.0+16); portar exige **modificar o RexLiveless** (obra derivada) e/ou **o SDK**. Portanto, *até para o trabalho
técnico de adaptação* há necessidade de permissão para derivar (ver 4.3).

### 4.2 Uso **local e privado** (apenas na máquina do dono do jogo)

| Permissão | De quem | Necessária? | Nota |
|---|---|---|---|
| Autorização para compilar e executar localmente o RexLiveless e conectar a `rexliveless.xyz` | SolarCookies (mantenedor) | **Recomendada** (não há licença) | Alternativa: modo **offline** `REXLIVELESS_MOCK=1` (sem servidor, `README.md` "Runtime settings") para testes |
| Termos de uso/privacidade do servidor | operador de `rexliveless.xyz` | **Necessária antes de enviar qualquer dado real** | **NOT_VERIFIED:** não acessei o site; não há política no repositório |
| Aceitação do risco de gamerpics/ícones recriados | decisão do dono | sim, por escrito em `docs/DECISOES.md` | porque é a única ponte ao uso privado sem licença |

### 4.3 Modificação (patches locais para o nosso SDK/port)

| Permissão | De quem | Nota |
|---|---|---|
| Licença para **modificar** o RexLiveless (portar para SDK 0.8.0+16 e/ou 0.11, desligar `rexliveless.xyz`, remover assets duvidosos) | todos os autores com código no HEAD | Sem ela, manter *patches* privados não tem base expressa |
| Permissão para **adicionar a licença** ao repositório (pedido via issue/PR) | SolarCookies | Pedir MIT/BSD-3 explicitamente (compatível com SDK BSD-3). Mencionar os cabeçalhos Xenia |
| Confirmação de que `account_info.h`/`xlivebase_app.h` (e demais derivados do netplay) estão sob BSD-3 do Xenia Canary e inclusão do texto da licença Xenia no repositório | SolarCookies / Xenia Canary maintainers | sem o aviso BSD-3 completo, a redistribuição desses arquivos **já** descumpre os termos BSD-3 que o cabeçalho invoca |

### 4.4 Distribuição **pública** (GitHub público, ZIP portátil, release)

| Permissão/ação | De quem | Bloqueia release? |
|---|---|---|
| Licença expressa de redistribuição de código-fonte e binários do RexLiveless | todos os autores do HEAD | **Sim** |
| Licença/permissão para os **gamerpics 0–8** | u/EKAJ13 e (INFERÊNCIA) Microsoft/Rare | **Sim**; alternativa: **substituir** por arte própria/CC0 |
| `Jlnrtht.jpeg`: proveniência e licença, ou remoção | SolarCookies | **Sim** (se for distribuído) |
| Logos de plataforma (PlayStation/Switch/Apple/Android/Linux) | titulares das marcas | média; alternativa: trocar por ícones neutros |
| Aparência do Guide do Xbox 360 | Microsoft | **NOT_VERIFIED**; risco de marca/trade dress |
| Texto MIT, OFL, CC0, BSD-3 (Xenia + Tom Clay) em `LICENCAS\` do ZIP | nós | obrigação nossa; exigir no gate de release |
| Permissão do autor da **base** `iron-jay/banjo_tooie_xbla_recomp` | iron-jay | **Sim** (preexistente; independe do RexLiveless) |
| Aceite dos termos/privacidade do servidor para usuários finais | operador | **Sim**, se o pacote conectar por padrão |

**Ações nossas independentes de terceiros (podem ser feitas já, no plano de missões):**
1. Abrir uma issue/pergunta respeitosa pedindo a licença (modelo na Missão de licenciamento do novo plano).
2. Manter o RexLiveless **desabilitado por padrão** (ver RISK_ASSESSMENT) enquanto não houver permissão.
3. Registrar em `CREDITS.md` a linha do RexLiveless (sem licença) e dos assets, na mesma tabela de terceiros.

---

> As seções 5 a 7 foram escritas pelo orquestrador: o subagente 05 parou por limite de uso da API depois
> da seção 4.

## 5. Segurança — endpoints, TLS, credenciais, dados

| Tema | Achado (FATO, salvo indicação) | Evidência | Avaliação |
|---|---|---|---|
| Endpoints | ~30 rotas `/api/*` em `https://rexliveless.xyz` (lista em `UPSTREAM_AUDIT.md` §8); relay UDP no mesmo servidor; CDN `xboxgamer.pics` | `server_backend.cpp:36`; `live_*.cpp`; `net.cpp:550-620` | serviço único de terceiros |
| HTTPS no Windows | WinHTTP com `WINHTTP_FLAG_SECURE`, proxy automático, **sem** flags que desligam a validação do certificado; falha de certificado vira erro "certificate isn't valid" | `http.cpp:98-140` | bom: validação pelo repositório do Windows |
| HTTP sem TLS | permitido se `REXLIVELESS_SERVER=http://…`; aí o token vai em texto claro (`RequestPlain`, sockets) | `http.cpp:337-353,431-460` | aceitável só para teste local; o produto não deve aceitar `http://` fora de `127.0.0.1` |
| Redirecionamentos | HTTP puro: até 3 saltos; o token é **removido** quando o host muda; HTTPS: a própria WinHTTP segue | `http.cpp:427-460` | INFERÊNCIA: na WinHTTP, cabeçalhos extras (o `Authorization: Bearer`) podem acompanhar um redirecionamento para outro host — NOT_VERIFIED |
| Autenticação | `POST /api/account/login` com gamertag e **senha** no corpo JSON (HTTPS); resposta traz `token`; requisições seguintes com `Authorization: Bearer <token>` | `server_backend.cpp:123-131,700`; `http.cpp:122-123` | padrão |
| Armazenamento | `account.json` com `server`, `token`, `gamertag`, `xuid`, `gamerpic` em **texto puro**, gravação atômica (`.tmp` + rename); a senha **não** é gravada | `server_backend.cpp:1002-1025` | risco médio: quem copiar a pasta entra na conta (`PORTABLE_LAUNCHER_PLAN.md` §5) |
| Dados enviados | gamertag, senha (login), gamerpic/foto do perfil, título em execução e nome (presença a cada 5 s), totais e **lista de conquistas com hora**, ícones de conquistas do jogo (`UploadAchievementIcons`), estatísticas de classificação com XUID, mensagens, pedidos de amizade, temas; IP (servidor, relay, CDN) | `guide_games.cpp:292-330`; `live_stats.cpp:220-280`; `server_backend.cpp` | **privacidade:** presença e conquistas saem sem pergunta depois do login; ícones extraídos do XDBF do jogo também (conteúdo do jogo enviado a terceiro — atenção a direitos) |
| Timeouts | 8 s padrão (`http.h:33`), 5 s em estatísticas/sessões; leitura de estatísticas é síncrona na thread do jogo | `http.cpp:120`; `live_stats.cpp:177,448-482` | travamentos de até 5 s por chamada (ver `OFFLINE_ONLINE_PLAN.md`) |
| Respostas inválidas | `nlohmann::json` com `j.at(...)`/`get<>()` (lançam exceção) e `j.value(...)` (com padrão) | `server_backend.cpp:700,990` | NOT_VERIFIED se toda chamada a `at()` está dentro de `try`; uma exceção não tratada numa thread derruba o processo |
| Rede P2P | sockets do título, relay e `XNetRandom` só são usados se o título chamar `NetDll_*`/`XNet*`; o Banjo não chama | `SDK_COMPATIBILITY.md` §4 | sem portas abertas pelo Banjo (INFERÊNCIA) |
| Dependência externa | sem termos de uso nem política de privacidade no repositório; disponibilidade desconhecida | README | risco de continuidade |
| Offline | sem conta, nada é enviado; com conta e sem rede, falha em segundo plano (exceto a leitura síncrona) | `OFFLINE_ONLINE_PLAN.md` | aceitável com as regras de lá |

## 6. Modelo de ameaças (resumo)

| Ameaça | Vetor | Impacto | Mitigação proposta |
|---|---|---|---|
| Roubo de sessão | cópia de `account.json` (pasta portátil, exportação do launcher, backup em nuvem) | acesso à conta RexLiveless | DPAPI ou exclusão da exportação; botão "sair"; aviso |
| Servidor malicioso ou trocado | `REXLIVELESS_SERVER` apontando para outro host; DNS | coleta de senha/dados; respostas que exploram o parser | aceitar só `https://` (exceto `127.0.0.1` em teste); validar tamanhos/tipos; capturar exceções de JSON |
| Resposta que trava o jogo | servidor lento numa leitura de estatísticas síncrona | jogo parado até 5 s | tornar assíncrono ou bloquear classificações |
| Exceção não tratada | JSON inesperado numa thread destacada | queda do jogo (perda de progresso não salvo) | `try/catch` em toda thread do Guide; teste com JSON inválido |
| Vazamento de privacidade | presença/conquistas/IP para terceiros | exposição do jogador | consentimento explícito na ativação; integração desligada por padrão |
| Alteração de saves | `is_creator` errado → o jogo oferece apagar o save | perda do save | verificação de originais na inicialização; testes de regressão de saves; backups da camada de PC |
| Conteúdo de terceiros | envio de ícones do XDBF do jogo ao servidor | questão de direitos da Microsoft/Rare | desligar `UploadAchievementIcons` no Banjo |

## 7. NOT_VERIFIED consolidado

- Termos de uso, privacidade e retenção de dados do `rexliveless.xyz` (o site não foi acessado).
- Comportamento da WinHTTP com o cabeçalho `Authorization` em redirecionamento entre hosts.
- Tratamento de exceções de JSON em todas as threads.
- Proveniência de `Jlnrtht.jpeg` e dos ícones `*_n.png`; licença do pacote Kenney conferida no site.
- Situação jurídica de recriações de gamerpics, logos de plataforma e da aparência do Guide do Xbox 360.
- Validade de qualquer conclusão de licença sem confirmação dos titulares (este documento não é parecer jurídico).
