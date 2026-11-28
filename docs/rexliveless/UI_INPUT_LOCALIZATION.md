# Xbox Guide, DirectX 12, controles, PT-BR e RexGlass — Missão 00B

Data: 2026-11-28. Caminhos relativos à raiz `app/`; RexLiveless em `_audit/out/m00b/upstream/RexLiveless`
(`ded903c`); RexGlass em `_audit/out/m00b/agente-04/upstream/RexGlass-master` (`841cfc3`, clonado pelo
subagente 04, que parou por limite de uso da API; documento concluído pelo orquestrador). Só análise.

## 1. Pontos de integração no nosso app

| Item | Estado atual (FATO) | Onde | Integração do Guide |
|---|---|---|---|
| Classe do app | `BanjotooieApp : rex::ReXApp` sobrescreve `OnConfigurePaths`, `OnPostInitLogging`, `OnPreSetup`, `OnCreateDialogs`, `OnPostLoadXexImage`, `OnPreLaunchModule`, `OnPostLaunchModule`, `OnGuestThreadExit`, `OnShutdown` | `banjotooie-recomp/src/banjotooie_app.h:30-47` | acrescentar `OnConfigureFonts` (base + `rexglue_guide::ConfigureFonts`) |
| Diálogos | `OnCreateDialogs` cria os diálogos ImGui do port (overlay de PC Shift+F1 etc.) | `banjotooie_app.h:42` | `rexglue_guide::Install(this, drawer, cfg)` **no fim**, para o Guide desenhar por cima |
| Ordem de desenho | o jogo (convidado) é a imagem de fundo; o menu de PC da página 7 e o F1 são do **próprio jogo** (desenhados pelo convidado), e os diálogos ImGui vêm depois, na apresentação (`D3D12Presenter::PaintAndPresentImpl`) | `rexglue-sdk/src/ui/d3d12/d3d12_presenter.cpp:566+`; `MECHANICS.md` §18 | o Guide fica acima de tudo; o menu START → AJUDA E OPÇÕES → CONFIGURAÇÕES DE PC continua intacto, por baixo |
| Encerramento | `OnShutdown` do port | `banjotooie_app.h:47` | `rexglue_guide::Shutdown()` primeiro (para a thread HTTP e o SDL de gamepads) |
| Bloqueio da entrada do jogo | `InputSystem::SetBlockedCallback([]{ return pc::menu::BlocksGameInput(); })` | `banjotooie-recomp/src/banjotooie_app.cpp:521`; SDK `35bfd0d` | `… BlocksGameInput() \|\| rexglue_guide::IsOpen()` (o `WantsUIInputMode()` que o Guide pede não existe no SDK local) |
| Teclas já usadas | F1 = configurações de PC (`pc_menu.cpp:1205`), F3 = sobreposição de depuração, F4 = configurações do SDK, crase = console (`rexglue-sdk/src/ui/rex_app.cpp:316-331`); Esc/Enter = START (opcional, M00) | — | **F10 está livre** (só aparece no mapa de teclas `keybinds.cpp:33`, `imgui_drawer.cpp:263`) |
| Botão Xbox/Guide | cvar `guide_button` existe (`rexglue-sdk/include/rex/input/flags.h:16`) e é lido pelos drivers XInput/SDL | `src/input/xinput/…`, `src/input/sdl/…` | ligar o cvar só com o RexLiveless ativo. **NOT_VERIFIED:** o Windows (Barra de Jogo) também reage ao botão Xbox; pode abrir os dois |
| Gamepads do Guide | o Guide abre o subsistema de gamepad do SDL3 por conta própria (`src/input.cpp:66,91`) e lê o botão Guide de lá | — | conferir com controle físico que não há conflito com o driver SDL do runtime (vibração, índice do jogador) |
| Teclado como controle | `SetKeyboardPad(player, buttons, lx, ly)` para quando o app mapeia teclas → pad | `include/rexglue_guide/guide.h` | alimentar com o mapeamento de teclado do runtime, senão o teclado só usa os atalhos Q/E/X/Y do Guide |

### 1.1 Pausa e retomada

Ao abrir, o Guide transmite a notificação de interface do sistema (`kNotifySystemUi`,
`src/guide.cpp:236`). Títulos XBLA costumam pausar com ela; **NOT_VERIFIED** se o Banjo pausa. Com a
entrada bloqueada pelo callback, o jogador não age, mas o jogo pode continuar rodando (inimigos,
cronômetros de minijogos). Plano: testar; se o jogo não pausar sozinho, abrir a pausa do próprio jogo
(START virtual) ao abrir o Guide fora de cenas, como o port já faz ao minimizar (`docs/M04-RELATORIO.md`,
"pausa ao minimizar").

### 1.2 Janela, DPI e escala

- O Guide escala tudo a partir de 1080p (`src/ui.cpp`, `Px`); em 4K o fator é 2. O processo já é DPI por
  monitor (M04, monitor 4K a 150%).
- **Armadilha conhecida:** não mexer em janela, tela cheia ou cvars de apresentação dentro de
  `ImGuiDialog::OnDraw` (já derrubou o driver NVIDIA; corrigido no port com `CallInUIThreadDeferred`,
  `28acb0a`). A página **System Settings > Config** do Guide lista e altera cvars dentro do desenho
  (`src/guide_config.cpp`): na integração, `show_setting` deve **esconder** os cvars de vídeo/janela/
  apresentação e os de sessão/teste; `save_settings` deve gravar pelo mecanismo do port (o
  `SaveConfig` do SDK não escapa strings, e caminhos do Windows quebram o arquivo — aviso do próprio
  `guide.h`).
- Tela cheia, janela e sem bordas: o Guide é ImGui sobre a superfície, independente do modo (INFERÊNCIA);
  testar os 3 × 3 (1080p/1440p/4K) como na matriz de vídeo da M04.

### 1.3 Fundo desfocado e desempenho

`Config::game_frame` (textura do último quadro do jogo) faz o Guide desfocar o jogo copiando-o até 121
vezes por quadro (`guide.h`); `blurred_game_frame` recebe um quadro já desfocado pelo renderizador. O SDK
local só oferece `CaptureGuestOutput(RawImage&)` (cópia para a CPU, `include/rex/ui/d3d12/d3d12_presenter.h:88`),
inadequada por quadro. **Plano:** primeira versão **sem** fundo desfocado (o Guide só escurece o jogo);
desfoque só depois, com um passe GPU de baixa resolução no presenter, medido em 4K (Missão 13). Medidas de
CPU/GPU/frametime com o Guide aberto e fechado: `TEST_PLAN.md`.

### 1.4 Relação com o menu de PC e o F1

- O menu do jogo START → AJUDA E OPÇÕES → CONFIGURAÇÕES DE PC e o F1 ficam como estão; o Guide é
  complementar (contas, conquistas online, amigos).
- Opcional (decisão futura): uma linha "RexLiveless" nas CONFIGURAÇÕES DE PC para ligar/desligar e abrir o
  Guide, usando o mesmo mecanismo de páginas (`MECHANICS.md` §18).
- `AddMenu` do Guide permitiria pôr as configurações de PC também numa blade do Guide; **não** recomendado
  agora (duplicaria a fonte da verdade das opções).

## 2. RexGlass (opcional)

| Item | Achado | Evidência |
|---|---|---|
| O que é | "Glass for ImGui in rexglue projects": painéis/janelas de vidro desenhados como geometria ImGui comum, para funcionar em qualquer renderizador | `RexGlass-master/CMakeLists.txt:1-10` |
| Revisão | `SolarCookies/RexGlass` `master` = `0.10.1` = `841cfc3` (2026-11-06, "glASS"); `pr-2-sdk`/PR 1 = `39c9518` (2026-11-10, "updated for use with latest rexglue-sdk") | `git ls-remote` |
| Dependências | só `rex/ui/imgui_drawer.h` e ImGui; define `GImGui=ImGui::GetCurrentContext()` por arquivo porque o runtime exporta funções do ImGui mas não dados | `CMakeLists.txt:14-25`; `grep` dos includes |
| D3D12 | sem código de GPU próprio (INFERÊNCIA pelos fontes: nenhum `D3D12`/`Vulkan`) → compatível com o nosso D3D12 | `src/*.cpp` |
| Ligação com o Guide | `rexglass_attach` marca `REXGLASS_ATTACHED`; o Guide compila `REXGLUE_GUIDE_WITH_GLASS=1` e `GlassPanel` usa `rexglass::AddPanel`; sem RexGlass, `GlassPanel` devolve `false` e o Guide desenha painéis planos | RexLiveless `src/guide_glass.cpp:1-43`, `CMakeLists.txt:10-16,88-89` |
| Transparência/desfoque | "frost" e "refraction" sobre o `backdrop` (o quadro desfocado do jogo, quando houver) | `guide_glass.cpp:22-36` |
| Custo em 4K | geometria ImGui extra; o caro é o fundo desfocado (§1.3). NOT_VERIFIED sem medida |
| Licença | **nenhuma** (sem LICENSE, como o RexLiveless) | `SECURITY_AND_LICENSE.md` §1.1 |
| Risco | baixo técnico; bloqueado por licença como o principal | — |

Decisão: RexGlass fica numa missão própria (12), depois do Guide funcionando sem ele. A ausência não afeta
a integração principal (o Guide já trata `REXGLUE_GUIDE_WITH_GLASS` desligado).

## 3. Tradução PT-BR do RexLiveless

### 3.1 Levantamento

- **Textos fixos em inglês:** ≈ 212 literais distintos começando por maiúscula nos arquivos de interface e
  backend (contagem por `grep` em `guide*.cpp`, `keyboard.cpp`, `ui.cpp`, `server_backend.cpp`,
  `live_*.cpp`, `xam_keyboard.cpp`; é um **piso**: frases montadas, textos em minúscula e formatos não
  entram). Maiores: `guide_themes.cpp` (62), `guide_friends.cpp` (49), `guide_pages.cpp` (46),
  `guide_account.cpp` (35), `guide_preferences.cpp` (20), `guide_games.cpp` (18). Exemplos:
  `"Achievement unlocked"` (`guide_games.cpp:280`), `"Couldn't reach RexLiveless"` (`:243`),
  `"Nothing unlocked or ranked yet"` (`:219`), `"Loading..."` (`:146,182,239`).
- **Textos do servidor:** mensagens de erro e nomes vindos em JSON (`server_backend.cpp`) chegam em inglês;
  precisam de tradução por código de erro, não pelo texto.
- **Datas relativas** ("Unlocked 3 days ago", `TimeAgo`) e plurais: montadas no código; precisam de
  funções de formatação por idioma.
- **Teclado virtual** (`src/keyboard.cpp`, 787 linhas): layout em inglês; acentos: NOT_VERIFIED (não há
  tecla morta/acentuada visível no levantamento); a gamertag do servidor provavelmente aceita só ASCII
  (NOT_VERIFIED).

### 3.2 Glifos

Script `_audit/out/m00b/scripts/cobertura_glifos.py` (leitura do `cmap`), resultado em
`_audit/out/m00b/cobertura_glifos.txt`:

| Fonte | Pontos de código | PT-BR testados (36) | Faltam |
|---|---|---|---|
| `selawik_light.ttf` | 348 | 34 | `U+00AA` (ª), `U+00BA` (º) |
| `selawik_regular.ttf` | 348 | 34 | ª, º |
| `selawik_semibold.ttf` | 348 | 34 | ª, º |

Todas as letras acentuadas do português (á à â ã é ê í ó ô õ ú ü ç e maiúsculas), aspas curvas,
travessões, reticências e € existem. As faixas carregadas no atlas são `0x20–0xFF`, `0x152–0x161`,
`0x178`, `0x2013–0x2026`, `0x20AC` (`src/ui.cpp:52-53`), que cobrem o PT-BR. ª/º sairiam como glifo
ausente: evitar nos textos ("1º" → "1.º" não resolve; usar "primeiro" ou outra fonte de reserva).

### 3.3 Arquitetura de localização proposta

1. Uma tabela única de textos do Guide (`locale/ptbr.json` e `en.json`, ou tabela C++), chave estável por
   texto (`guide.achievements.unlocked`), com o inglês original como reserva quando faltar a chave.
2. Função `T("chave")` e `TF("chave", args…)` (formatos com posição para plurais e ordem de palavras).
3. Idioma escolhido **pelo mesmo critério do port**: `pc_lang` (segue o idioma do jogo; string 0 =
   "JOGAR"/"PLAY GAME", `docs/` M02/M04) e a opção do launcher (`idioma` em `config\launcher.ini`).
   Nada de seletor de idioma próprio no Guide.
4. Erros do servidor traduzidos por código; texto cru do servidor só como detalhe.
5. Teste automático de cobertura: toda chave usada existe nas duas tabelas; nenhum texto visível sem chave
   (varredura das strings, como `tools/m02/`).
6. Teste visual: capturas do Guide em PT-BR a 1080p e 4K (comprimentos maiores em português; quebras de
   linha nas blades), comparadas por IoU como o `tools/test_traducao.ps1`.

Implementar a tradução exige **modificar o RexLiveless** (obra derivada) → depende da licença.
