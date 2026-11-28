# BUILD_BASELINE — linha de base de build (Missão 00B, Subagente 01)

Convenção: **FATO** = verificado em arquivo/comando citado; **INFERÊNCIA** = deduzido de fatos; **NOT_VERIFIED** = não verificado.
Todos os caminhos são relativos à raiz do repositório principal (`app/`). Data da análise: 2026-11-27. Documento de análise: nada foi compilado, executado ou alterado nas árvores do projeto e do SDK.

## 1. Escopo e método

- Arquivos lidos: `tools/build_port.cmd`, `tools/build_native.cmd`, `package.json`, `.gitmodules`, `banjotooie-recomp/CMakeLists.txt`, `banjotooie-recomp/CMakePresets.json`, `banjotooie-recomp/generated/rexglue.cmake`, `banjotooie-recomp/banjotooie_manifest.toml`, `rexglue-sdk/CMakeLists.txt`, `rexglue-sdk/.gitmodules`, `rexglue-sdk/cmake/{rex_version,rexglue_helpers}.cmake`, `tools/materialize_symlinks.py`, `out/native/{CMakeCache.txt,build.ninja,CMakeFiles/rules.ninja,CMakeFiles/4.4.0-rc3/*,.ninja_deps}`, `out/sdk/CMakeCache.txt`, logs `_audit/out/m01/*.log` e `_audit/missao00/build_native.log`.
- Comandos executados (todos somente leitura): `git describe/rev-parse/merge-base/for-each-ref/tag/fsck/status/submodule status`, `clang++ --version`, `cmake --version`, `ninja --version`, `python --version`, `rexglue.exe --version` (imprime só a versão e sai).
- Nenhum build, configure, codegen ou execução do jogo.

## 2. Toolchain efetiva (confirmada em `out/native`)

| Item | Valor efetivo | Evidência |
|---|---|---|
| Gerador / make | CMake generator `Ninja`; Ninja **1.13.2** em `C:\msys64\clang64\bin\ninja.exe` (fora do PATH; caminho fixo nos `.cmd`) | `out/native/CMakeCache.txt:176` (`CMAKE_MAKE_PROGRAM`), `ninja --version` |
| CMake | **4.4.0-rc3** (pré-lançamento, `C:\Program Files\CMake\bin`); cache gravado por 4.4.0 | `cmake --version`, `out/native/CMakeFiles/4.4.0-rc3/`, `CMakeCache.txt:929-933` |
| Compilador C/C++ | **Clang 19.1.5** embutido no VS 2022 Build Tools, alvo `x86_64-pc-windows-msvc`, frontend GNU simulando MSVC 19.44 | `CMakeCache.txt:30,62`; `CMakeCXXCompiler.cmake:3-4,20-24`; `clang++ --version` |
| Outro clang presente (não usado) | clang 22.1.8 em `C:\msys64\clang64\bin` (citado em `docs/MISSAO_00_AUDITORIA.md:59`; NOT_VERIFIED por mim) | — |
| MSVC (cabeçalhos/libs) | **14.44.35207** (VS 2022 BuildTools) | `.ninja_deps` (caminhos `MSVC/14.44.35207/include`), `CMakeConfigureLog.yaml` |
| Windows SDK | **10.0.26100.0** (cabeçalhos em `Windows Kits/10/include/10.0.26100.0/{um,shared,ucrt,winrt}`; `rc.exe` 10.0.26100.0). O SDK 10.0.22621.0 também está instalado, mas não é o usado. | `.ninja_deps`; `CMakeCache.txt:241` |
| Linker | `lld-link` via `-fuse-ld=lld`; exe com `-nostartfiles -nostdlib`, `/subsystem:windows`, `/MANIFEST:EMBED` | `CMakeCache.txt:170`; `CMakeFiles/rules.ninja:67-68`; `build.ninja:905+` |
| Runtime C | CRT dinâmico: `-D_DLL -D_MT -Xclang --dependent-lib=msvcrt` | `build.ninja:73-74` |
| Python | **3.15.2** (`C:\Python315`), chamado como `python -I` pelos `.cmd` (precisa estar no PATH) | `python --version`; `tools/build_native.cmd:27`; `tools/build_port.cmd:23,70` |
| Git | 2.56.1.windows.1, `C:/Program Files/Git/cmd/git.exe` | `CMakeCache.txt:419`; `git --version` |
| Tipo de build | `Release` (`-O3 -DNDEBUG`); configurações via `CMAKE_BUILD_TYPE=Release` | `CMakeCache.txt:25,51` |
| Arquitetura | `-march=x86-64-v3` (AVX2/BMI/FMA exigidos do CPU) + `-msse4.1` (adicionado por `rexglue_apply_target_settings`) | `CMakeCache.txt:42,74`; `rexglue_helpers.cmake:31-35` |
| Padrão C++ | `-std=gnu++23` no exe (do `CMAKE_CXX_STANDARD 23` do projeto; `CMAKE_CXX_EXTENSIONS` não é desligado no projeto do jogo, daí `gnu++23`); o SDK usa `CMAKE_CXX_EXTENSIONS OFF` (`rexglue-sdk/CMakeLists.txt:83-85`) | `banjotooie-recomp/CMakeLists.txt:8-9`; `build.ninja:73` |
| Backend gráfico | `REXGLUE_USE_D3D12` ON (padrão no Windows, `rexglue-sdk/CMakeLists.txt:33`), `REXGLUE_USE_VULKAN=OFF` (`CMakeCache.txt:461`); define `-DREX_HAS_D3D12=1` | `build.ninja:60,72` |
| Tracy | `REXGLUE_ENABLE_TRACY=OFF` (`CMakeCache.txt:455`); `REXGLUE_ENABLE_PERF_COUNTERS=ON`, `FIDELITYFX=OFF`, `BUILD_TESTS=OFF`, `SANITIZERS=OFF` | `CMakeCache.txt:443-455` |
| Pasta de saída do SDK | `rexglue-sdk/out/win-amd64/` (`CMAKE_RUNTIME/LIBRARY/ARCHIVE_OUTPUT_DIRECTORY`) | `rexglue-sdk/CMakeLists.txt:172-174` |
| `REXSDK_DIR` | `<app>/rexglue-sdk` (caminho absoluto gravado no cache) | `CMakeCache.txt:464` |
| Idade do cache | `out/native/CMakeCache.txt` de 2026-11-10 04:57; `build.ninja`, `.ninja_deps` e `banjotooie.exe` de 2026-11-27 10:37 (build incremental recente, por quem mediu o frame pacing) | `ls -la` |

Flags observadas no objeto de `src/banjotooie_app.cpp` (`out/native/build.ninja:70-80`):

```
-DREXGLUE_BUILD_CONFIG="Release" -DREX_HAS_D3D12=1 -DSPDLOG_COMPILED_LIB -DSPDLOG_FMT_EXTERNAL
-march=x86-64-v3 -O3 -DNDEBUG -std=gnu++23 -D_DLL -D_MT -Xclang --dependent-lib=msvcrt -msse4.1
-I rexglue-sdk/thirdparty/imgui  -I rexglue-sdk/src  -I out/native/rexglue-sdk/include
-I banjotooie-recomp  -I banjotooie-recomp/src  -I banjotooie-recomp/generated/default
-I rexglue-sdk/include  -I rexglue-sdk/thirdparty/{simde,simde/simde,fmt/include,spdlog/include}
-I out/native/rexglue-sdk/thirdparty/sdl3/include-revision  -I rexglue-sdk/thirdparty/{sdl3/include,dxc/include}
-isystem rexglue-sdk/thirdparty/tomlplusplus/include
```

- FATO (observação): o exe NÃO recebe as opções globais que o SDK define com `add_compile_options` (`-fno-strict-aliasing -ffp-model=strict -fno-char8_t -Wall -Wextra`, `rexglue-sdk/CMakeLists.txt:103-111,193-196`), porque elas são de escopo de diretório do SDK e o projeto do jogo é o diretório pai. Isto vale também para o código gerado. Não foi avaliado se isso importa (NOT_VERIFIED); só fica registrado porque o `-fsyntax-only` da Tarefa 4 usa exatamente as flags do exe.
- FATO: `rexruntime.dll` é ligada com `-shared -fuse-ld=lld -Xlinker /DEF:...\exports.def`, onde o `.def` é produzido por `cmake -E __create_def` a partir dos objetos (`build.ninja`, regra `CXX_SHARED_LIBRARY_LINKER__rexruntime_Release`, linhas ~10953-10975; `PRE_LINK`). Ver SDK_COMPATIBILITY.md §6 (ABI).
- FATO: o exe liga `rexruntime.lib` (import lib), `spdlog.lib`, `fmt.lib`, `SDL3-static.lib` e bibliotecas do sistema (`dbghelp shell32 winmm dxgi bcrypt kernel32 user32 gdi32 imm32 ole32 oleaut32 version uuid advapi32 setupapi hid dinput8 dxguid`), com POST_BUILD que copia `rexruntime.dll` para `out/native/` (`build.ninja:905+`).

## 3. Cadeia de build (scripts, CMake, submódulos)

### 3.1 Duas entradas, três árvores de build

| Entrada | O que faz | Árvore de build | Observações |
|---|---|---|---|
| `package.json` → `npm run build` | só chama `tools\build_native.cmd` (`package.json:6-8`) | — | sem dependências JS |
| `tools/build_native.cmd` | exige `generated/rexglue.cmake` (linha 19); roda `python -I tools/gen_mechanics_header.py` (27); `vcvars64.bat` (30); `cmake -S banjotooie-recomp -B out/native -G Ninja ... -DCMAKE_BUILD_TYPE=Release -DCMAKE_{C,CXX}_FLAGS=-march=x86-64-v3 -DREXGLUE_ENABLE_TRACY=OFF -DREXGLUE_BUILD_TESTS=OFF -DREXSDK_DIR=<app>/rexglue-sdk` (34-44); `--build --target banjotooie banjotooie_craft_launcher banjotooie_seletor --parallel 4` (46); depois `tools/build_launcher.ps1` (51) | `out/native` | **não** recria o gerador `rexglue.exe`, **não** roda codegen, **não** mexe em submódulos nem links simbólicos |
| `tools/build_port.cmd [all\|sdk\|codegen\|game]` | `sdk`: `materialize_symlinks.py` + configure/build do alvo `rexglue` em `out/sdk`; `codegen`: `rexglue.exe --force codegen banjotooie_manifest.toml`; `game`: `gen_mechanics_header.py` + `cmake --preset win-amd64-release` + build do alvo `banjotooie` | `out/sdk`, `banjotooie-recomp/out/build/win-amd64-release` | o `game` do `build_port` usa a árvore de preset, diferente de `out/native` |

- FATO: a pasta `banjotooie-recomp/out/build/win-amd64-release` e `out/sdk` existem no disco (resíduos das Missões 01/02); a árvore viva é `out/native` (`CMakeCache.txt` de 2026-11-10; `out/sdk/CMakeCache.txt` de 2026-11-10 21:22).
- FATO: as três árvores gravam **no mesmo diretório** `rexglue-sdk/out/win-amd64/` (`rexglue-sdk/CMakeLists.txt:172-174`). Logo `rexglue.exe` (hoje de 2026-11-16 21:57, vindo de `out/sdk`) e `rexruntime.dll/.lib` (2026-11-27 10:37, vindos de `out/native`) são produtos de configurações CMake diferentes que dividem as bibliotecas `fmt.lib`, `spdlog.lib`, `SDL3-static.lib`... INFERÊNCIA: risco de objetos/bibliotecas de uma árvore serem sobrescritos por outra com opções distintas (as duas hoje usam as mesmas opções de cache, então não há conflito visível).
- FATO: `.gitmodules` do app declara só `rexglue-sdk` (URL `https://github.com/yasumitsuru/Banjo-Tooie-XBLA-Recomp-rexglue-sdk.git`, branch `ptbr-port-banjo3`, `ignore = dirty`) — `.gitmodules:1-5`. `docs/PUBLICACAO-GITHUB.md:70-72` afirma que o fork do SDK é **privado**.
- FATO: `rexglue-sdk/.gitmodules` declara 22 submódulos aninhados (libmspack, glslang, FFmpeg [fork wmarti, branch `xenia-ffmpeg-canary-full`], tomlplusplus, simde, xxHash, spdlog, fmt, catch2, snappy, utfcpp, volk, vulkan-headers, vulkan-memory-allocator, imgui, spirv-tools, spirv-headers, cli11, o1heap, sdl3 [branch `release-3.4.x`], inja, tracy). Todos os 22 estão com clone **raso** (`git rev-parse --is-shallow-repository` = true). `git submodule status` mostra todos no commit gravado (sem prefixo `+`/`-`).
- FATO: `core.symlinks=false` no app e no SDK. `tools/materialize_symlinks.py` (chamado só por `build_port.cmd sdk`, linha 70) troca os links simbólicos Git (modo 120000) em texto por cópias dos destinos (15 arquivos em `thirdparty/libmspack/cabextract/mspack/` e `CLAUDE.md` do `o1heap`), deixando os submódulos "sujos" (`m thirdparty/libmspack`, `m thirdparty/o1heap`). `build_native.cmd` não chama esse script; só funciona porque a materialização já foi feita antes (`_audit/out/m01/0_symlinks.log`: `links copiados=0 ja_ok=16`).
- FATO: `generated/rexglue.cmake` (gerado pelo codegen) liga `REXSDK_DIR` por `add_subdirectory` (linhas 10-12) ou procura `find_package(rexglue 0.8.1.18 ...)` (linha 17); define o macro `rexglue_setup_target` (45-54: adiciona fontes geradas e `target_link_libraries(... rex::runtime)` + `rexglue_configure_target`). O alvo `banjotooie_codegen` (63-68) usa `$<TARGET_FILE:rex::rexglue>`.
- FATO: `banjotooie-recomp/CMakeLists.txt:96-103` injeta `-I thirdparty/imgui;src;<build>/rexglue-sdk/include` por arquivo (correção local: `imgui.h` não propaga via `rex::runtime` no caminho `REXSDK_DIR`) em `rex_app.cpp`, `windowed_app_main_win.cpp`, `banjotooie_app.cpp`, `pc_menu.cpp`. Qualquer novo `.cpp` do projeto que inclua `imgui.h` ou `rex/ui/imgui_drawer.h` precisará da mesma regra (relevante para o RexLiveless).
- FATO: `banjotooie-recomp/CMakeLists.txt:58-88` chama `git rev-parse` no app e no SDK a cada configure para estampar `PC_GIT_COMMIT/PC_SDK_COMMIT/PC_GIT_STATE` em `pc_log.cpp`; um tree sujo vira "com mudanças não gravadas" (ignora submódulos sujos, `--ignore-submodules=dirty`).

### 3.2 Caminhos fixos que prendem a linha de base a esta máquina (FATO)

`tools/build_port.cmd:24-28` e `tools/build_native.cmd:8-11` fixam: `C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools`, `...\VC\Tools\Llvm\x64\bin`, `C:\Program Files\CMake\bin\cmake.exe`, `C:\msys64\clang64\bin\ninja.exe`. O manifesto fixa `game_root = "../../Banjo Tooie BR"` e `file_path = "../../Banjo Tooie BR/default.xex"` (`banjotooie-recomp/banjotooie_manifest.toml`), isto é, uma pasta **irmã** de `app/`, fora do repositório.

## 4. Aviso `rex_version` fallback `0.8.0.0-dev.unknown`

**Causa (FATO, confirmada por leitura de código + log + saída):**

1. `rexglue-sdk/CMakeLists.txt:140` chama `rex_resolve_version(...)` **sem** `SOURCE_DIR`.
2. `rexglue-sdk/cmake/rex_version.cmake:84-86` usa então `CMAKE_SOURCE_DIR`. No build do jogo, o projeto de topo é `banjotooie-recomp/` (`-S banjotooie-recomp`, `build_native.cmd:34`) e o SDK entra por `add_subdirectory` (`generated/rexglue.cmake:11`); portanto `CMAKE_SOURCE_DIR` = `banjotooie-recomp/`, dentro do repositório **do app**, não do SDK.
3. `git describe --tags --long --match "v[0-9]*.[0-9]*" --exclude "*-*"` (linhas 113-117) no repositório do app falha: `fatal: No tags can describe 'd4efda5...'`. As tags `v0.1.0` (87eb2e0) e `v0.1.1` (f5acb27) existem, mas **não são ancestrais** do HEAD (`git merge-base --is-ancestor` → não), em consequência da reescrita de histórico de 2026-11-17. `launcher-v1.0.1` é ancestral, mas não casa com `v[0-9]*`.
4. Com `describe_long` vazio, `rex_compute_version` emite o `message(WARNING)` de `rex_version.cmake:29-33` e retorna `0.8.0.0-dev.unknown` (`:34`). Evidência: `_audit/out/m01/3_game_configure.log:1-8` (call stack `rex_version.cmake:137` ← `CMakeLists.txt:140`) e `_audit/missao00/build_native.log` (mesmo aviso). `out/native/rexglue-sdk/include/rex/version.h:8` contém `#define REXGLUE_VERSION_STRING "0.8.0.0-dev.unknown"`.

**Contraprova (FATO):** no build só do SDK (`out/sdk`, `CMAKE_SOURCE_DIR`=`rexglue-sdk`), o resultado é `Version: 0.8.1.18-dev.g6c2355b` (`_audit/out/m01/1_sdk_configure.log:151`) e `rexglue.exe --version` imprime `0.8.1.18-dev.g6c2355b`. No SDK atual, `git describe` com os mesmos filtros devolve `v0.8.0-21-g1830775` (então uma resolução correta daria `0.8.1.21-dev.g1830775`; INFERÊNCIA por aplicação da fórmula de `rex_version.cmake:57-69`, piso minor 8 = minor da tag 8).

**Observações:**
- FATO: `g6c2355b` **não existe mais** no repositório do SDK (`git cat-file`: "Not a valid object name 6c2355b"); é um hash pré-reescrita. O `rexglue.exe` e o código gerado carregam essa versão (`0.8.1.18`), enquanto o SDK compilado no jogo declara `0.8.0.0-dev.unknown` e o código-fonte atual equivale a `0.8.1.21`. O manifesto pina `sdk_version = "0.8.1.18"` (`banjotooie_manifest.toml`) e `generated/rexglue.cmake:17` pede `rexglue 0.8.1.18` (só usado sem `REXSDK_DIR`).
- INFERÊNCIA: o aviso é cosmético quanto ao comportamento do jogo (só o texto da versão em logs e cabeçalhos de versão), mas faz a versão do SDK registrada em logs/relatórios ser falsa, atrapalha a rastreabilidade e esconde uma divergência real: o gerador (`rexglue.exe`, 0.8.1.18) e o runtime do build do jogo (fontes atuais, 0.8.1.21) não são do mesmo commit.
- INFERÊNCIA: se alguém "consertar" criando uma tag `v*` alcançável no repositório do app, a versão calculada seria `0.8.0.<n commits do app>-dev.g<sha do app>` (também errada). A correção correta é passar `SOURCE_DIR` do SDK (item 8.3).

## 5. Cenários de build: PROVADO × INFERIDO × FALTANTE

Legenda: PROVADO = há log/artefato/histórico verificável nesta máquina; INFERIDO = decorre do código/scripts mas sem execução observada; FALTA = o que seria preciso para provar.

### 5.1 Incremental com código gerado existente (`build_native.cmd` com `out/native` e `generated/` presentes)
- **PROVADO** nesta máquina: `_audit/missao00/build_native.log` (6 passos ninja, exit 0, Missão 00); `banjotooie.exe` de 2026-11-27 10:37 e `.ninja_log` de 95 KB; `docs/MISSAO_00_AUDITORIA.md:195-198`.
- Limitação: só a ponta incremental (poucos objetos). A "PASS" não prova que um configure do zero funcionaria.
- FALTA: nada para o escopo "mesma máquina, mesma árvore".

### 5.2 Build limpo (apagar `out/native` e `rexglue-sdk/out`; manter `generated/`)
- **INFERIDO**: os scripts reconstroem tudo (configure é refeito a cada execução, `build_native.cmd:34`). O `CMakeCache.txt` de 2026-11-10 indica uma primeira configuração completa nessa data; não há log arquivado de uma compilação **completa** (os logs `_audit/out/m01/3_game_build.log` = 57 passos e `1_sdk_build.log` = 17 passos são parciais e foram sobrescritos).
- FALTA: uma execução completa registrada (tempo, contagem de objetos, exit code) a partir de `out/native` vazio; hoje NOT_VERIFIED. Observação: `build_native.cmd` não chama `materialize_symlinks.py`; se `rexglue-sdk/thirdparty/libmspack` estiver com links em texto, o build do `mspack.lib` falha ("expected identifier", conforme o cabeçalho de `materialize_symlinks.py`). Hoje funciona só por estado preexistente da árvore.

### 5.3 Recriação do SDK (`build_port.cmd sdk`: `out/sdk` + `rexglue.exe`)
- **PROVADO** historicamente para o commit pré-reescrita: `_audit/out/m01/1_sdk_configure.log` (Clang 19.1.5, D3D12=ON, versão `0.8.1.18-dev.g6c2355b`) e `1_sdk_build.log` (17 passos, `rexglue.exe` linkado em 2026-11-16 21:57); `rexglue.exe --version` confirma.
- **Divergência (FATO)**: o hash `6c2355b` não existe mais; o SDK atual (1830775) **não** foi usado para gerar o `rexglue.exe` instalado. NOT_VERIFIED: se o `rexglue.exe` do SDK atual produz código gerado idêntico ao do `0.8.1.18`.
- FALTA: reconstruir `rexglue.exe` do HEAD atual do SDK em pasta isolada e comparar hashes do código gerado.

### 5.4 Codegen a partir dos arquivos do usuário (`build_port.cmd codegen`)
- **PROVADO** (histórico): `_audit/out/m01/2_codegen.log` (`rexglue --force codegen`, SDK 0.8.1.18-dev.g6c2355b, "done default.xex (8.8s)", 3 avisos `Unable to decode instruction ...`) em 2026-11-17 22:12; os arquivos `generated/default/*` e `generated/rexglue.cmake` têm essa data. `docs/MISSAO_00_AUDITORIA.md` registra conferência de 113/113 blocos e 49/49 overrides.
- Dependências externas (FATO): `default.xex` do usuário (descriptografado/descomprimido, sha256 mencionado no manifesto `3efca627...`), em `../Banjo Tooie BR/` (36 arquivos sob hash).
- NOT_VERIFIED: determinismo byte-a-byte do codegen (mesmo XEX + mesmo `rexglue.exe` → mesmos arquivos). `_audit/out/m01/hashes_antes_codegen.json`/`hashes_depois_codegen.json` comparam o **jogo** (36 arquivos), não o código gerado.
- Observação: `generated/rexglue.cmake` e todo `generated/` estão fora do Git (`.gitignore`); o codegen gerou 91 MB.

### 5.5 Clone novo (`git clone --recursive`)
- **NÃO PROVADO.** `README.md:91` e `docs/PUBLICACAO-GITHUB.md:53` prometem isso; `docs/MISSAO_00_AUDITORIA.md:92` afirma explicitamente que "não foi feito `git clone` recursivo novo".
- Obstáculos conhecidos (FATO): (a) o fork do SDK é privado — quem não tem acesso não baixa o submódulo (`PUBLICACAO-GITHUB.md:70-72`); (b) com `core.symlinks=false`, os 15 links do libmspack e o `CLAUDE.md` do o1heap viram texto e só `build_port.cmd sdk` os corrige (`build_native.cmd` não); (c) `generated/` não vem no clone; `build_native.cmd:19-22` aborta pedindo `build_port.cmd all` (que exige o `default.xex` do usuário e 3 passos); (d) os submódulos aninhados vêm de URLs de terceiros (ex.: fork `wmarti/FFmpeg`), sem pin offline; (e) `.gitmodules` usa `ignore = dirty`, o que oculta mudanças locais no SDK ao rodar `git status` no app.
- INFERÊNCIA: o commit gravado no gitlink (1830775) está também no remoto `banjo` (`banjo/ptbr-port-banjo3` = 1830775), então um clone recursivo com acesso resolveria o SDK.
- FALTA: clone novo num diretório vazio em outro disco (somente leitura da rede) + `tools/build_port.cmd all` + `build_native.cmd` com logs.

### 5.6 Outro computador
- **NÃO PROVADO.** Os `.cmd` usam caminhos absolutos fixos (§3.2), exigem VS 2022 Build Tools com Clang 19, CMake 4.4.0-rc3 (pré-lançamento) e Ninja do MSYS2, `python` no PATH, GPU D3D12, CPU com AVX2 (`-march=x86-64-v3`). A tarefa "toolchain específica" aparece como risco aceito em `docs/MISSAO_00_AUDITORIA.md:273`.
- FALTA: script de verificação de pré-requisitos, detecção de ferramentas por `vswhere`/PATH, e uma execução em máquina limpa.

## 6. Dependências do backend D3D12 (DXC, shaders, Agility)

- **DXC (FATO):** não é dependência de build. `rexglue-sdk/thirdparty/dxc/` traz só os cabeçalhos `dxcapi.h` e `DxbcConverter.h` (commit DXC `6b6f402`, `thirdparty/dxc/README.md`), exposto como `dxc-headers` INTERFACE (`rexglue-sdk/thirdparty/CMakeLists.txt:278-284`) e ligado ao `rexruntime` (`src/system/CMakeLists.txt:91`). Em tempo de execução, `src/ui/d3d12/d3d12_provider.cpp:181-196` faz `LoadLibraryW(L"dxcompiler.dll")` de forma **opcional** (apenas para desmontar DXIL convertido; falha vira log). O jogo não precisa de `dxcompiler.dll`.
- **Shaders (FATO):** os shaders do apresentador são bytecode pré-compilado versionado como `.h` (`rexglue-sdk/src/ui/shaders/bytecode/d3d12_5_1/*.h`, `src/graphics/shaders/bytecode`), logo não há passo de compilação de shader no build. O tradutor de shaders do Xbox 360 (DXBC) é código C++ do SDK (`src/graphics/CMakeLists.txt:62-103`, `thirdparty/dxbc/DXBCChecksum.cpp`). O cache de shaders em tempo de execução é gerenciado por `banjotooie-recomp/src/pc/pc_shaders.cpp` (pasta `shaderpack`, `--prepare-shaders`).
- **Agility SDK (FATO por ausência):** `grep` por `D3D12SDKVersion`, `D3D12SDKPath`, `D3D12Core` em `rexglue-sdk/src` não encontra nada; o runtime liga `d3d12.lib` (`-ld3d12.lib` na regra de link do `rexruntime`) ao D3D12 do sistema. Não há Agility SDK nem `D3D12Core.dll` empacotados. INFERÊNCIA: recursos que dependam de um D3D12 mais novo que o do Windows instalado ficam fora do alcance.
- **Windows SDK (FATO):** `d3d12.h` e demais vêm do Windows SDK 10.0.26100.0 (`.ninja_deps`). Bibliotecas: `d3d12`, `dxgi`, `dxguid`, `dwmapi`, `Shcore`, `ws2_32`, `bcrypt` (regra de link do `rexruntime`).
- Vulkan: desligado (`REXGLUE_USE_VULKAN=OFF`); `vulkan-1.dll` presente na máquina é irrelevante para este build.
- NOT_VERIFIED: comportamento em GPU/driver diferente da RTX 5080 mencionada na Missão 00.

## 7. Integridade Git

| Verificação | Resultado | Evidência |
|---|---|---|
| `git fsck --full --no-dangling` (app) | **exit=0**, sem mensagens | rodado de novo nesta análise: `_audit/out/m00b/agente-01/fsck_app_full.log`; rascunho anterior `fsck_app.log` (exit=0) |
| `git fsck --full --no-dangling` (SDK) | **exit=0**, sem mensagens | `_audit/out/m00b/agente-01/fsck_sdk_full.log`; rascunho `fsck_sdk.log` (exit=0) |
| Tag `checkpoint/pre-rexliveless-20261127-000849` (app) | tag anotada, objeto `7f49101` → commit `48f1d09` (README: release 1.0.1) | `git for-each-ref refs/tags`, `docs/rexliveless/CHECKPOINT.md:§2.1` |
| Tag `checkpoint/pre-rexliveless-20261127-000849` (SDK) | tag anotada, objeto `6a6209f` → commit `1830775` | `CHECKPOINT.md:§2.2` e `git rev-parse` |
| Tag `checkpoint/pre-rexliveless-00b-20261127-104845` (app) | tag anotada (`a9a61bf`, 2026-11-27 10:49:27 -0300) → commit **`45ae91c`** "Checkpoint 00B (local, nao publicar)", filho de `d4efda5`; diferença contra `d4efda5`: `pc_automation.cpp` (+28/-8 no conjunto), `docs/rexliveless/CHECKPOINT.md` (+123) e o gitlink `rexglue-sdk` (agora `3f76c6c`) | `git log -2 45ae91c`; `git diff --stat d4efda5 45ae91c` |
| Tag `checkpoint/pre-rexliveless-00b-20261127-104845` (SDK) | tag → commit **`3f76c6c`**, filho de `1830775`, alteração: só `src/ui/presenter.cpp` (+11/−1) | `git -C rexglue-sdk diff --stat 1830775 3f76c6c` |
| HEAD atual | app `d4efda5` (branch `port-pc-4k60`, "Missão 00: auditoria da linha de base"), SDK `1830775` (branch `ptbr-port-banjo3`); o gitlink do app no HEAD aponta para `1830775` | `git rev-parse` |
| Estado não commitado | app: ` M banjotooie-recomp/src/pc/pc_automation.cpp`, ` m rexglue-sdk`, `?? _audit/missao00/`, `?? docs/rexliveless/`. SDK: ` M src/ui/presenter.cpp`, ` m thirdparty/libmspack`, ` m thirdparty/o1heap` | `git status --short` |
| Tag `v0.1.0`/`v0.1.1` (app) | existem, **não alcançáveis** do HEAD (histórico reescrito em 2026-11-17) | `git merge-base --is-ancestor` |
| Remotos | app `origin` = repositório do app; SDK `banjo` = fork `Banjo-Tooie-XBLA-Recomp-rexglue-sdk` (branch `banjo/ptbr-port-banjo3` = 1830775), `origin` = `iron-jay/rexglue-sdk` (main = 035aa25) | `git remote -v`, `git for-each-ref` |

- Nota sobre a tag 00b do app: o commit `45ae91c` é filho de `d4efda5`, contém a alteração de `banjotooie-recomp/src/pc/pc_automation.cpp` (trabalho não commitado do frame pacing) e aponta o gitlink do SDK para `3f76c6c` (commit de checkpoint do SDK com `presenter.cpp`; INFERÊNCIA: `3f76c6c` não está em nenhum branch do SDK, só na tag). A restauração isolada já foi validada pelo orquestrador (informação recebida na tarefa; NOT_VERIFIED por mim).
- FATO: nenhuma das duas tags 00b foi enviada a remoto algum nesta análise (apenas leitura; o fluxo de `PUBLICACAO-GITHUB.md` diz que checkpoints locais não são enviados).
- FATO: `git submodule status` do SDK mostra os 22 submódulos no commit esperado (o `o1heap` em `3.0.0`); as duas modificações locais em `libmspack` e `o1heap` são as materializações de links simbólicos do §3.1 e **não** devem ser commitadas.
- Risco (INFERÊNCIA): por `ignore = dirty` no `.gitmodules` do app, `git status` no app mostra ` m rexglue-sdk` só como "modificado/conteúdo" sem detalhar o arquivo; quem commitar o app não leva o `presenter.cpp` do SDK, que é um commit separado no SDK.

## 8. Correções futuras para uma linha de base reproduzível (NÃO executadas)

1. **Fixar e declarar a toolchain**: documentar/validar VS 2022 Build Tools (MSVC 14.44), Windows SDK 10.0.26100.0, Clang 19.1.5, CMake (trocar o `4.4.0-rc3` por uma versão estável ou registrá-la como exigência), Ninja 1.13.x, Python 3.15.2 (ou menor suportado). Um `tools/check_prereqs.cmd` que falhe cedo, com `vswhere` e `where` no lugar de caminhos fixos.
2. **Reproduzir um build do zero** (apagar `out/native`, `out/sdk`, `banjotooie-recomp/out`, `rexglue-sdk/out`) com log completo arquivado, exit code e contagem de objetos; repetir em clone novo e em outro computador antes de qualquer afirmação de "reprodutível".
3. **Corrigir o `rex_version`**: passar `SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}"` na chamada de `rex_resolve_version` (`rexglue-sdk/CMakeLists.txt:140`) ou definir uma variável de cache com a versão do SDK. Alternativa sem tocar o SDK: criar no fork uma tag `v0.8.x` alcançável. Isso alinha a versão do runtime com a do gerador.
4. **Unificar a árvore do gerador e do runtime**: reconstruir `rexglue.exe` do HEAD atual do SDK (hoje o instalado é do hash pré-reescrita `6c2355b`) e registrar se o codegen muda; avaliar usar uma pasta de saída por árvore (sobrescrever `CMAKE_*_OUTPUT_DIRECTORY` por árvore) para não misturar `out/sdk` com `out/native`.
5. **Links simbólicos**: chamar `tools/materialize_symlinks.py` também em `build_native.cmd`, ou ajustar o `git config core.symlinks`/Modo de Desenvolvedor, ou vendorizar os 15 arquivos do libmspack no fork; manter os submódulos aninhados "limpos" ou marcar a divergência de forma auditável.
6. **Submódulos**: remover o clone raso (`--depth`) onde a recuperação do histórico for necessária; documentar URLs/commits de cada submódulo; considerar espelhar `wmarti/FFmpeg` e `sdl3` para não depender de terceiros.
7. **SDK privado**: decidir tornar o fork público ou publicar um `rexglue.exe` pré-compilado; sem isso o clone novo (cenário 5.5) não é reproduzível por terceiros.
8. **Codegen**: gravar hash do `default.xex` e da saída do codegen; adicionar teste que rode o codegen duas vezes e compare `generated/` byte a byte; arquivar `2_codegen.log` com cada versão.
9. **`generated/rexglue.cmake`**: o pino `find_package(rexglue 0.8.1.18 ...)` nunca é exercido com `REXSDK_DIR`; manter alinhado à versão real.
10. **Flags**: decidir se o exe e o código gerado devem receber `-ffp-model=strict -fno-strict-aliasing` (hoje não recebem; ver §2) e registrar a decisão.
11. **Para o RexLiveless**: planejar para novos `.cpp` o mesmo `INCLUDE_DIRECTORIES` por arquivo (CMakeLists:96-103), ou promover essa regra a `target_include_directories(banjotooie PRIVATE ...)` num ponto único (quando o orquestrador autorizar uma implementação).
12. **Higiene**: `ignore = dirty` esconde sujeira do SDK; considerar um `git submodule status --recursive` no check de pré-voo e um carimbo (hash do SDK + estado limpo/sujo) no relatório de build (já parcialmente feito por `pc_log.cpp`).

## 9. NOT_VERIFIED

- Build completo do zero (cenário 5.2), clone novo (5.5) e outro computador (5.6): nenhum foi executado.
- Equivalência do `rexglue.exe` atual de disco (0.8.1.18-dev.g6c2355b) com o gerado a partir do SDK em 1830775.
- Determinismo do codegen; ausência de diferença nos arquivos gerados após reconstruir o gerador.
- Efeito, no código gerado, de não usar `-ffp-model=strict -fno-strict-aliasing` no exe.
- Existência/versão do clang 22.1.8 do MSYS2 (só citado na Missão 00).
- Comportamento em GPU/driver diferentes; necessidade futura de Agility SDK.
- A restauração a partir das tags 00b (validada pelo orquestrador; não reexecutada aqui).
