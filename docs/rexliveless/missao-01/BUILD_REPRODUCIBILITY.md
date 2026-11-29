# Build reproduzível — procedimento e resultados (Missão 01, plano RexLiveless)

Data: 2026-11-28. Caminhos relativos à raiz `app/`. Logs em `_audit/out/m01/build/` e `_audit/out/m01/iso/`.

## 1. Procedimento

Pré-requisitos (Windows 11 x86-64): Visual Studio 2022 (17.x) com MSVC 14.4x, Windows SDK 10.0.26100 e o
componente "C++ Clang Compiler for Windows" (Clang 19.1.5); CMake e Ninja no PATH (ou os que vêm com o VS);
Python 3 no PATH (só biblioteca padrão); Git; a cópia **descompactada** do Banjo-Tooie XBLA do próprio
usuário numa pasta irmã de `app/` chamada `Banjo Tooie BR` (o manifesto aponta `../../Banjo Tooie BR/default.xex`).

```
git clone <projeto> app            # + submódulo rexglue-sdk (fork privado) e os aninhados
cd app
tools\build_port.cmd sdk           # links simbólicos + gerador rexglue.exe (out\sdk)
tools\build_port.cmd codegen       # C++ a partir do default.xex do usuário + carimbo
tools\build_native.cmd             # rexruntime.dll + banjotooie.exe + launcher + pasta portátil + ZIP
```

`tools\toolchain_env.cmd` descobre as ferramentas (ordem e variáveis `BANJO_*` no cabeçalho do arquivo);
`tools\check_generated.py` faz o `build_native` recusar (código 13) um `generated/` que não corresponda ao
gerador, ao manifesto, aos ganchos e ao `default.xex` atuais.

## 2. O que mudou na infraestrutura (commits `c36a53d`, `7598ecf`)

| Antes | Depois |
|---|---|
| 4 caminhos absolutos fixos em `build_native.cmd` e `build_port.cmd` (VS 2022 BT, Clang do VS, `C:\Program Files\CMake`, `C:\msys64\clang64\bin\ninja.exe`) | `tools/toolchain_env.cmd`: `vswhere -latest -version [17,18)` com o componente de Clang; CMake/Ninja/Python pelo PATH, com reservas (CMake/Ninja do VS, Ninja do MSYS2) e sobreposição por `BANJO_VSROOT/CMAKE/NINJA/PYTHON`; ignora o atalho do Python da Microsoft Store |
| `build_native.cmd` compilava qualquer `generated/` existente, mesmo velho | carimbo SHA-256 das entradas do codegen, gravado pelo `build_port codegen` (apagado antes de começar) e conferido pelo `build_native` |
| só o `build_port sdk` materializava os links simbólicos; um clone novo + `build_native` falharia no `mspack` | `build_native` também chama `tools/materialize_symlinks.py` (idempotente) |
| runtime com versão `0.8.0.0-dev.unknown` e gerador com hash inexistente (`6c2355b`) | os dois com `0.8.1.24-dev.g5ff3dd2` (`SDK_BASELINE.md`) |
| aviso `vswhere.exe não é reconhecido` do VsDevCmd em todo build | o diretório do vswhere entra no PATH antes do `vcvars64` |

Nesta máquina a descoberta escolhe exatamente a toolchain usada antes (VS 2022 BuildTools, Clang 19.1.5,
CMake 4.4.0-rc3, Ninja 1.13.2 do MSYS2, Python 3.15.2). Testes da descoberta: PATH mínimo → cai para o
CMake 3.31.6 do VS e exige `BANJO_PYTHON` (código 10 com mensagem); `BANJO_VSROOT` inválido → código 10.

## 3. Validação por etapa

| Etapa | Como | Resultado |
|---|---|---|
| 1. Compilação do SDK | `build_port.cmd sdk` do zero nos clones A e B; o runtime dentro do `build_native` | PASS (364 s cada) |
| 2. Geração do recompilador | idem: `rexglue.exe 0.8.1.24-dev.g5ff3dd2` | PASS |
| 3. Codegen a partir do `default.xex` do usuário | `build_port.cmd codegen` (árvore principal e A/B); `default.xex` `3efca627…` | PASS (8–14 s); 3 avisos conhecidos "Unable to decode instruction" |
| 4. Compilação do código recompilado | `build_native.cmd` do zero (735 passos ninja) em A e B | PASS (543 s cada) |
| 5. Compilação do runtime | idem (`rexruntime.dll`) | PASS |
| 6. Compilação do launcher | `tools/build_launcher.ps1` (chamado pelo `build_native`) | PASS |
| 7. Pacote portátil | `out/portable/Banjo-Tooie-PT-BR-Recompiled/` (44 arquivos) + ZIP 1.0.1 | PASS |

## 4. Builds independentes

`_audit/out/m01/scripts/build_isolado.sh` montou dois clones isolados (`_audit/out/m01/iso/A` e `B`): projeto
clonado do repositório local no commit `6b081df`, SDK no gitlink `5ff3dd2`, os 25 submódulos aninhados
clonados dos repositórios locais em seus commits (sem rede), só o `default.xex` copiado (SHA-256 conferido).
Os dois rodaram `build_port sdk` → `build_port codegen` → `build_native` do zero, ao mesmo tempo, e depois
foram atualizados para o commit final `a45e15d` e recompilados (`atualizar_isolado.sh`, árvore limpa).

### 4.1 Código gerado

| Comparação | Resultado |
|---|---|
| gerador antigo (`0.8.1.18`) × gerador novo, árvore principal | 49/50 arquivos idênticos; só `rexglue.cmake` (número da versão) |
| árvore principal × clone A × clone B (gerador `5ff3dd2`) | **50/50 idênticos** byte a byte |

### 4.2 Binários (`_audit/out/m01/build/comparacao_builds.json`)

Tamanhos idênticos nas três árvores (ex.: `banjotooie.exe` 32.799.232 bytes, `rexruntime.dll`
12.480.000). Não são idênticos byte a byte; a diferença foi classificada (`_audit/out/m01/scripts/diff_bytes.py`, A × B):

| Binário | Trechos diferentes | Classificação |
|---|---|---|
| `rexruntime.dll` | 138 (138 bytes) | 137 dentro de strings com o **caminho da pasta do build** (`__FILE__` dos logs/asserts) + 1 no cabeçalho PE (carimbo de hora) |
| `rexglue.exe` | 36 (96 bytes) | 28 caminhos + 1 cabeçalho + 7 em nomes de namespace anônimo (`?A0x…`), cujo hash o compilador deriva do caminho do arquivo-fonte |
| `banjotooie.exe` | 492 (1.774 bytes) | 12 caminhos + 1 cabeçalho + 479 trechos de 1–2 bytes em instruções (deslocamentos relativos ao RIP). INFERÊNCIA: strings com caminhos de mesmo tamanho mas conteúdo diferente mudam a ordem do agrupamento de strings do linker, e com ela os deslocamentos |
| launcher (C#), `MANIFESTO-SHA256.txt`, 2 textos de licença do ZIP | diferem | carimbo do compilador C#; o manifesto lista os SHA-256 dos binários acima; os textos têm fim de linha diferente na árvore principal (checkout antigo) e nos clones |

**Equivalência funcional:** `--screenshot` + `--self-test` com os binários do clone A e do clone B:
**11/11** aprovados e código 0 nos dois (`_audit/out/m01/iso/teste_A`, `teste_B`), iguais à árvore principal.

Conclusão: o build é **reproduzível funcionalmente** a partir dos commits e dependências documentados, num
ambiente isolado, duas vezes. Não é reproduzível **byte a byte** entre pastas diferentes por causa dos
caminhos absolutos embutidos e dos carimbos de hora. Correção futura possível (não feita, para não mudar
todas as flags de compilação nesta missão): `-ffile-prefix-map=<raiz>=.` e `/Brepro` no link.

## 5. Cenários (atualização da 00B)

| Cenário | Antes (00B) | Agora |
|---|---|---|
| Incremental com gerados existentes | PROVADO | PROVADO (e o gerado é conferido pelo carimbo) |
| Limpo | NÃO PROVADO | **PROVADO** 2× (clones A e B) |
| Recriação do SDK/gerador | só com hash antigo | **PROVADO** no commit atual |
| Codegen a partir dos arquivos do usuário | PROVADO (gerador antigo) | **PROVADO** 3× (gerador atual), saída idêntica |
| Clone novo | NÃO PROVADO | **PROVADO localmente** (clones dos repositórios locais, sem rede) — o fork do SDK é privado e os 3 commits novos do SDK não estão publicados |
| Outro computador | NÃO PROVADO | NOT_RUN (sem outro computador); a descoberta de ferramentas foi testada com PATH mínimo |

## 6. Restrições que continuam

- Fork do SDK privado e commits locais do SDK não publicados (terceiros não conseguem clonar).
- Os submódulos aninhados dependem de URLs de terceiros e são clones rasos.
- O jogo do usuário é indispensável para o codegen (nada do jogo vai no repositório).
- CMake 4.4.0-rc3 (pré-lançamento) é o que está no PATH desta máquina; o CMake 3.31.6 do VS é aceito
  pela descoberta mas **não** foi usado num build completo (NOT_VERIFIED).
