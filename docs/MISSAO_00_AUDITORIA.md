# MISSÃO 00 — Auditoria do estado atual

Projeto: **Banjo-Tooie XBLA PT-BR Recompiled** para **Windows 11 x86-64**.
Objetivo desta missão: **inventariar e estabelecer linha de base SEM implementar funcionalidades.**
Meta de produto (não alterada): preservar o jogo original, visando **4K/60 FPS** no produto final.
Jogo original já traduzido e fornecido legalmente pelo usuário; **nenhum asset proprietário** é distribuído.

Data da auditoria: 2026-11-27. Idioma do relatório: PT-BR. Nada foi implementado nesta missão.

---

## 1. Resumo das alterações (menor alteração necessária)

Esta missão **não altera código-fonte, dados do jogo, `capture/`, `reference/`, nem o original `Banjo Tooie BR`**.
Cria apenas arquivos novos de auditoria dentro de `app/`:

- `app/docs/MISSAO_00_AUDITORIA.md` — este relatório.
- `app/_audit/missao00/` — checkpoint + saídas de verificação desta rodada (não versionado):
  - `HEAD.txt`, `trabalho_sujo.diff`, `untracked.txt`, `build_native.log`, `self_test.json`,
    `self_test.png`, `self_test_ajuda.png`, `self_test_pcmenu.png`, `self_test_pcmenu_jogo.png`,
    `run_selftest.cmd`, diretórios `smoke/`, `m02/`, `selftest_user/`, `selftest_cache/`.
- Ref Git local não destrutiva: `refs/checkpoints/missao-00-auditoria` → `48f1d0934839911e931f11073ce4c0299c3b0340`.
- Builds geram saídas não versionadas dentro de `app/out/` e `app/banjotooie-recomp/generated/` e `app/rexglue-sdk/out/` (já em `.gitignore`).

**Trabalho sujo pré-existente preservado** (não foi tocado nem commitado):
- `app/banjotooie-recomp/src/pc/pc_automation.cpp` (modificado, +21/−7; ajuste de `frame_pacing`; diff salvo em `app/_audit/missao00/trabalho_sujo.diff`).
- `app/docs/rexliveless/` (não rastreado, contém `CHECKPOINT.md`).
- `app/rexglue-sdk`: `M src/ui/presenter.cpp`; submódulos aninhados `m thirdparty/libmspack`, `m thirdparty/o1heap` (symlinks materializados); preservados.

**Jogo original intacto:** `W:\Decomp\Banjo 3\Banjo Tooie BR`, 36 arquivos, 98.010.471 bytes; **36/36 sha256 idênticos antes e depois** de build + smoke + auto-teste + tradução.

---

## 2. Raiz do projeto e artefatos fornecidos (nada presumido)

Caminhos descobertos no disco, não assumidos:

- **Workspace Craft Anything:** `W:\Decomp\Banjo 3`. Aparentemente repo Git vazio na raiz (`No commits yet on master`, sem remoto; `safe.directory` precisou ser passado por comando `-c`, não foi alterado global).
- **Raiz real do projeto (repo Git próprio):** `W:\Decomp\Banjo 3\app`. (`CLAUDE.md`/`AGENTS.md` ausentes.)
- **Projeto irmão (base original, não repo Git):** `W:\Decomp\Banjo` (usado pela camada de PC em rodadas anteriores; não é a raiz desta missão).
- **Jogo original fornecido (somente leitura):** `W:\Decomp\Banjo 3\Banjo Tooie BR` (alvo Craft Anything `t_e231a4f54dba`).
- **Versão global em inglês (somente leitura):** `W:\Decomp\Banjo 3\Banjo-Tooie (World) (XBLA)`.
- **Evidência estática do Craft Anything (não alterar):** `W:\Decomp\Banjo 3\capture`, `reference/`, `checks/`, `inbox/`, `pinned/`, `investigation.cany/`.
- **Understory (memória):** `app/.understory-project-id`, `app/.understory/`; **MCP Understory indisponível** nesta sessão (apenas `craft-anything`, `automation`, `opencode`, `generate_*`). Estado da memória: `BLOCKED_MCP` / `SYNC_PENDING`; nada foi publicado remotamente no Understory.

### 2.1 Inventário do jogo fornecido (`Banjo Tooie BR`, XBLA descompactado, PT-BR)

36 arquivos / 98.010.471 bytes. Conteúdo (sha256 completo em `app/_audit/out/inventory.json` e `app/_audit/missao00/smoke/`):

- `default.xex` (7.413.760 B): **XEX2 PowerPC big-endian, Xbox 360; `Encryption None`, `Compression None`** (imagem já decifrada/descomprimida); base `0x82000000`; entrada `0x825B3AF8`; `media_id 65D27094`; title `58410955`. sha256 `3efca627d60a6425af5c1891e3fe2666bf544b288c3e27e3259fa99ad50c1ee1`. Imagem verificada contra os 113 hashes SHA-1 do próprio cabeçalho. **Não é o XEX de varejo cifrado** (que teria sha256 `4b512ae9…`, mesma imagem interna). Os 49 endereços de `overrides.toml` conferem 49/49. Ghidra 12.1.3 (extensão XEX Loader) decompila (PPC `PowerPC:BE:64:A2ALT-32addr`; ~15.295 funções `.pdata`; 194 imports; xboxkrnl 269 + xam 106).
- `ArcadeInfo.xml` (UTF-16BE; `PublisherName Microsoft`, `TitleName Banjo-Tooie`, `Description ... traduzido ... pt-br`, `StarRating 4`, `LoadOnStartPage=false`).
- `RAWFiles\` (9 arquivos): `db360.cmp`, `db360.textures.cmp`, `banjo2_360.ctl`, `banjo2_360.tbl`, `X360_strings.dat`, `xarialuni.ttf`, `Arcade*.ptc`, `58410955033F0001`, `db360_TexFileList.txt` **ausente (opcional; o jogo tolera)**.
- 24 PNGs XBLA (arte de loja/conquistas/classificação). `RAWFiles\58410955033F0001` é contêiner **PIRS de tema NXE** (35 arquivos PNG/parameters.ini), **não é dado de jogo**.
- **PT-BR está nos dados**, não no XEX: `db360.cmp` + `banjo2_360.tbl` + `X360_strings.dat`. O XEX só tem diálogo de erro fatal EN/DE/FR/ES/IT/JA (sem PT-BR). `xarialuni.ttf` cobre os caracteres acentuados. O jogo original no Xenia mostra **"PRESSIONE START PARA JOGAR"**. Versão global em inglês também roda no mesmo port (só `X360_strings.dat`/`db360.cmp`/`db360.textures.cmp` diferem).

### 2.2 Ferramenta de build (descoberta, não assumida)

- **Ponto de entrada:** `app/tools/build_native.cmd` (= `npm run build`, `package.json` `"build": "tools\\build_native.cmd"`); usa o **gerador já construído** `app/rexglue-sdk/out/win-amd64/rexglue.exe` + `app/banjotooie-recomp/generated/rexglue.cmake`; **não re-roda codegen**. `app/tools/build_port.cmd [all|sdk|codegen|game]` roda **codegen** a partir do `default.xex` do usuário + SDK.
- **Toolchain verificada nesta máquina:** Windows 11 x86-64; Visual Studio **2022 Build Tools** (`C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools`, vcvars64; MSVC 14.4x/14.44; `vswhere`; VS2026 também presente mas o script usa VS2022 BT); **Clang 19.1.5** (`...\VS\Tools\Llvm\x64\bin`, saída Clang 19.1.5) + **clang 22.1.8** em `C:\msys64\clang64\bin`; **CMake 4.4.0-rc3** (`C:\Program Files\CMake`); **Ninja 1.13.x** (`C:\msys64\clang64\bin\ninja.exe`, fora do PATH); **Windows SDK 10.0.22621/26100**; **Python 3.15.2**; **Git 2.56.1**; **Java 21**; **`powershell` 5.1** (não `pwsh`); **`vulkan-1.dll`** presente; **D3D12** (`D3D12=ON`, `Vulkan=OFF`, `FidelityFX=OFF`, `Tracy=OFF`, `march=x86-64-v3`, `C++23`); GPU **RTX 5080** + monitor **3840x2160@60 Hz**; **Xenia Canary** em `W:\Emulador\Xbox360\Emulators\Xenia Canary` (não usado pelo port; só referência; original não é executado por esta missão).
- **Não é Unity** (a instrução genérica do harness não se aplica; a pedido da missão/usuário prevalece o stack existente). **Nenhum servidor dev/watcher iniciado.**

---

## 3. Comparação com a base principal (código local vs upstream)

Tudo verificado por Git local + `ls-remote`/`fetch` somente leitura a repositórios públicos; **nada foi mergeado**; trabalho sujo preservado.

### 3.1 Repo `app/`

- **HEAD:** `48f1d0934839911e931f11073ce4c0299c3b0340`, branch `port-pc-4k60`, rastreando `origin/port-pc-4k60`; **0 ahead / 0 behind** `origin/port-pc-4k60`; remoto `origin = https://github.com/yasumitsuru/Banjo-Tooie-XBLA-Recomp.git`. (Snapshot observado 2026-11-27; `git ls-remote origin HEAD` = `48f1d09`.)
- **master local = origin/master = `cbe6da82686a80c455471b8b44ad82a9d11b966b`**; `merge-base(HEAD, master) = cbe6da8`; **47 commits** `master..HEAD`; **0** `HEAD..master`. Outras branches: `missao-01-port-nativo`, `missao-02-traducao`, `backup/pre-rexliveless-…`, tag `checkpoint/pre-rexliveless-20261127-000849`, `launcher-v1.0.0/1`, `v0.1.0/1`. Tag de checkpoint desta rodada: `refs/checkpoints/missao-00-auditoria`.
- **Base principal:** `iron-jay/banjo_tooie_xbla_recomp`, **HEAD `72c23973337398b361272fd4949d6d6274746585` (main)**; app **não** contém esse objeto; comparação feita por `fetch` para ref temporário (removido depois). **Diff `app` vs upstream (`banjotooie-recomp launcher .gitmodules .gitignore`): 78 arquivos, +16.859/−1.333.** app **acrescenta** a camada PC (`src/pc/*`: menu, idioma, saves, achievements, log, crash, display, shaders, settings, userdir, progress, automation, hooks, ingame_menu, state, scripted_input…), `port_diagnostics.*`, `port_test_input.*`, `pc_hooks.toml` (+297), `CMakeLists.txt`, `banjotooie_app.*`, launcher C#/WPF + pacote PT-BR + capturas, ferramentas, `MECHANICS.md`/`mechanics.json`, `_audit`, `docs`; **não remove nada do núcleo da base**. (Esta sessão não re-fetcha a **Missão 04** histórica; ela não faz parte da Missão 00.)

### 3.2 Submódulo `app/rexglue-sdk`

- **ReXGlue SDK**, runtime `rexruntime.dll` + gerador `rexglue`. **HEAD `1830775575317a887f360fc026c1a399e10ace72`**, branch `ptbr-port-banjo3`. Remotos: `origin = iron-jay/rexglue-sdk` (**base pública `035aa253bdf8ad5bbf419b5b150a7be35189bf4f`**) + `banjo = yasumitsuru/Banjo-Tooie-XBLA-Recomp-rexglue-sdk` (fork **privado**; README sugere fallback público `iron-jay/rexglue-sdk@035aa25` **sem** as correções do port, ex. logo XBLA). **+16 commits** sobre `035aa25` (incl. `88a105a host_vsync`, `ptbr-port-banjo3`); upstream `rexglue/rexglue-sdk` HEAD `ebac1cf…`; SDK versão `0.8.0.0-dev`. Submódulos aninhados `libmspack`, `o1heap` sujos (symlinks materializados por `tools/materialize_symlinks.py`); `M src/ui/presenter.cpp`. Licença **BSD-3-Clause**. `.gitmodules` `ignore=dirty`, `branch=ptbr-port-banjo3`.
- **app/rexglue-sdk = ponte gráfica:** `rexgpu*.dll`, **D3D12** (Windows), Vulkan opcional/desligado, `presenter.cpp`, `video_mode_util`, `rex_app`, FXAA/MSAA/anisotrópico, FSR/CAS (FidelityFX **OFF** neste build), resolução informada ao jogo `640–4099`/presets `720p/1080p/1440p/4k`, `resolution_scale 1–8×`, `host_present_fps_cap`, `host_vsync`, F3 estatísticas/`perf_log_csv`, **F4 menu técnico (não é menu START de jogo)**, **áudio** (`XAudio2`→SDL/`dummy`, 48 kHz), **entrada** (`rexhid`, **SDL3** + **XInput**, teclado, remap, deadzone, vibração; `Esc=START` opcional), **kernel/XAM shims**, **filesystem somente-leitura** da pasta do jogo, **licença completa forçada**, `rex*` (rexapp/rexbase/rexkernel/rexxam/rexxbdm/rexfilesystem/rexppc/rexcrashreporter/sentry…). 

### 3.3 Fontes de consulta (compatibilidade verificada; nada adaptado nesta missão)

| Fonte | Situação real |
|---|---|
| `iron-jay/banjo_tooie_xbla_recomp` | **Base principal.** main `72c2397`; sem `LICENSE` declarada (uso pessoal); submódulo SDK fork; harness `banjotooie_app.h` não personaliza nada. **Compatível** (app = +47 commits). |
| `rexglue/rexglue-sdk` | Runtime/recompilador Xenia-derivado; `rexglue-sdk` submódulo `iron-jay` + fork; base pública `035aa25`. BSD-3. **Compatível**; app usa o fork com correções. |
| `iron-jay/rexglue-sdk` | `035aa253bdf8ad5bbf419b5b150a7be35189bf4f`. **Base pública de fallback** (sem as +16 do port). |
| `hedge-dev/XenonRecomp` | Recompilador PPC→C++; **"não fornece runtime"**; MMIO não implementado; exceptions não suportadas; requer Clang18+/CMake3.20; intrínsecos x86. **Compatível como referência**; **não substitui ReXGlue**. |
| `sonicnext-dev/XenonRecomp` | Fork de XenonRecomp (mesmo aviso sem runtime). **Referência.** |
| `testdriveupgrade/XenonRecompUnlimited` | Fork experimental p/ TDU engine; **x86-only**; mesmo aviso sem runtime; sugere `xextool`/XGDTool (**não contornar criptografia**). **Referência.** |
| `robertoaraujo77/MC_LA_Recompiled` | Outro jogo (Midnight Club LA) sobre **ReXGlue**; PT-BR + ultrawide + **FSR4** + FrameGen + launcher; **GPL-3.0-or-later**; **origem do launcher** deste port. **Referência de produto**; licença mais estrita. |
| **Licença deste projeto** | `app/launcher` GPL-3.0-or-later; `rexglue-sdk` BSD-3; **base `banjo_tooie_xbla_recomp` sem licença declarada → uso pessoal**; **nenhum asset de jogo no repo; jogo é de Microsoft/Rare**. |

(Conectividade `git ls-remote` verificada em 2026-11-27; **não** se alega revisão mais nova que `72c2397`/`035aa25`/`ebac1cf…`. Não foi feito `git clone` recursivo novo nem merge.)

---

## 4. Mapa de módulos

```
W:\Decomp\Banjo 3                       (workspace Craft Anything; repo vazio; evidência read-only)
├── app                                  (RAIZ REAL; repo Git; branch port-pc-4k60; remoto yasumitsuru/...)
│   ├── banjotooie-recomp/               (PROJETO DO JOGO — recompilação)
│   │   ├── banjotooie_manifest.toml      (manifesto rexglue; game_root; XEX)
│   │   ├── overrides.toml                (+setjmp/longjmp, tail-calls, ptrs; 49 conferidos; +0x822479EC)
│   │   ├── pc_hooks.toml                 (ganchos da camada de PC; ~33; conferidos vs MECHANICS; gera mechanics_values.h)
│   │   ├── generated/                    (CÓDIGO RECOMPILADO PPC→C++ por `rexglue codegen`; NÃO versionado; 50 arq; ~21.874 `sub_XXXXXXXX` + PPCFuncMappings; RECRIADO do XEX do usuário)
│   │   ├── CMakeLists.txt
│   │   └── src/
│   │       ├── banjotooie_app.*          (harness ReXGlue; preflight; boot_report; video; game_data_root; somente-leitura; licença; `--*`; pc_video; PcMenu)
│   │       ├── main.cpp
│   │       ├── port_diagnostics.*        (relatórios, crash, logs)
│   │       ├── port_test_input.*         (controle virtual para testes)
│   │       └── pc/                       (CAMADA DE PC — melhorias; nada removido do original)
│   │           ├── pc_hooks.*            (ganchos C++ chamados do código recompilado; DrawDistance; FrameStep; PresentInterval; Pause*; lang; saves…)
│   │           ├── pc_menu.* / pc_ingame_menu.*  (menu START→AJUDA E OPÇÕES→CONFIGURAÇÕES DE PC; página 7; F1; opções; idiomas)
│   │           ├── pc_settings.* / pc_state.h / pc_display.* / pc_shaders.*  (opções persistidas; vídeo; shaders)
│   │           ├── pc_lang.*             (PT-BR; idioma; 0x822E9C28/0x822E9C90; bloco 0; `user_language`)
│   │           ├── pc_saves.* / pc_save_format.* / pc_progress.*  (saves formato original; backups; restauração; progresso)
│   │           ├── pc_userdir.*          (saves/opções/cache/user_data_root; nunca escreve no jogo)
│   │           ├── pc_achievements.*     (conquistas PT-BR)
│   │           ├── pc_log.* / pc_crash.* (registro de sessão; minidump; relatório de falhas)
│   │           ├── pc_automation.*       (--self-test; --screenshot; sondas; frame pacing; métricas; **modificado no disco** p/ frame_pacing)
│   │           ├── scripted_input.*      (entrada roteirizada para testes)
│   │           └── png_write.h
│   ├── rexglue-sdk/                     (SUBMÓDULO ReXGlue; rexruntime + rexglue codegen + PONTE GRÁFICA/ENTRADA/ÁUDIO/KERNEL)
│   │   ├── src/ (cpu/recomp; kernel; xam; filesystem; input/xinput+sdl3; apu; ui; gpu/d3d12; presenter; rex_app; crash)
│   │   ├── cmake; thirdparty/ (libmspack, o1heap, FidelityFX, SDL3…; submódulos aninhados)
│   │   └── out/win-amd64/rexglue.exe + rexruntime.dll (saídas; não versionadas)
│   ├── launcher/                        (LAUNCHER PORTÁTIL C#5/WPF; PT-BR/EN; conferir pasta; PREPARAR MEU JOGO; JOGAR; saves dados\; VC++; .NET4; GPL-3.0; pacote/LEIA-ME; capturas; NÃO proprietário)
│   ├── Seletor/                         (version_selector; escolhe versão PT-BR/global; não versionado `Seletor/` no gitignore mas fonte `tools/version_selector.cpp`; saída app/Seletor)
│   ├── tools/                           (BUILD/TESTE: build_native.cmd [=npm run build]; build_port.cmd [sdk|codegen|game]; build_launcher.*; gen_mechanics_header.py; materialize_symlinks.py; smoke_port.ps1; test_traducao.ps1; test_saves.py; test_display_modes.py; testar_launcher.py; m02/…; m04/…; check/…; native_launcher.cpp)
│   ├── _audit/                          (análise do XEX original; verify_baseline.py; inventory; patches Xenia ref; saídas; parte ignorada no Git; **nada proprietário commitado**)
│   ├── docs/                            (MISSÃO/AUDITORIA/PLANO/CHECKPOINT; README; licenças; este relatório)
│   ├── app/out/ (native; launcher; portable; sdk; cache)   (saídas; gitignore)
│   ├── mechanics.json + MECHANICS.md    (NÚMEROS/fórmulas/endereços do XEX; pc; consumido p/ mechanics_values.h; version 1; ~72 valores)
│   ├── CREDITS.md + README.md           (licenças; "não contém nenhum arquivo do jogo"; linha obrigatória de uso privado; assets originais usados listados; **nada proprietário no repo**)
│   └── package.json                     (só adaptador `npm run build`; sem JS runtime/deps)
├── Banjo Tooie BR/                      (JOGO ORIGINAL PT-BR; somente leitura; nunca alterado; **não commitado**)
└── Banjo-Tooie (World) (XBLA)/          (JOGO ORIGINAL GLOBAL EN; somente leitura; opcional; **não commitado**)
```

**Código executável:** original `default.xex` (PPC XBLA) → **código recompilado** `generated/*.cpp` + `sub_*` + `PPCFuncMappings` + ganchos `PcHook_*` + `overrides`; `rexruntime.dll`; `banjotooie.exe`; launcher; Seletor. **Ponte gráfica:** `rexglue-sdk` `gpu`/D3D12/`presenter` + `pc_display/pc_shaders` + `rex_app`. **Testes:** `tools/` + `_audit/` + `--self-test/--screenshot/--preflight/--port_test_*` + `REXGLUE_BUILD_TESTS=OFF`. **Lacunas:** ver §6 e §8 (ritmo sustentado 60 não reprovado mas não 100% medido em todo conteúdo; controle físico não testado; cobertura total PT-BR não 100%; comparação runtime 1:1 de todas as mecânicas incompleta; SDK fork privado; sem licença na base; fidelidade de áudio/XMA pendente; etc.).

---

## 5. Verificações não destrutivas executadas (comandos reais + evidência)

Ambiente: Windows PowerShell 5.1; comandos abaixo rodados de verdade; **nada escrito fora de `app/`**; **nada escrito em `Banjo Tooie BR/`, `capture/`, `reference/`**; sem ação manual; janela em segundo plano; originais reconferidos 36/36. `safe.directory` passado por `-c` por comando (não alterado). Nada removido; `git update-ref`/`fetch` adicionais limpos. **Não foi executado `git push` nesta parte** (sincronização GitHub tratada à parte, §9).

### 5.1 Inventário / disco / Git

```
Get-ChildItem -Force "W:\Decomp\Banjo 3" | ...
Get-ChildItem -Force "W:\Decomp\Banjo 3\app" | ...
git -c safe.directory=... rev-parse --show-toplevel
git -c safe.directory=... status --short --branch
git -c safe.directory=... remote -v
git -c safe.directory=... log --oneline -15 ; branch -a ; tag -l
git -c safe.directory=... rev-list --count master..HEAD ; HEAD..master ; origin/port-pc-4k60..HEAD ...
git -c safe.directory=... rev-parse master origin/master origin/port-pc-4k60 HEAD
git -c safe.directory=... merge-base HEAD master
git -c safe.directory=... diff ; diff --stat  (trabalho sujo preservado; salvo em app/_audit/missao00/trabalho_sujo.diff)
git -c safe.directory=... ls-files --others --exclude-standard
git -c safe.directory=... -C app/rexglue-sdk rev-parse HEAD ; status ; remote -v
git -c safe.directory=... ls-remote origin HEAD
git ls-remote https://github.com/iron-jay/banjo_tooie_xbla_recomp.git          → 72c2397… (main)
git ls-remote https://github.com/rexglue/rexglue-sdk.git HEAD                  → ebac1cf…
git ls-remote https://github.com/iron-jay/rexglue-sdk.git HEAD                 → 035aa253…
git ls-remote https://github.com/hedge-dev/XenonRecomp.git HEAD                → ddd128b…
git ls-remote https://github.com/sonicnext-dev/XenonRecomp.git HEAD            → 1f79a2d…
git ls-remote https://github.com/testdriveupgrade/XenonRecompUnlimited.git HEAD→ be92e99…
git ls-remote https://github.com/robertoaraujo77/MC_LA_Recompiled.git HEAD     → f55569b…
git -c safe.directory=... fetch https://github.com/iron-jay/banjo_tooie_xbla_recomp.git main:refs/audit/upstream-main   (temp; removido)
git -c safe.directory=... diff --stat refs/audit/upstream-main -- banjotooie-recomp launcher .gitmodules .gitignore   → 78 files +16859/−1333
(Get-ChildItem "W:\Decomp\Banjo 3\Banjo Tooie BR" -Recurse -File).Count = 36 ; bytes=98010471
```
Evidência Craft Anything: `ev_9c6a40e45e9bf92f8f3fb56f644cac19d5fdeeb2fca8e878ffc7afd1c14a0caf`, `ev_5e9fc3b7…`, `ev_4d54302b…`, `ev_8c761c8e…`, `ev_2154213148cf62581255c094353189d23349278dc4fc63a2e386114197788772`, `ev_f0afbe6e…`, `ev_4be9d530…`, `ev_4b32…`. Originals intactos: verificado por sha256 antes/depois (36/36) e por `app/_audit/verify_baseline.py`.

**Checkpoint/rollback:** ref `refs/checkpoints/missao-00-auditoria`→`48f1d09`; `app/_audit/missao00/trabalho_sujo.diff`; `app/_audit/missao00/untracked.txt`; `app/_audit/missao00/HEAD.txt`. **Rollback seguro:** não há alteração de código a reverter; originals nunca escritos; saídas `out/`,`generated/`,`rexglue-sdk/out/`,`app/_audit/missao00/`,`app/docs/MISSAO_00_AUDITORIA.md` podem ser apagadas sem afetar a árvore original; `git -c safe.directory=… reset --hard refs/checkpoints/missao-00-auditoria` **não foi executado** e não é necessário; trabalho sujo pré-existente **não** foi stashado. (Missão exige checkpoint **ou** plano; ambos registrados.)

### 5.2 Toolchain / dependências

```
Test-Path VS2022BT vcvars64.bat ; clang.exe ; clang++.exe ; cmake.exe ; ninja.exe  → True
python --version → 3.15.2 ; cmake --version → 4.4.0-rc3 ; git --version → 2.56.1.windows.1 ; java -version → 21
ninja (no PATH) → não encontrado (script usa caminho completo)
pwsh → ausente ; powershell → 5.1
Test-Path vulkan-1.dll → presente ; GPU RTX 5080 ; monitor 3840x2160@60
tools/check_tools (histórico) + leitura dos scripts. 
```
Build exige **gerados já existentes** (`app/banjotooie-recomp/generated/rexglue.cmake`) para `build_native.cmd`; `build_port.cmd codegen` recria a partir do `default.xex` do usuário. **Sem assets proprietários no repo.**

### 5.3 Build existente (não destrutivo; exit 0)

```
cmd /c "tools\build_native.cmd" > app\_audit\missao00\build_native.log 2>&1     (cwd app/)
→ EXIT=0
```
Log `app/_audit/missao00/build_native.log`; evidência `ev_057d5a8894646b313a9f715aa46a1ed29cb58e69168c7c9abc1bc8256ed1d332`, `ev_8c761c8ebe8c5aefd491ffda929e9009db7baf925b748854af248f4655e21e99`. **`mechanics_values.h` inalterado (17 pares K-60, frame step=2; hooks conferidos em `pc_hooks.toml`)**. CMake Ninja + Clang 19.1.5 + MSVC; `REXGLUE_ENABLE_TRACY=OFF`; `REXGLUE_BUILD_TESTS=OFF`; `REXSDK_DIR=app/rexglue-sdk`; `D3D12=ON Vulkan=OFF`. **Artefatos:** `app/out/native/banjotooie.exe` (32.788.480 B) + `app/out/native/rexruntime.dll` + `app/rexglue-sdk/out/win-amd64/rexruntime.dll`; `app/out/launcher/Banjo-Tooie PT-BR Recompiled.exe` (281.088 B); `app/out/portable/Banjo-Tooie-PT-BR-Recompiled*` + ZIP 1.0.1; `app/Seletor`. **Avisos não fatais:** `rex_version` fallback `0.8.0.0-dev.unknown`; LibUSB ausente; CRLF em `pc_automation.cpp`. (`npm run build` → mesmo; `powershell` p/ launcher.)

### 5.4 Smoke test real (não destrutivo; PASS 8/8)

```
powershell -NoProfile -ExecutionPolicy Bypass -File tools\smoke_port.ps1
  -GameDir "W:\Decomp\Banjo 3\Banjo Tooie BR"
  -Exe "W:\Decomp\Banjo 3\app\out\native\banjotooie.exe"
  -OutDir "W:\Decomp\Banjo 3\app\_audit\missao00\smoke" -ShotSeconds 75
→ RESULTADO: PASS
```
`app/_audit/missao00/smoke/smoke_result.json`; evidência `ev_0f2d2cdf2daaf0c60344e388211a471409823a1286f586584714be55ab1c930b`, `ev_398094b3576ff8183cc87faa4cc47cd4c91d5acf45972d9b9da8c9fad2956e10`. Steps: **hashes_antes 36/36; preflight_pasta_real código 0; preflight_arquivo_faltando código 2 + `RAWFiles\db360.cmp`; preflight_sem_pasta código 3; jogo_inicia_e_apresenta_quadros código 0, 3816 quadros, 78 s, etapas `environment>preflight_ok>logging>presentation_setup>window_open>xex_loaded>module_launched>first_guest_frame>exit_requested>guest_thread_exit>shutdown`; captura_png 3840x2160 não-vazia (brilho 41.9, pixels 75.4%); falha_provocada_gera_minidump 0xE0425442 + `.dmp` + relatório; hashes_depois 36/36.** Janela atrás sem foco; user_data/cache isolados. **Nota honesta:** `fps(ultimo s)=29,75` no modo de captura nesta rodada — **não** é prova de ritmo sustentado; ver §5.5. **Jogabilidade completa não é declarada provada por este smoke.**

### 5.5 Auto-teste embutido real (não destrutivo; 10/10)

```
app\out\native\banjotooie.exe --game_data_root "W:\Decomp\Banjo 3\Banjo Tooie BR"
  --user_data_root app\_audit\missao00\selftest_user --cache_path app\_audit\missao00\selftest_cache
  --audio_mute --self-test app\_audit\missao00\self_test.json     (SEM --screenshot; combinar quebra ao sair)
→ EXIT=0 ; app/_audit/missao00/self_test.json
```
Evidência `ev_d3cbfbcfe06abce2185e31cf53227465c331f3a03411c0e3f961c69cda205fc6`, `ev_154938e0…`. **10/10:**
- `boot` 121 quadros em 2,1 s; `passo de quadros=2`.
- `render` imagem **2560x1440** com conteúdo.
- `navigate` título→JOGAR→JOGO 1→cenas puladas; jogo livre.
- `move` andou **719,8** un.; `act` pulo A **+112,3** un. (altura −384,7→−272,3).
- `fps` **59,6/s** apresentados e **59,6/s** lógica em 5 s; alvo 60; jogo livre.
- `frame_pacing` **59,6/s** (alvo 60); **frametime 16,78 ms ± 1,71 ms; máx 33,0 ms**; redesenhos-UI descartados; 0 quadros repetidos. (Máx 33,0 ms → nem todo quadro ≤16,7 ms; ritmo **marginal**, não prova 4K sustentado em todo conteúdo.)
- `hud` tela de status; barra de favos; ovos/penas; `tracker` Jinjos 0/45; Jiggies 0/90; Favos; Glowbos; Cheato; Notas 0/900; Jiggy +1 desfeito.
- `pcmenu` pausa **5 entradas** (CLASSIFICAÇÕES ausente; SAIR DO JOGO último); AJUDA E OPÇÕES **4**; **CONFIGURAÇÕES DE PC último (ícone 13 Kazooie)**; página **7** (5 seções GRÁFICOS/JOGO; 10 linhas); CONTADOR DE FPS toggled; B volta; F1 só com `--self-test-f1` (não testado aqui); **strings PT-BR com acentos**.
- **Saves:** no perfil isolado `app/_audit/missao00/selftest_user`, jogo criou **save real + 3 backups** (`58410955/00000001`, `BanjoSave.bin`, `savegame.dat`, `backups/`). **Original não tocado; 36/36.**
(Histórico não remedido aqui: rodadas anteriores registraram 4K 3840x2160 + 59,8/60,0 + frametime 16,70±1,25; `frame_pacing` ajustado no disco; ver `docs/AUDITORIA-MISSAO-00-ATUAL-2026-11-11.md`, `docs/PLANO.md`, e `app/_audit`.)

### 5.6 Regressão PT-BR real (não destrutiva; PASS)

```
powershell -NoProfile -ExecutionPolicy Bypass -File tools\test_traducao.ps1
  -GameDir "W:\Decomp\Banjo 3\Banjo Tooie BR" -Exe ...\app\out\native\banjotooie.exe
  -OutDir "W:\Decomp\Banjo 3\app\_audit\missao00\m02"
→ RESULTADO: PASS
```
Evidência `ev_c180cacc82e0fdbebe797c739f75eb4dd25fde3862037761e3362f672b255b1f`, `ev_3a4cc52ea54d01a84c11e2033340ec7f0a374ed3b3e3871cdeb8c46b0ad0b3a6`, `ev_2b042e5f07d657e356789d28de4733c6ed2a37edb63f21298790a81cf9321d3c`, `ev_d40c238456b7c7464965d23fc5a38fe45fbd0b60fc8def72ae4874305801f8dc`. **1 inspeção estática 17 PASS/0 FAIL/3 PENDENTE; 2 memória+rastro 29/0/0; 3 menus+START+CONFIGURAÇÕES controle virtual; 4 seleção+diálogo; 4b pausa START + VER TOTAIS + AJUDA E OPÇÕES + Xbox LIVE + SAIR DO JOGO + Bottles; 5 regressão visual 15/15 (título, copyright, menu_principal_recomp, ajuda_e_opcoes, configuracoes, selecao, dialogo_intro_1/2, pausa, pausa_ver_totais, pausa_ajuda_e_opcoes, mensagem_xbox_live(_fim), pausa_sair_do_jogo, dialogo_bottles; IoU≥0,75); 6 36/36 sha256.** **PENDENTE** declarados não reprovam. **Cobertura total PT-BR de toda a campanha não é 100% verificada nesta missão.**

### 5.7 O que NÃO foi executado / limites

- **Jogo ORIGINAL no Xenia não executado por esta missão** (não exigido; Xenia só referência). **Jogabilidade completa do port não é declarada provada**; testes automatizados provam boot/render/navegação/movimento/ação/HUD/menu/PT-BR/saves nos casos acima.
- **Controle físico (gamepad real) não testado** nesta sessão (entrada **virtual** testada; código SDL3+XInput presente). `--self-test-f1` e combinação `--screenshot`+`--self-test` **não** usados (a combinação quebra ao sair, por design/limitação conhecida).
- **Ritmo sustentado 4K/60 em todo conteúdo**, estatísticas 3×3, troca de resolução em jogo, reinício, persistência longa, entrada após trocas, captura/apresentação estendida **não** remedidos aqui (ver histórico `PENDENTE`/`BLOQUEADO`; Missão 03 separada, não reaberta).
- **Comparação runtime 1:1 de todas as mecânicas** (`mechanics.json` ~72 valores com fonte; `MECHANICS.md`) **incompleta**; literal `mechanics.json` não garante uso runtime.
- **Nenhuma operação Git remota nesta parte; nada mergeado; nada removido; trabalho sujo preservado; originals read-only.**

---

## 6. Matriz de requisitos (presença/ausência + bloqueios)

Status ∈ **IMPLEMENTADO / PARCIAL / PENDENTE / BLOQUEADO**. "IMPLEMENTADO" = presente no código + evidência automatizada desta/base; **não** = todo conteúdo validado em jogo; "PARCIAL" = implementado com lacuna; "PENDENTE" = não implementado ou não verificável aqui; "BLOQUEADO" = impedido por dependência/limitação. Sem jogabilidade provada sem execução real (executada: smoke 8/8 + self-test 10/10 + PT-BR PASS; **não** campanha completa).

| Requisito | Status | Evidência / onde | Lacuna / bloqueio |
|---|---|---|---|
| **Windows 11 x86-64** | IMPLEMENTADO | build Ninja+Clang19/MSVC; `D3D12=ON Vulkan=OFF`; `march=x86-64-v3`; `banjotooie.exe` x86-64 (Craft `core_target_triage`); launcher x64; `rexruntime.dll`. `CMAKE_*` VS2022 BT. | D3D12 GPU exigida; **não** Windows ARM; **não** Linux/macOS nesta build. |
| **4K (3840×2160)** | IMPLEMENTADO | `resolution=4k`, `resolution_scale 1–8×`, `4k`=3840x2160 (limit 640–4095); preset `4K máximo`/`resolution=4k`+`internal_scale=3`; **captura 3840x2160 não-vazia** (smoke); self-test 4K histórico + render 2560x1440 nesta rodada; monitor 4K@60; FSR/CAS opcionais. | Qualidade por cena; **FSR/FidelityFX OFF** neste build; nem todo conteúdo 4K remedido. |
| **60 FPS** | IMPLEMENTADO + PARCIAL | `fps60`, `lock60`, `scenes60`, passo de quadro **2→1** (`0x82276E34`), `PresentInterval`, `StepFor60`, **17 constantes K-60**, `host_present_fps_cap`, `host_vsync`, `mechanics_values.h` (17 pares K-60; frame step=2); self-test `fps` **59,6/s** + `frame_pacing` **59,6±1,71 ms** (máx 33,0); `lock60`; launcher. | **Ritmo sustentado 60 em 4K todo conteúdo não reprovado em todos os casos**; máx 33,0 ms; smoke captura `fps=29,75`; **não** prova em todo conteúdo; frame pacing marginal; `REXGLUE_ENABLE_TRACY=OFF`. Original era **30 FPS** (intervalo 2). |
| **4K/60 (combinado, meta produto)** | PARCIAL | 4K implementado + observado; 60 implementado + ~59,6 observado; `4K máximo` preset. | ritmo sustentado 4K/60 **não** 100% reprovado; ver acima; `frame_pacing` histórico `PENDENTE`. |
| **Menu START** | IMPLEMENTADO | Original **"PRESSIONE START PARA JOGAR"** + pausa **START**; camada PC **CONFIGURAÇÕES DE PC** (START→AJUDA E OPÇÕES→…; `PcHook_Pause*`; página 7; **F1**; `Enter=START`; `Esc=START` opcional); **CLASSIFICAÇÕES** não registrado em título; self-test `pcmenu`; PT-BR test `pausa`; `PcHook_PauseMenuBuilt`. | controle **físico** não testado; F1 só com `--self-test-f1` nesta rodada; defeito visual histórico sobreposição resolvido. |
| **PT-BR (português do Brasil)** | IMPLEMENTADO | tradução nos **dados** (`db360.cmp`,`banjotooie_360.tbl`,`X360_strings.dat`; `xarialuni.ttf`; `pc_lang`; `user_language`→bloco 0; idioma original preservado; **XEX intacto**); **Missão 02**; test_traducao PASS **15/15** + estático 17/0/3 + memória 29 + menus/diálogos/sistema; self-test strings PT-BR; `X360_strings` PT-BR; launcher PT-BR; conquistas PT-BR; `ArcadeInfo` pt-br; **não se altera dado**. | **cobertura total campanha não 100% verificada**; HUD/fases/glifos raros/texto em texturas históricos `PENDENTE`; `user_language` não-1 pode tirar PT-BR; versão global EN também roda; `db360_TexFileList.txt` opcional. |
| **Draw distance (distância de desenho)** | IMPLEMENTADO | `PcHook_DrawDistance` (`pc_hooks.toml`); **Original / Longe / Total**; `SkipRangeCheck`; faixa `(x&0x3FFFFFFF)<<2`; presets `Original/Longe`; per-mapa; pc menu; `draw_distance`. | **validação por cena/mundo** pendente; nada removido do original; pode afetar perf/artefatos; não medido nesta missão. |
| **Gamepad (controle)** | PARCIAL | `rexglue-sdk` `rexhid`; **SDL3 + XInput**; teclado opcional; `Esc=START`; remap; deadzone; sensibilidade; **vibração**; `PcMenu`; `port_test_input`/scripted_input **virtual** testado (`test_traducao`, `test_saves`, self-test); `test_display_modes`/`testar_launcher`. | **controle físico real não testado**; mapeamentos por SO; fallback teclado; "CLEAN"... nada; `rexhid-*.dll`. Não BLOQUEADO. |
| **Saves (salvamento)** | IMPLEMENTADO | formato **original**; `pc_saves`; `pc_save_format`; `pc_progress`; **backups automáticos** + restauração; `pc_userdir`/`user_data_root`/`Documentos\My Games\Banjo-Tooie XBLA`; launcher `dados\`; self-test **save + 3 backups** em perfil isolado; `test_saves.py`; `pc_settings.toml`; nunca escreve no jogo; `.gitignore` exclui `savegame.dat*`. | **sustained/longa duração** não testado nesta rodada; versão global nesta rodada não; restauração testada em histórico; `PENDENTE` em profundidade. |
| **QoL (qualidade de vida)** | IMPLEMENTADO | menu PC **F1/START**; idioma; `dialog speed`; pause-on-focus; skip intro; `fps60/lock60`; contador FPS; `perf stats`; `collectibles tracker`; `achievements` PT-BR; `draw distance`; `fullscreen/borderless`; `msaa/fxaa/anisotropic`; remap; mouse; vibração; hotkeys; `host_vsync`; `skip intro`; `crash/logs`; `launcher` PT/EN; `pc_progress`; `pc_settings`. | **matriz QoL completa não medida**; algumas opções não remedidas; defeitos visuais históricos; `F4` técnico ≠ menu START. |
| **Original preservado / sem assets proprietários** | IMPLEMENTADO | `Banjo Tooie BR` somente leitura; `game_data_root` read-only; `36/36 sha256` antes/depois (várias rodadas + esta); `.gitignore` exclui `*.xex/*.cmp/*.ptc/RAWFiles/X360_strings.dat/savegame*`; repo **não contém jogo**; linha obrigatória README; `CREDITS.md`; codegen local; **nada distribuído**. | usuário deve possuir cópia legal; base sem licença → pessoal; launcher GPL. |
| **Construção reproduzível** | IMPLEMENTADO | `build_native.cmd` exit 0; `build_port.cmd` sdk/codegen/game; toolchain fixa; gerados; `gen_mechanics_header`; `materialize_symlinks`; histórico `PASS 723/723`. | SDK fork **privado** (fallback 035aa25 sem correções); `rex_version` fallback; avisos; depende de XEX do usuário; não 100% hermético. |

### Bloqueios técnicos (PENDENTE/BLOQUEADO)

1. **Assets proprietários não incluídos**; requer cópia legal do usuário + `default.xex` + `RAWFiles`; codegen por máquina; **não** distribuir; **não** baixar/decriptar conteúdo pago; `db360_TexFileList.txt` opcional. (Não BLOQUEADO técnico p/ quem tem a cópia.)
2. **Toolchain específica** VS2022 BT MSVC + Clang19 + CMake4.4 + Ninja + Python3 + Windows SDK + **D3D12** + Windows x86-64; `pwsh` ausente (use `powershell`); `ninja` fora do PATH; `safe.directory`; sem isso, build não roda. (Presente aqui.)
3. **`rexglue-sdk` fork privado** + submódulos aninhados sujos + `presenter.cpp` modificado; fallback público `035aa25` **perde** correções; `rex_version` fallback. Pode impedir build limpo por terceiros. **PENDENTE** resolver licença/acesso.
4. **Ritmo 60 sustentado / 4K em todo conteúdo** não reprovado em todos os casos; `frame_pacing` marginal (máx 33,0); smoke captura 29,75; histórico `PENDENTE`; `REXGLUE_ENABLE_TRACY=OFF`; Missão 03 separada. 
5. **Controle físico** não testado; só virtual + código. **PENDENTE** físico.
6. **PT-BR cobertura total** não 100%; `PENDENTE`; **não** retocar dados nesta missão.
7. **Comparação runtime 1:1 mecânicas** incompleta; `mechanics.json` fonte estática. **PENDENTE**.
8. **Áudio fidelidade** XAudio2→SDL/`dummy`; XMA histórico; fallback `dummy` sem dispositivo; `--audio_mute` nos testes. **PENDENTE**.
9. **Saves sustained/versão global** e **restauração** profunda não remedidos nesta rodada. **PENDENTE**.
10. **Conformidade de escrita / artefatos externos do checker** histórica `BLOCKED`; aqui **nada fora `app/`**; mas trabalho sujo pré-existente preservado. **Sem `git push` proprietário**; só sync de código/auditoria (§9).
11. **`--screenshot` + `--self-test`** combinado quebra ao sair (não usar); `--self-test-f1` só manual. **limitação conhecida.**
12. **Missão 00 não implementa**; Missões seguintes (01 nativo, 02 PT-BR, 03 vídeo, 04 câmera…) **não** reabertas; **não continuar por iniciativa.**

---

## 7. Ordem de implementação proposta (NÃO implementada; justificativas)

Missão 00 só **propõe**. Base: port nativo **já** funciona (build+smoke+self-test+PT-BR). Ordem por dependência + risco + evidência; **nada foi alterado**.

1. **Fechar linha de base reproduzível (bloqueante).** Fixar toolchain; resolver `rexglue-sdk` privado vs fallback `035aa25`; submódulos limpos; `rex_version`; **commitar/resolver trabalho sujo** (`pc_automation.cpp`, `presenter.cpp`, `docs/rexliveless`, submódulos); `build_port.cmd all` + `build_native.cmd` limpos. *Por quê:* tudo depende de build reproduzível; hoje depende de gerados + sujo pré-existente.
2. **Licença.** Declarar licença na base; manter `app/launcher` GPL + `rexglue` BSD; **nunca commitar assets proprietários**; `CREDITS`. *Por quê:* base sem licença; distribuição pessoal; pré-condição para compartilhar. (Paralelo a 1.)
3. **Integridade original + segurança de escrita.** Manter `game_data_root` read-only; `user_data_root` isolado; `.gitignore`; reconferência 36/36 em CI. *Já parcial.*
4. **Cobertura de testes automatizados.** `smoke` + `--self-test` + `test_traducao` + `test_saves` + `test_display_modes` em CI; corrigir `--screenshot`+`--self-test`; F1; controle físico. *Antes de mudar features.*
5. **4K.** Validar `resolution=4k` vs `internal_scale=3` por cena; artefatos; FSR/CAS opcional; não quebrar UI. *Depois de 1.*
6. **60 FPS sustentado.** `fps60/lock60`; `StepFor60` + 17 constantes; `frame_pacing` (já ajustado no disco); medir 4K 60 sustentado; `host_vsync`; máx frametime; não quebrar 30-original. *Depois de 5.* (separa **Missão 03**; não nesta.)
7. **PT-BR completo.** Cobertura total; HUD/pausa/fases/sistema; glifos; texto em texturas; `user_language`; não alterar dado original sem evidência. *Já `IMPLEMENTADO` base; aprofundar.* (Missão 02; não reabrir aqui.)
8. **Draw distance.** Validar Original/Longe/Total por mapa/cena; `SkipRangeCheck`; perf. *Depois de 5/6.*
9. **Gamepad físico.** Testar XInput/SDL3 reais; remap; deadzone; vibração; START; `Esc`. *Depois de 4.*
10. **Saves.** Sustained; backups; restauração; versão global; `pc_save_format`; não perder progresso. *Depois de 4.*
11. **QoL.** Matriz QoL; `dialog speed`; `skip intro`; `pause-on-focus`; `fullscreen`; `host_vsync`; `tracker`; `achievements`; `logs`; `launcher`; defeitos visuais. *Depois de 4.*
12. **Áudio.** Fidelidade; XMA; `dummy`; device; `--audio_mute`. *Depois de 4.*
13. **Docs + GitHub sync.** Manter `MECHANICS.md`/`mechanics.json`; `CREDITS`; `README`; `PLANO`; **sincronizar só código/auditoria**; nunca assets. 
14. **Empacotamento final.** `build_native` + portable + launcher + `Seletor`; VC++; `.NET4`; `LEIA-ME`; sem jogo. *Último.*

---

## 8. Riscos

- **Sem licença na base** `banjo_tooie_xbla_recomp` → uso pessoal; launcher GPL-3; `rexglue` BSD-3; **não distribuir**; jogo Microsoft/Rare.
- **Proprietário:** nunca commitar `*.xex/*.cmp/*.ptc/RAWFiles/X360_strings.dat/savegame*`, PNGs de evidência, saves; **não** publicar `_audit` com conteúdo; **não** syncar `Banjo Tooie BR/`.
- **SDK fork privado** + submódulos sujos → build limpo por terceiros pode falhar; fallback `035aa25` incompleto.
- **Trabalho sujo pré-existente** (`pc_automation.cpp`, `presenter.cpp`, `docs/rexliveless`, submódulos) pode ser trabalho do usuário; **não** commitar às cegas; checkpoint salvo.
- **O `app/` repo raiz** vs workspace `W:\Decomp\Banjo 3` vazio vs `W:\Decomp\Banjo` irmão: não confundir raiz; sync só `app/`.
- **`safe.directory`** necessário; não alterar global sem cuidado; **ownership**.
- **60 FPS** original era 30; `StepFor60` + 17 constantes + hooks; **não** quebrar cenas/veículos; frame pacing marginal; `--screenshot`+`--self-test` quebra; `F4` ≠ START.
- **PT-BR** depende de `user_language`=1 + bloco 0 + dados; **não** alterar `default.xex`; XEX original intacto; versão global EN.
- **Áudio/gamepad/saves** não 100%; físico pendente; `dummy`.
- **Craft Anything**: **não** buildar Unity (stack nativo já existe; pedido do usuário prevalece); **não** criar `app/Assets/Scenes` Unity; **não** iniciar dev server; **não** copiar assets proprietários; `--screenshot`/`--self-test` Craft não usados nesta missão; **não** marcar PASS por simulação.
- **Understory/MCP** indisponível; `BLOCKED_MCP`/`SYNC_PENDING`; EXECUTOR; não publicar; não `memory_*`.
- **Git remoto** só por autorização; **não** `git init` automático; **não** `push` proprietário; **não** `fetch/merge` destrutivo; `fetch` temporário limpo.

---

## 9. Sincronização GitHub ("sicroniza com o github")

A pedido do usuário, **além** da auditoria read-only, a **sincronização GitHub** é tratada **separadamente** sobre o **repo `app/`** (não sobre `W:\Decomp\Banjo 3` vazio nem sobre `Banjo Tooie BR`):

- Remoto `origin` = `https://github.com/yasumitsuru/Banjo-Tooie-XBLA-Recomp.git`, branch `port-pc-4k60`. Conectividade `git ls-remote` verificada. **Nenhum asset proprietário é enviado** (`.gitignore`; só `app/`; repo não contém jogo; `_audit` parte ignorada; `docs/evidencias` ignorada; `.understory*` ignorada; `out/`,`generated/`,`Seletor/` ignoradas).
- **Checkpoint local** `refs/checkpoints/missao-00-auditoria`→`48f1d09` criado **antes**; **nada resetado**.
- **Só é commitado** o novo `app/docs/MISSAO_00_AUDITORIA.md` (e nada mais); **trabalho sujo pré-existente NÃO é commitado** por esta missão; `app/_audit/missao00/*` não versionado. `git pull/fetch` só `origin port-pc-4k60`; `git push origin port-pc-4k60`. Resultado real e `git status` **após** na saída do agente (§10). Se o push falhar (auth/rede/remoto à frente), reporta-se `BLOQUEADO`; **não** força `--force`. 
- **Rollback da sync:** `git -c safe.directory=… reset --hard <commit-anterior>` **não executado**; commit auditável; `git revert` se preciso; originais intactos.

---

## 10. Saída obrigatória do agente

- **Resumo das alterações:** ver §1. Nenhuma funcionalidade implementada; nenhuma fonte original alterada; só relatório + artefatos de auditoria + refs; checkpoint; (sync GitHub §9 separada).
- **Arquivos modificados/criados:** `app/docs/MISSAO_00_AUDITORIA.md`; `app/_audit/missao00/*`; `refs/checkpoints/missao-00-auditoria`. **Nenhum arquivo original; nenhum `capture/`,`reference/`,`Banjo Tooie BR`,`Banjo-Tooie (World) (XBLA)`.** **Trabalho sujo pré-existente intacto** (`pc_automation.cpp`,`presenter.cpp`,`docs/rexliveless`,submódulos). (Sync pode adicionar commit do relatório; ver §9.)
- **Comandos/testes executados:** §5. `cmd /c tools\build_native.cmd`; `smoke_port.ps1`; `banjotooie.exe --self-test`; `test_traducao.ps1`; inventário sha256; `git` read-only + checkpoint + fetch temp + `ls-remote`; (`git push` só §9 se executado).
- **Resultados com evidência:** **build EXIT=0**; **smoke PASS 8/8**; **self-test 10/10**; **PT-BR PASS**; **36/36**; **originais intactos**; `mechanics_values.h` inalterado; `D3D12=ON`; `Clang19.1.5`; ~**21.874** recompiladas; `+47` vs master; `+78 vs upstream`; **HEAD `48f1d09`**; evidências `ev_…` + logs em `app/_audit/missao00/`. **Sem jogabilidade completa provada; sem PASS por simulação.**
- **Riscos:** §8. **Pendências/BLOQUEADO:** §6 + §8 + `PENDENTE/BLOQUEADO` histórico; `BLOCKED_MCP`; `SYNC_PENDING`; controle físico; ritmo 4K/60 sustentado; PT-BR total; SDK fork; licença; `--screenshot`+`--self-test`. **Missão 00 não continua para missão seguinte.**
- **Próximos passos:** §7. **Missão seguinte não iniciada.** 
- **Situação da memória (CLAUDE.md/Understory):** `BLOCKED_MCP` (MCP indisponível); `SYNC_PENDING`; `BLOCKED_WRITE` não aplicável aqui (nada escrito fora `app/`); `project_id` `project-42039e52-0c7a-4f45-89f6-fbf393f6e15f` / `app/.understory-project-id`; nada publicado; EXECUTOR. **Não alegar `SYNCED`.**
- **`PASS`/`FAIL`/`BLOQUEADO`/`NOT_RUN`:** build `PASS`; smoke `PASS`; self-test `PASS`; PT-BR `PASS`; originals `PASS`; sustained-4K60 `PENDENTE`; gamepad-físico `NOT_RUN`/`PENDENTE`; `mechanics` comparação runtime `PENDENTE`; GitHub sync ver §9; Understory `BLOCKED_MCP`. **Missão 00 `PASS` sobre auditoria/linha de base (sem implementar).**
