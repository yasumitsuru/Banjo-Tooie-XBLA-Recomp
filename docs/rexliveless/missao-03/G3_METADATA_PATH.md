# G3 — `Runtime::FindMetadataPath()`

## Contrato esperado pelo RexLiveless

`src/guide_games.cpp:346-372` (`AchievementIconFile`), descrito sem citar o código (o RexLiveless não tem
licença publicada): pega o `rex::Runtime*` pelo `KernelState`, chama `FindMetadataPath` com um
`std::filesystem::path` relativo, testa o resultado como um opcional e, se houver caminho, abre o arquivo
binário e lê o conteúdo inteiro.

`relative` é o `icon_path` da conquista ou `icons/<image id>.png`; se nada for achado (nem em G4), o upstream
lê a imagem do XDBF do jogo. Ou seja: tipo de retorno "opcional de caminho", `nullopt` para inexistente, e o
chamador abre o arquivo só para leitura.

## Causa-raiz

O `rex::Runtime` do SDK local não tinha fonte de metadados. Método de classe do SDK → só se resolve no SDK.

## Solução (SDK, commit `f9b5370`)

`include/rex/metadata.h` + `src/system/metadata.cpp` (código próprio, genérico):

- `std::optional<std::string> NormalizeMetadataName(const std::filesystem::path&) noexcept` — chave canônica
  (componentes com `/`, ASCII minúsculo) ou `nullopt`.
- `std::optional<std::filesystem::path> ResolveMetadataPath(std::span<const std::filesystem::path> roots,
  const std::filesystem::path& relative[, std::uintmax_t max_bytes]) noexcept` — função pura e testável.
- `class MetadataRegistry` (thread-safe, `std::shared_mutex`): `AddRoot` (só pasta existente, guarda o
  canônico, repetida não duplica), `ClearRoots`, `Roots`, `FindPath` (+ os embutidos de G4).
- `Runtime`: `MetadataRegistry& metadata() const`, `FindMetadataPath(relative) const` (delega). O registro
  nasce **sem raízes**.

Regras de validação (nome inválido → `nullopt`): vazio; absoluto; nome de raiz (`C:`, `\\srv\share`) ou raiz;
componente vazio (barra final), `.` ou `..`; `:` (fluxo alternativo NTFS); controles C0/C1/DEL e
`< > " | ? * \`; nomes reservados do Windows (CON, PRN, AUX, NUL, COM0-9, LPT0-9, CONIN$, CONOUT$, também com
extensão); componente terminando em ponto ou espaço; componente > 255 bytes; nome > 260 bytes. `a//b` é
normalizado pelo `std::filesystem` para `a/b`.

Resolução: raiz a raiz, em ordem; exige **arquivo regular** com tamanho ≤ 64 MiB; o caminho **canônico** do
arquivo precisa ficar dentro do canônico da raiz (comparação por componente, sem diferenciar maiúsculas no
Windows) — bloqueia fuga por junction/symlink e o caso `root` × `root_evil`. Primeira raiz que achar vence.
Nunca lança; nunca escreve.

Port (commit `5e1e5f3`): `OnPreLaunchModule` acrescenta `<pasta do exe>/metadata` **só se existir** (hoje não
existe → toda consulta dá `nullopt` e o upstream cai no XDBF, como deve). Caminho relativo ao executável:
funciona igual no pacote portátil (`bin/metadata`). A pasta do jogo nunca é raiz; nada é escrito nela.

Alternativas descartadas: usar a pasta do jogo como raiz (risco de ler/ligar dados proprietários e de o
upstream depender deles); devolver o XDBF como "arquivo" (inventaria metadados que não existem — o upstream já
tem o fallback do XDBF).

## Limites aceitos (documentados)

TOCTOU entre resolver e abrir (o chamador deve abrir só para leitura; o upstream lê com `ifstream` sem teto de
leitura); hardlinks não são detectáveis; uma raiz que vire junction depois do `AddRoot` é re-canonicalizada a
cada consulta (quem escreve na pasta do exe já controla o exe).

## Testes

| Teste | Resultado |
|---|---|
| Catch2 `tests/unit/system/metadata_test.cpp` (nomes válidos/inválidos, prioridade entre 2 raízes, inexistente, pasta no lugar de arquivo, limite de tamanho, fuga por junction e por symlink, `root_evil`, concorrência) | PASS (fuga por symlink de pasta: SKIP — exige privilégio; a por junction passa) |
| Sonda `g3_metadados` (runtime real): raiz de teste dentro da pasta de usuário isolada; `icons/52.png` achado; `../rl_probe_isca.txt` e `icons/../../rl_probe_isca.txt` recusados (isca existe fora da raiz); `C:/Windows/win.ini`, vazio, `icons/CON.png`, `icons/52.png:fluxo` recusados; inexistente → `nullopt` | PASS |
| Guarda: a sonda recusa rodar sem `--user_data_root` (código 2, JSON de recusa) | por inspeção (`pc_automation.cpp`); não executado para não abrir o jogo na pasta da pessoa |
