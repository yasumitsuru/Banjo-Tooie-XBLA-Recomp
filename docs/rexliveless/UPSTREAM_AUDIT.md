# Auditoria do upstream SolarCookies/RexLiveless (Missão 00B, subagente 02)

> Status: CONCLUÍDO (seções 1–3 pelo subagente 02; 4–10 pelo orquestrador). Missão somente de análise; nada foi implementado.
> Raiz de referência dos caminhos: `app/` (repo principal). Clone auditado: `_audit/out/m00b/upstream/RexLiveless` (somente leitura).
> Convenções: FATO = verificado no código/git; INFERÊNCIA = dedução; NOT_VERIFIED = não verificado.

## Sumário

1. Identificação do upstream
2. Inventário de arquivos (ded903c)
3. Dependências e licenças
4. Interface pública (guide.h)
5. Arquitetura interna
6. Símbolos interceptados (`__imp__*`)
7. Implementado vs incompleto (stubs)
8. Serviços externos (endpoints, variáveis de ambiente)
9. Integração preexistente no projeto local
10. Conclusões, riscos e NOT_VERIFIED

---

## 1. Identificação do upstream

### 1.1 Repositório e revisão auditada (FATO)

| Item | Valor |
|---|---|
| URL | `https://github.com/SolarCookies/RexLiveless.git` (clone isolado em `_audit/out/m00b/upstream/RexLiveless`, remoto `origin`) |
| Branch auditada | `main` (= `origin/HEAD`) |
| Commit completo | `ded903c65213054df55eeda88cc935c5f47641c0` |
| Mensagem / autor / data | "XNetRandom" / SolarCookies / 2026-11-09 20:29:41 -0600 |
| Branch `0.10.1` | `refs/heads/0.10.1` = mesmo commit `ded903c` (`git ls-remote`) |
| Árvore | 158 arquivos versionados (`git ls-tree -r ded903c`), 27 commits em `main` (6 merges de PR + 21 commits de conteúdo) |
| Tags | nenhuma no clone (`git tag` vazio) |
| Licença (API GitHub) | `license: null` (nenhum arquivo LICENSE detectado; ver Seção 3) |

Comando de verificação de revisões posteriores (somente leitura): `git ls-remote https://github.com/SolarCookies/RexLiveless.git`. Resultado em 2026-11-27: `HEAD`, `refs/heads/main` e `refs/heads/0.10.1` = `ded903c`; **não existe revisão posterior em `SolarCookies/RexLiveless`**. As únicas revisões fora de `main` são as cabeças dos PRs 5, 8 e 9 (abaixo).

### 1.2 Histórico (27 commits; autores: SolarCookies 17, MadLadMikael 5, Marco Andronaco 5)

Lista completa em `_audit/out/m00b/agente-02/commits.txt`. Marcos relevantes (cronologia por data de autoria):

| Data | Commit | Autor | Marco |
|---|---|---|---|
| 2026-10-29 | efa9700 / ac03dc0 | SolarCookies | "Initial commit" / "Clean Slate": início do projeto |
| 2026-10-29 | 750e4e8, f9616b2 | SolarCookies | Ícones, seleção de gamerpic na criação de conta |
| 2026-10-29 | 31af1b0 (PR1) | Marco Andronaco | "Generate asset includes" (build portátil; gera os `.inc` de assets) |
| 2026-10-29 | 97a3482 | SolarCookies | Download de ícones de conquistas |
| 2026-10-29 | a128db6 (PR2) | MadLadMikael | Suporte a leaderboards do Lollipop Chainsaw |
| 2026-10-30 | 62196df | SolarCookies | "menu api" (API pública `Menu` em guide.h) |
| 2026-10-30 | 1ccd7cf (PR3) | MadLadMikael | Correção no Linux (arquivo da conta não era criado) |
| 2026-10-31 | 72d5f08 | SolarCookies | "More UI stuff" |
| 2026-10-29..30 | f429387, c07d899, 9662ef7, 8a3807c (PR4) | Marco Andronaco | HTTPS via HttpsURLConnection no Android; abrir tela de sign-in quando o título pedir (`XamShowSigninUI`); host pode impedir sign-in no startup; fallback de fonte |
| 2026-10-31..11-01 | ddfdd56, 5411b33, ebdf0e4 | SolarCookies | Save callback, "Progress row", "Blurred frame" |
| 2026-11-01 | 63120f2 (PR6) | MadLadMikael | "updated for kameo" |
| 2026-11-01 | 92102e8 (PR7) | MadLadMikael | "readded bi's stuff" (restaura trabalho do PR4/Marco que PR6 havia sobrescrito, INFERÊNCIA pelo nome) |
| 2026-11-06 | cc2ebc0 | SolarCookies | "RexGlass compat" |
| 2026-11-09 | ded903c | SolarCookies | "XNetRandom" (adiciona `__imp__NetDll_XNetRandom`) |

Observação (FATO): `main` termina em 2026-11-09; nenhum commit a partir de 2026-11-10 está em `SolarCookies/RexLiveless`. `main` usa a API de app `rex::ReXApp` (`include/rexglue_guide/guide.h`, README seção 3); ver 1.3 para a variante "latest dev".

### 1.3 Os 9 Pull Requests

Fonte: `refs/pull/N/head` (`git ls-remote`), `git merge-base`/`git rev-list` no clone, metadados públicos via `gh api repos/SolarCookies/RexLiveless/pulls` (somente leitura).

| PR | Autor (head) | Título (GitHub) | Cabeça | Estado | O que muda |
|---|---|---|---|---|---|
| 1 | birabittoh (Marco Andronaco) | Generate asset includes (branch `nocturne-portable-build`) | 31af1b0 | Mesclado 2026-10-29 (7624daa) | Build portátil: `CMakeLists.txt` (+14, geração dos `.inc` de assets), `src/assets.cpp`, `src/key_icons.cpp` (4 arquivos, +117/-111) |
| 2 | masterspike52 (MadLadMikael) | added support for lollipop chainsaw leaderboards | a128db6 | Mesclado 2026-10-30 (b304973) | Leaderboards do Lollipop Chainsaw (7 arquivos, +46: `backend.h`, `guide.cpp`, `guide_dialog.h`, `guide_draw.cpp`, `live_stats.cpp`, `mock_backend.cpp`, `server_backend.cpp`) |
| 3 | masterspike52 | linux wasnt logging people in | 1ccd7cf | Mesclado 2026-10-30 (8f524d2) | Correção do arquivo de conta no Linux (só `src/server_backend.cpp`, +41/-2) |
| 4 | birabittoh (Marco Andronaco) | Misc features and fixes (branch `android-signin-font-fixes`) | 8a3807c | Mesclado 2026-11-01 (ab39edf) | HTTPS Android (`src/http.cpp`), sign-in a pedido do título (`XamShowSigninUI`, `live.h`, `guide_friends.cpp`), `Config::sign_in_at_startup` (`guide.h`), fallback de fonte (`ui.cpp`) |
| 5 | MaxDeadBear (autor do commit; `gh api pulls/5` retornou 404, título/estado NOT_VERIFIED) | (commit) "Reply to the port a peer is heard from, keep relaying across networks, and answer the mute-list query" | 66ee12b (2026-11-01) | **Commit NÃO é ancestral de main, mas o conteúdo JÁ ESTÁ em main** (entrou pelo PR6 63120f2; ver abaixo) | net.cpp: cabeçalho de datagrama RXS3 (54 bytes), porta externa observada por peer, relay contínuo entre redes; xam_live.cpp: `XUserMuteListQuery` (0x5800E) responde "ninguém mutado" |
| 6 | masterspike52 | updated for kameo | 63120f2 | Mesclado 2026-11-02 (7a6d8d9) | "Kameo": na prática traz o código do PR5 (`net.cpp` +103, `xam_live.cpp` ±16; ver abaixo); sobrescreveu o trabalho do PR4 em `xam_live.cpp` |
| 7 | masterspike52 | readded bi's stuff | 92102e8 | Mesclado 2026-11-02 (0bab9d2) | Restaura as 11 linhas de `XamShowSigninUI` em `xam_live.cpp` (trabalho do PR4) |
| 8 | masterspike52 | updated for use with latest dev of rexglue | 444ef71 (2026-11-10, MadLadMikael) | **NÃO mesclado** (aberto) | Porta o Guide para a API "latest dev" do SDK (ver abaixo) |
| 9 | masterspike52 | idem PR8 | 444ef71 | **NÃO mesclado** (aberto) | Mesma cabeça que PR8 (duplicado) |

#### PR5 (66ee12b) — FATO

Base do PR5 = 8f524d2 (anterior ao merge do PR4/6/7), por isso `git diff ded903c origin/pr/5` mostra 19 arquivos / -923 linhas (inclui reversões do que `main` tem e o PR5 não conhece); o **diff próprio do PR5** (`git show 66ee12b`) é de 2 arquivos, +90/-18:
- `src/net.cpp`: novo cabeçalho de datagrama `RXS3` (54 bytes; `kMagic`, `kHeaderSize=54`; RXS2 de 52 bytes e RXSL de 44 bytes ainda lidos), `struct ObservedPort`, `Peer::observed_ports[4]`, `ObservedPortFor()`, `NoteObserved(token, ip, title_port, port)`; respostas vão para a porta externa de onde o peer foi ouvido; `UseRelay()` deixa de abandonar o relay quando o peer foi ouvido direto (mantém cópia via relay; receptor descarta a duplicata).
- `src/xam_live.cpp`: `XMsgInProcessCall` ganha o caso `0x0005800E` (`XUserMuteListQuery`) respondendo que ninguém está silenciado.
- **Descoberta (FATO)**: `git diff 66ee12b 63120f2 -- src/net.cpp` é vazio, e `git diff 66ee12b ded903c -- src/net.cpp src/xam_live.cpp` mostra apenas acréscimos posteriores (XNetRandom, `RequestSignIn`/`XamShowSigninUI`). Ou seja, o PR6 "updated for kameo" (63120f2, `git log -S"kHeaderSize = 54"`) já carregou o código do PR5 para `main` (`src/net.cpp:427` `kHeaderSize = 54`; `src/xam_live.cpp:419` caso `0x0005800E`). O PR5 está "não mesclado" apenas como histórico git; **não há código do PR5 faltando em `ded903c`**. O diff bruto `ded903c..pr/5` (19 arquivos, -923) é artefato de base antiga, não uma funcionalidade ausente.
- Sem impacto para o Banjo-Tooie (jogo não usa voz/P2P conforme Seção 6); relevante apenas para multiplayer P2P entre NATs. Obs.: o commit traz `Co-Authored-By: Claude Opus 5.5` (o autor usou assistente).

#### PR8/PR9 (444ef71) — FATO

Pai = 0bab9d2 (PR7), ou seja, **não contém** `cc2ebc0` ("RexGlass compat") nem `ded903c` ("XNetRandom"). Diff próprio (`git diff 0bab9d2 444ef71`): 26 arquivos, +877/-511 (lista em `_audit/out/m00b/agente-02/pr8_stat_vs_base.txt`). Mudanças de contrato:
- `include/rexglue_guide/guide.h`: `rex::ReXApp`/`ImGuiDrawer`/`ImmediateDrawer`/`ImmediateTexture` são substituídos por `rex::SettingsRegistry`, `rex::ui::IUISystem`, `rex::Result`, `ImTextureID`. Nova `[[nodiscard]] rex::Result<void> Configure(rex::SettingsRegistry&)` (OnConfigure); `Install(rex::ui::IUISystem& ui, Config)`; `Config::immediate_drawer` -> `create_texture`/`destroy_texture` (callbacks RGBA8 -> `ImTextureID`); `game_frame`/`blurred_game_frame` retornam `ImTextureID`; `Menu::Look::icon` retorna `ImTextureID`.
- `src/guest.h`: troca `REX_KERNEL_MEMORY()->TranslateVirtual`/`rex::memory::load_and_swap` por `REX_RUNTIME()->GetMembase().TranslateVirtual`, `std::byteswap`; novos auxiliares `RunningTitleId()` (`runtime->GetTitleID()`), `Broadcast()` (`GetNotificationBroadcaster()`), `SignalEvent()` (`GetObjectTable().Get<IGuestEvent>`), `CompleteOverlapped()` (`IOverlappedDispatcher`), `SystemHeapAlloc/Free()` (`GetGuestHeap()`).
- Novo `src/enumerator.cpp`/`enumerator.h` (+109/+54 linhas) adicionado ao `CMakeLists.txt`; `src/guide_glass.cpp` perde 43 linhas; README reescrito (`rex::app::TitleApp`).
- INFERÊNCIA: estes cabeçalhos (`rex/kernel/title_runtime.h`, `rex/kernel/object/...`, `rex/module.h`, `rex/result.h`, `rex::app::TitleApp`) correspondem ao SDK upstream pós-v0.10 ("latest dev"), não ao fork local v0.8.0-21. Compatibilidade exata com o SDK local é tratada em `docs/rexliveless/SDK_COMPATIBILITY.md` (outro agente) e NOT_VERIFIED aqui.

### 1.4 Repositório `masterspike52/RexLiveless` (FATO, `git ls-remote` + `gh api`, somente leitura)

- **Existe**, é **fork** de `SolarCookies/RexLiveless` (`fork=true`, `parent=SolarCookies/RexLiveless`), criado em 2026-10-29, último push 2026-11-12, sem licença detectada.
- Branches: `main` e `latest-sdk`, ambas em `444ef71ba3ee906526e7b96a5f442ceb1a7836fc` (= cabeça dos PRs 8/9).
- Relação: `masterspike52/main` é **diferente** de `SolarCookies/main`: tem o commit de "latest dev" (444ef71, sobre 0bab9d2) mas **não** tem `cc2ebc0` (RexGlass compat) nem `ded903c` (XNetRandom). O README de `ded903c` (seção 1) manda usar justamente `git submodule add https://github.com/masterspike52/RexLiveless.git thirdparty/rexglue_guide`. **Armadilha (FATO)**: seguir o README ao pé da letra entrega hoje o fork `latest-sdk` (API `IUISystem`/`TitleApp`), enquanto o README distribuído dentro desse commit descreve a API `ReXApp` — as duas não são compatíveis com o mesmo SDK.
- Nota (INFERÊNCIA): a ligação masterspike52 <-> SolarCookies é de colaboradores (MadLadMikael abre PRs de `masterspike52/main`); o fork é a fonte de integração do SDK mais novo, `SolarCookies/main` é a linha "oficial" 0.10.1.

### 1.5 Recomendação de revisão (resumo; justificativa nas seções seguintes)

- **Base recomendada para estudo/integração no SDK local (fork 0.8.0-21)**: `ded903c` (`SolarCookies/main` = `0.10.1`), pois é a revisão que o próprio autor marca como `0.10.1` e que contém "RexGlass compat" e "XNetRandom". É a única revisão a ser auditada em profundidade neste documento.
- **Não usar `444ef71`/`masterspike52` com o SDK local** sem verificar a API (exige `IUISystem`/`TitleRuntime`).
- **PR5 (66ee12b)**: nada a aplicar; o código já está em `ded903c` via PR6. Só relevante para P2P/voz; não afeta o Banjo-Tooie.

## 2. Inventário de arquivos (ded903c)

Todos os arquivos pedidos **existem** em `ded903c` (FATO; `git ls-tree -r ded903c`, contagem de linhas por `git show ded903c:<arquivo> | wc -l`, rascunho em `_audit/out/m00b/agente-02/linecounts.txt`). A árvore tem 158 arquivos: 61 em `src/`, 1 em `include/`, 1 em `tools/`, `third_party/` (4 arquivos), `assets/` (~88) e 3 arquivos de raiz (`CMakeLists.txt`, `README.md`, `.gitattributes`).

### 2.1 Arquivos de destaque pedidos

| Arquivo | Linhas | Papel |
|---|---:|---|
| `CMakeLists.txt` | 90 | Função `rexglue_guide_attach(target)`: adiciona 38 `.cpp` ao executável (sem biblioteca estática), gera os `.inc` de assets, define `_CRT_SECURE_NO_WARNINGS` (Windows), linka `comdlg32 ole32` (Windows) ou `${CMAKE_DL_LIBS}` (Linux), `include/` e `third_party/`; `DEFER` para `REXGLASS_ATTACHED` |
| `include/rexglue_guide/guide.h` | 315 | API pública (Seção 4) |
| `src/guide.cpp` | 486 | `GuideDialog`: construtor/destrutor, `OnDraw` (por quadro), abrir/fechar, pilhas de páginas, `Install`/`Shutdown`/`ConfigureFonts`/`AddCredit`/`IsOpen`/`SignedIn`, `live::RequestGamercard`/`RequestSignIn`, `LeaderboardBlocked` |
| `src/xam_live.cpp` | 429 | Sobrescritas XAM do jogo: identidade, sign-in, privilégios, amigos, enumerador de servidor, `XMsgInProcessCall` (XLiveBase 0xFC); também `live::Snapshot/Post/Pump/Attach/NotifySigninChanged` |
| `src/net.cpp` | 1669 | Sockets nativos + XNet (`NetDll_*`), cabeçalho de datagrama RXS3, relay UDP, QoS, endereços XNADDR |
| `src/live_sessions.cpp` | 638 | Sessões/convites LIVE (XGI via `XMsgStartIORequest`, app 0xFB) contra `/api/sessions` |
| `src/live_stats.cpp` | 612 | Stats/leaderboards (XSessionWriteStats, XUserReadStats, `XamUserCreateStatsEnumerator`) contra `/api/leaderboards/*` |
| `src/live_storage.cpp` | 349 | XStorage* (clips de jogo, arquivos por título/jogador) contra `/api/storage/*` |
| `src/server_backend.cpp` | 1175 | `Backend` real: conta, sync, amigos, mensagens, temas, ícones, conquistas, gamerpics (HTTP/JSON) |
| `src/mock_backend.cpp` | 374 | `Backend` de dados falsos/locais para desenvolver a UI sem servidor (`REXLIVELESS_MOCK=1`) |
| `src/guide_games.cpp` | 410 | Páginas de conquistas, leaderboards e o que o Guide reporta sobre o título (presença, `ReportTitleInfo`) |
| `src/guide_account.cpp` | 237 | Sign-in, criação de perfil, gamerpic, foto, sign-out |
| `src/guide_config.cpp` | 174 | System Settings > Config: lista os cvars do jogo por categoria (usa `rex/cvar.h`) |
| `src/guide_input.cpp` | 257 | Navegação (pad/teclado/mouse) e entrada de texto |
| `src/guide_glass.cpp` | 43 | Painéis "glass" quando o jogo anexa RexGlass (`REXGLUE_GUIDE_WITH_GLASS`); caso contrário `GlassPanel` não desenha nada |

### 2.2 Todos os arquivos de `src/` (61)

| Arquivo | Linhas | Papel (FATO pelos comentários de cabeçalho/estrutura) |
|---|---:|---|
| `account_info.h` | 219 | Estruturas de conta XAM portadas do xenia-canary netplay (cabeçalho Xenia, BSD) |
| `assets.cpp` / `assets.h` | 211 / 47 | Ativos embutidos (ícones, gamerpics 0-8, sons opcionais) via `.inc` gerados pelo CMake |
| `audio.cpp` / `audio.h` | 85 / 13 | Sons da UI via SDL3 (`SDL_OpenAudioDeviceStream`), 48 kHz s16 estéreo; sem WAVs embutidos, não abre dispositivo |
| `backend.h` | 287 | Interface abstrata `Backend` + `Profile/Friend/Notification/LiveSnapshot` |
| `file_picker.cpp` / `.h` | 82 / 19 | Diálogo "Abrir arquivo" nativo (comdlg32 no Windows; helper de processo no Linux/macOS) para foto/tema |
| `guest.cpp` / `guest.h` | 52 / 65 | Ponte para o runtime: `Original(name)` (GetProcAddress em todos os módulos / `dlsym(RTLD_NEXT)`), `At`, `Load/Store`, `Arg(n)`, `Return` |
| `guide.cpp` | 486 | Ver 2.1 |
| `guide_account.cpp` | 237 | Ver 2.1 |
| `guide_common.h` | 303 | Estruturas comuns: `Screen`, `Page`, linhas, toasts, helpers |
| `guide_config.cpp` | 174 | Ver 2.1 |
| `guide_dialog.h` | 479 | Classe `GuideDialog : rex::ui::ImGuiDialog` (todas as partes da UI; um `.cpp` por área) |
| `guide_draw.cpp` / `guide_draw_list.cpp` | 351 / 452 | Desenho das lâminas (blades), cabeçalho, legenda, gamer card, grade de gamerpics |
| `guide_friends.cpp` | 215 | Amigos, pedidos, notificações, gamer cards |
| `guide_game_gamerpics.cpp` | 170 | Gamerpics por jogo (arquivo xboxgamer.pics) e grades de gamerpic |
| `guide_games.cpp` | 410 | Ver 2.1 |
| `guide_glass.cpp` | 43 | Ver 2.1 |
| `guide_input.cpp` | 257 | Ver 2.1 |
| `guide_menu_rows.cpp` / `guide_menus.cpp` | 354 / 779 | API de menus do app (`AddMenu`): linhas, blades e janelas destacadas |
| `guide_messages.cpp` | 95 | Mensagens entre amigos |
| `guide_pages.cpp` | 196 | Despacho de páginas e páginas das lâminas (inclui créditos: SolarCookies, xboxgamer.pics) |
| `guide_popups.cpp` | 115 | Caixas de mensagem, "ocupado", toasts |
| `guide_preferences.cpp` | 132 | Sons, pop-ups, Claro/Escuro, tema |
| `guide_themes.cpp` | 579 | Galeria de temas e Theme Designer (jogadores confiáveis/admin) |
| `http.cpp` / `http.h` | 513 / 63 | Cliente HTTP/1.1 bloqueante + `Worker` (thread própria); HTTPS por WinHTTP (Win), libcurl via `dlopen` (Linux), JNI `HttpsURLConnection` (Android). **`http.cpp` tem CRLF e um byte NUL literal na linha ~183 (`std::string raw(size_t(size), '\0')` gravado como NUL cru), por isso o git o trata como binário (`Bin 17021 -> 20448 bytes` nos diffs)**; efeito em cada compilador NOT_VERIFIED (Clang preserva NUL dentro de literal com aviso; MSVC não verificado) |
| `image.cpp` / `image.h` | 31 / 14 | Decoder de imagens (stb_image estático: PNG, JPEG, BMP, GIF, TGA) |
| `input.cpp` / `input.h` | 386 / 110 | Entrada SDL3 (gamepads, teclado, Guide button) e override de `XamInputGetState` |
| `key_icons.cpp` / `key_icons.h` | 244 / 14 | Ícones de teclas/botões (Kenney, CC0) para o teclado virtual |
| `keyboard.cpp` / `keyboard.h` | 787 / 132 | Teclado virtual estilo Xbox 360 (pad e teclado físico) |
| `live.h` | 50 | Estado compartilhado UI/threads do jogo (`Snapshot`, `Post`, `Pump`, `RequestGamercard`, `RequestSignIn`, `Build`, `LeaderboardBlocked`) |
| `live_sessions.cpp` / `.h` | 638 / 38 | Ver 2.1 |
| `live_stats.cpp` / `.h` | 612 / 38 | Ver 2.1 |
| `live_storage.cpp` / `.h` | 349 / 13 | Ver 2.1 |
| `mock_backend.cpp` | 374 | Ver 2.1 |
| `net.cpp` / `net.h` | 1669 / 32 | Ver 2.1 |
| `photo.cpp` / `photo.h` | 141 / 22 | Foto de perfil a partir de arquivo (stb_image_write estático, redimensiona/encode PNG) |
| `server_backend.cpp` | 1175 | Ver 2.1 |
| `theme_background.cpp` / `.h` | 118 / 44 | Imagem de fundo do tema (decodificada uma vez, borrada) |
| `themes.cpp` / `themes.h` | 203 / 86 | Modelo de tema (cor por elemento, Claro/Escuro, imagem) e serialização JSON |
| `ui.cpp` / `ui.h` | 469 / 130 | Helpers de desenho ImGui, fontes (Selawik, atlas duplo por tamanho), escala 1080p |
| `xam_keyboard.cpp` | 106 | Override de `XamShowKeyboardUI` (teclado do título no teclado virtual do Guide) |
| `xam_live.cpp` | 429 | Ver 2.1 |
| `xlivebase_app.h` | 183 | Estruturas/constantes XLiveBase portadas do xenia-canary (cabeçalho Xenia, BSD) |

### 2.3 Demais itens versionados

- `assets/`: `fonts/` (Selawik light/regular/semibold + `OFL.txt`), `gamerpics/0..8.png` (+ `Jlnrtht.jpeg` de 1,0 MB e `README.md` de crédito), `icons/` (~25 PNGs de blades/plataformas/teclas), `keys/` (~50 PNGs Kenney + `LICENSE.txt` CC0). **Não existe `assets/sounds/`** (FATO: `git ls-tree`): o README manda o integrador criar `page_left, page_right, select, open, notify, move, back, close` `.wav`; sem eles os sons da UI ficam mudos (`assets.cpp:99-117`, `audio.cpp:30-35`).
- `tools/prepare_assets.py` (44 linhas): script Python/Pillow que prepara gamerpics/fontes; **não executado** (regra da missão).
- `third_party/`: `nlohmann/json.hpp`, `stb/stb_image.h`, `stb/stb_image_write.h`.
- Observação (FATO): `CMakeLists.txt` faz `file(GLOB_RECURSE ... assets/*)` e converte para `.inc` **todo** arquivo de `assets/`, incluindo `Jlnrtht.jpeg`, `README.md`, `OFL.txt` e `LICENSE.txt`, mesmo os que `assets.cpp` não inclui (custo só de configuração/disco: ~6 MB de texto para o JPEG).

## 3. Dependências e licenças

### 3.1 Bibliotecas empacotadas (`third_party/`)

| Biblioteca | Versão | Arquivo | Licença declarada no cabeçalho |
|---|---|---|---|
| nlohmann/json | 3.11.3 | `third_party/nlohmann/json.hpp` (`NLOHMANN_JSON_VERSION_*` = 3.11.3) | `SPDX-License-Identifier: MIT` |
| stb_image | v2.29 | `third_party/stb/stb_image.h` | domínio público / MIT (texto no fim do arquivo; NOT_VERIFIED nesta auditoria) |
| stb_image_write | v1.16 | `third_party/stb/stb_image_write.h` | domínio público / MIT (idem) |

Ambos stb são compilados com `*_STATIC` (`src/image.cpp`, `src/photo.cpp`) para não colidir com o stb que o rexglue já embute.

### 3.2 Bibliotecas de sistema (FATO)

- **Windows**: `CMakeLists.txt:86` liga `comdlg32` e `ole32` (file picker). Além disso, **`#pragma comment(lib, ...)`** (só efetivo em MSVC/clang-cl, ignorado em MinGW/GNU): `src/http.cpp:24-25` -> `ws2_32.lib`, **`winhttp.lib`**; `src/net.cpp:48-49` -> `ws2_32.lib`, `iphlpapi.lib`. **HTTPS no Windows usa WinHTTP** (`WinHttpOpen(L"RexglueGuide/1.0", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY...)`, `WinHttpConnect`, `WinHttpOpenRequest(..., WINHTTP_FLAG_SECURE)`, `src/http.cpp:101-139`), validando o certificado pelo repositório do sistema; **não usa WinINet**. `http://` usa sockets Winsock puros (`RequestPlain`).
- **Linux**: `${CMAKE_DL_LIBS}` (`CMakeLists.txt:81`); HTTPS via **libcurl carregada por `dlopen`** (`libcurl.so.4`, `libcurl-gnutls.so.4`, `libcurl.so`; `src/http.cpp:245-255`), sem headers/lib de build; sem libcurl a requisição HTTPS falha com "HTTPS needs libcurl...". `guest.cpp` usa `dlsym(RTLD_NEXT, name)` (e o comentário descreve deadlock com `dl_iterate_phdr`).
- **Android**: JNI `HttpsURLConnection` através da classe Java `NocturneRecompActivity.httpsRequest` do app hospedeiro (`src/http.cpp` linhas ~143-170) — específico do app "Nocturne"; **não aplicável ao Banjo PC**.
- **SDL3** (`audio.cpp`, `input.cpp`, `guide_*`): vem do SDK/rexglue (não declarado no CMake do Guide).
- Windows adicionais por `#include`: `windows.h`, `psapi.h` (`EnumProcessModules`), `winsock2.h`, `ws2tcpip.h`, `iphlpapi.h`, `objbase.h`, `commdlg.h`.

### 3.3 Dependências do SDK (FATO por `#include`)

Lista de `rex/*` incluídos (conferida contra o rascunho do agente 01, `rl_rex_includes.txt`, 26 cabeçalhos): `rex/assert.h`, `rex/cvar.h`, `rex/filesystem.h`, `rex/logging.h`, `rex/memory.h`, `rex/memory/utils.h`, `rex/ppc/context.h`, `rex/rex_app.h`, `rex/runtime.h`, `rex/string.h`, `rex/string/utf8.h`, `rex/system/{achievement_manager,kernel_state,util/xdbf_utils,xam/app_manager,xenumerator,xevent,xio,xthread,xtypes}.h`, `rex/ui/{imgui_dialog,imgui_drawer,immediate_drawer,keybinds,windowed_app_context,overlay/achievement_icon_cache}.h`. Mais `imgui.h`/`imgui_internal.h` (ImGui do SDK) e, opcionalmente, `rexglass/rexglass.h` e `rexglass/panel.h` (somente com `REXGLUE_GUIDE_WITH_GLASS=1`).
Símbolos do SDK de uso crítico (FATO): macros `REX_FUNC`, `REX_KERNEL_STATE()`, `REX_KERNEL_MEMORY()`; `rex::ReXApp` (`app_context()`, `immediate_drawer()`); `rex::ui::ImGuiDialog`/`ImGuiDrawer::AddDialog/RemoveDialog`; `rex::ui::RegisterBind/UnregisterBind`; `rex::cvar::SetFlagByName("xlive_web_enabled","false")` (`guide.cpp:424`, "no-op em SDKs sem essa configuração"); `kernel->BroadcastNotification`, `kernel->achievements().UnregisterCallback`, `kernel->CompleteOverlappedImmediate`, `rex::system::XEnumerator/XStaticUntypedEnumerator`. Compatibilidade desses símbolos com o SDK local fica em `docs/rexliveless/SDK_COMPATIBILITY.md` (outro agente); aqui só se confirmou que as macros `REX_FUNC` (`rexglue-sdk/include/rex/ppc/context.h:50`), `REX_KERNEL_STATE()` e `REX_KERNEL_MEMORY()` (`rexglue-sdk/include/rex/system/kernel_state.h:70-71`) existem no SDK local.

### 3.4 Licenças (apenas registro; o subagente 05 aprofunda)

| Item | Situação (FATO) |
|---|---|
| Licença do RexLiveless | **Ausente**: nenhum `LICENSE`/`COPYING` na raiz (`git ls-tree`), API GitHub `license: null` para `SolarCookies/RexLiveless` e `masterspike52/RexLiveless`; README sem seção de licença |
| Fontes Selawik | `assets/fonts/OFL.txt` presente (SIL OFL) |
| Ícones de teclas | `assets/keys/LICENSE.txt` (Kenney Input Prompts 1.5A, CC0) |
| nlohmann/json | SPDX MIT no cabeçalho; sem arquivo LICENSE separado |
| stb | domínio público/MIT no próprio cabeçalho; sem arquivo separado |
| `account_info.h`, `xlivebase_app.h` | Cabeçalho "Xenia Canary ... Released under the BSD license - see LICENSE in the root": código derivado do xenia-canary netplay, sem cópia do texto da licença BSD no repositório |
| Gamerpics 0-8 | `assets/gamerpics/README.md`: "Credit for 0-8 go to u/EKAJ13" (recriações de gamerpics do 360; sem licença explícita) |
| `Jlnrtht.jpeg` | Sem crédito/licença identificada (NOT_VERIFIED: origem) |
| Gamerpics por jogo (xboxgamer.pics) | Baixadas em tempo de execução do CDN; sem licença identificada |

> As seções 4 a 10 foram escritas pelo orquestrador: o subagente 02 parou por limite de uso da API depois
> da seção 3.

## 4. Interface pública (guide.h)

Arquivo `include/rexglue_guide/guide.h` (315 linhas), namespace `rexglue_guide` (FATO):

| Grupo | Funções/tipos | Uso para o Banjo |
|---|---|---|
| Ciclo de vida | `ConfigureFonts(ImFontAtlas*)`, `Install(rex::ReXApp*, rex::ui::ImGuiDrawer*, Config)`, `Shutdown()`, `AddCredit(who, what)` | obrigatório |
| Estado | `IsOpen()`, `SignedIn(user)` | `IsOpen()` alimenta o bloqueio de entrada |
| `Config` | `title_name`, `data_dir`, `on_quit`, `ready_for_sign_in`, `sign_in_at_startup`, `immediate_drawer` (obrigatório), `show_keyboard`, `player_for_controller`, `game_frame`, `blurred_game_frame`, `config_file`, `save_settings`, `show_setting`, `leaderboard_block`, `build` | `data_dir` portátil, `sign_in_at_startup=false`, `show_setting`/`save_settings` (cvars), `leaderboard_block` |
| Teclado como pad | `SetKeyboardPad(player, buttons, lx, ly)`, `ClearKeyboardPad()` | mapear o teclado do runtime |
| XStorage | `StorageUploadFromMemory`, `StorageDownloadToMemory`, `StorageEnumerate` (o host os chama de ganchos) | o Banjo não usa XStorage (NOT_VERIFIED; não está entre os 11 imports da interseção) |
| Menus do app | `AddMenu(MenuDef)`, `ShowMenu`, `ToggleMenu`, `MenuShown`, classe `Menu` (Button, Toggle, Choice, Number, Slider, TextField, Page, Bar, Lists, Header, Text, Image, Progress, Back) | não recomendado agora (ver `UI_INPUT_LOCALIZATION.md` §1.4) |

## 5. Arquitetura interna

```
Install() ──▶ GuideDialog : rex::ui::ImGuiDialog  (desenho por quadro, páginas/blades, toasts)
                 ├─ Backend (interface, backend.h)
                 │    ├─ ServerBackend  (HTTPS/JSON para rexliveless.xyz; conta, sync, amigos, mensagens, temas, ícones, conquistas)
                 │    └─ MockBackend    (REXLIVELESS_MOCK=1; dados fictícios)
                 ├─ http::Worker (thread própria; WinHTTP no Windows)
                 ├─ live:: (estado compartilhado: Snapshot/Post/Pump; NotifySigninChanged)
                 ├─ input (SDL3 gamepads + teclado; botão Guide)
                 ├─ audio (SDL3; sem WAVs embutidos)
                 └─ themes, photo, file_picker, keyboard virtual
Substituições de imports (no exe): xam_live.cpp, input.cpp, live_sessions.cpp, live_stats.cpp,
live_storage.cpp, xam_keyboard.cpp, net.cpp ──▶ guest.cpp (CallOriginal por GetProcAddress no rexruntime.dll)
```

- **Threads (FATO):** `http::Worker` (thread própria, `http.cpp`); `std::thread` destacadas para gravar
  estatísticas (`live_stats.cpp:262`), ler placas para o Guide (`:568`), QoS/sessões
  (`live_sessions.cpp:478,549`), XStorage (`live_storage.cpp:179`) e o seletor de arquivos
  (`file_picker.cpp:76-78`). Exceção importante: `XUserReadStats` e o enumerador de estatísticas fazem
  HTTP **síncrono** na thread do jogo (`live_stats.cpp:448-482`; `OFFLINE_ONLINE_PLAN.md` §2).
- **Estado do jogo visto pelas substituições:** `live::Snapshot()` (cópia em memória), sem rede na
  chamada, salvo a exceção acima.
- **Persistência:** `data_dir/account.json` (servidor, token, gamertag, XUID, gamerpic), `preferences.json`,
  caches; `player2..4/` para outros jogadores (`guide.cpp:73-75,277`; `server_backend.cpp:1005-1025`).
- **Build:** `rexglue_guide_attach` (fontes no exe; `.inc` gerados; `DEFER` para RexGlass) —
  `CMakeLists.txt` (seção 2.1).

## 6. Símbolos interceptados (`__imp__*`)

46 definições `extern "C" REX_FUNC(__imp__…)` (lista: `_audit/out/m00b/agente-01/rl_imp_defs.txt`):

| Grupo | Funções | Arquivo | Usadas pelo Banjo? |
|---|---|---|---|
| Perfil/sign-in | `XamUserGetSigninState`, `XamUserGetSigninInfo`, `XamUserGetXUID`, `XamUserGetName`, `XamUserCheckPrivilege`, `XamUserAreUsersFriends`, `XamContentGetCreator`, `XamShowSigninUI` | `xam_live.cpp:150-275` | 6 sim (`CheckPrivilege` e `AreUsersFriends` não) |
| UI | `XamShowGamerCardUIForXUID`, `XamShowKeyboardUI` | `xam_live.cpp:164`, `xam_keyboard.cpp` | só o primeiro |
| Mensagens/enumeradores | `XMsgInProcessCall`, `XMsgStartIORequest`, `XamCreateEnumeratorHandle`, `XamUserCreateStatsEnumerator` | `xam_live.cpp:388-429`, `live_sessions.cpp:560-638`, `live_stats.cpp:585` | 3 sim (`XamCreateEnumeratorHandle` não) |
| Entrada | `XamInputGetState` (só observa) | `input.cpp:369-386` | sim |
| Rede | 31 `NetDll_*` (sockets Winsock e `XNet*`, incluindo `XNetRandom`) | `net.cpp` | **nenhuma** |

Todas leem os argumentos dos registradores do convidado (`ctx.r3..r7`), escrevem na memória do convidado
em big-endian e, quando não há conta (ou não é caso delas), chamam o original com `CallOriginal(nome)`
(`guest.h:18-20`), que não faz nada se não achar o export.

## 7. Implementado × incompleto

| Área | Situação (FATO pelo código) |
|---|---|
| Conta, perfis, gamerpics, foto | implementado (`guide_account.cpp`, `server_backend.cpp`) |
| Amigos, pedidos, mensagens, notificações | implementado |
| Conquistas (toast, lista, envio, ícones) | implementado, mas depende do gerenciador de conquistas do SDK upstream (ausente no local) |
| Leaderboards | implementado; casos especiais por título (ex.: "menor é melhor" para os tempos do Lollipop Chainsaw, `live_stats.cpp:139`) |
| Sessões, convites, System Link | implementado para títulos que usam XGI/XNet; `XInviteSend` vindo do título **não é decodificado** ("aren't decoded yet", `live_sessions.cpp:632`) |
| XStorage (clips, arquivos) | implementado via ganchos do host |
| Voz/parties | **não implementado** (README); `XMsgInProcessCall` responde "ninguém mutado" e trata o tick de voz do Kameo (`xam_live.cpp:419-421`) |
| Sons | código pronto, **sem WAVs** (README) |
| Temas | implementado, inclusive designer para administradores |
| Específico do Banjo-Tooie (`58410955`) | **nada** no código; o funcionamento seria o genérico |

## 8. Serviços externos

| Serviço | Endereço | Uso | Obrigatório? |
|---|---|---|---|
| RexLiveless | `https://rexliveless.xyz` (`server_backend.cpp:36`; trocável por `REXLIVELESS_SERVER`) | conta, sync, amigos, mensagens, notificações, presença, conquistas, gamerpics, temas, títulos, estatísticas, sessões, storage — rotas `/api/account/{create,login,logout}`, `/api/sync`, `/api/profile{,/photo,/game-gamerpic}`, `/api/friends/{request,answer,remove}`, `/api/invites`, `/api/notifications/{read,dismiss}`, `/api/messages{,/read}`, `/api/achievements`, `/api/gamerpics{,/…}`, `/api/gamerpic-catalog{,/…}`, `/api/themes{,/…}`, `/api/titles{,/…}`, `/api/users/…`, `/api/leaderboards/{read,write}`, `/api/sessions{,/…,/…/qos}`, `/api/storage/{file,enumerate}` | só para as funções online |
| Relay UDP | o mesmo servidor (`net.cpp:550-620`) | tráfego de rede do **título** quando não há caminho direto | não para o Banjo (não usa NetDll) |
| xboxgamer.pics | CDN do arquivo de gamerpics (`server_backend.cpp:857`; redirecionamentos em `http.cpp:427-460`) | "Gamerpic Database" | não |

Variáveis de ambiente: `REXLIVELESS_SERVER`, `REXLIVELESS_MOCK`, `REXGLUE_GUIDE_DATA`,
`REXLIVELESS_FORCE_RELAY` (README, "Runtime settings").

## 9. Integração preexistente no projeto local

Busca (2026-11-28) em todo `app/` (fora `_audit/out/m00b/` e `generated/`) por `rexliveless`,
`rexglue_guide`, `REXLIVELESS`, `GuideDialog` (sem diferenciar maiúsculas), mais `git log --all` e
`git branch -a` do projeto e do SDK por "liveless"/"guide", e o projeto irmão (fora do repositório) por
`rexliveless`/`rexglue_guide`:

| Onde | Achado |
|---|---|
| Código-fonte, CMake, `pc_hooks.toml`, `.gitmodules`, SDK | **nada** |
| Commits/branches | só a branch de backup `backup/pre-rexliveless-20261127-000849` (checkpoint, sem código) |
| Hooks `__imp__Xam*` no código do host | nenhum (`grep "REX_FUNC(__imp__"` em `banjotooie-recomp/src`: zero) |
| Documentos | `docs/MISSAO_00_AUDITORIA.md`, `docs/rexliveless/*`, relatórios da Missão 00 em `_audit/` (só citam a pasta/checkpoint) |
| Builds em `out/` | nenhum artefato com esses nomes |
| Projeto irmão | nenhuma ocorrência |
| cvar `xlive_web_enabled` no SDK | não existe (o SDK local não tem cliente LIVE web próprio) |

**Classificação: `NOT_STARTED`.** Não há trabalho aproveitável além do checkpoint e desta auditoria.

## 10. Conclusões, riscos e NOT_VERIFIED

- Revisão para integrar: **`ded903c`** (`SDK_COMPATIBILITY.md` §1). PR8/`masterspike52` = SDK novo, não serve.
- O RexLiveless é genérico: no Banjo, o que efetivamente muda é identidade/sign-in, classificações,
  conquistas (com adaptador) e o próprio Guide; rede de título e sessões ficam sem efeito.
- Riscos principais: licença ausente (bloqueante), `is_creator` e apagamento de save
  (`PROFILE_XUID_SAVES.md` §3), leitura síncrona de estatísticas, token em texto puro, dependência de
  serviço de terceiros sem termos publicados.
- NOT_VERIFIED: compilação real; execução; termos do servidor; origem de `Jlnrtht.jpeg`; reação do jogo a
  `XN_SYS_SIGNINCHANGED` e `kNotifySystemUi`.
