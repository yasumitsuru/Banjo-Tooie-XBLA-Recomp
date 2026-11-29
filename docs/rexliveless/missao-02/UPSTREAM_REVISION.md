# Revisão do SolarCookies/RexLiveless usada na Missão 02

## Revisão avaliada

| Item | Valor |
|---|---|
| Repositório | `https://github.com/SolarCookies/RexLiveless` (leitura pública; nada enviado) |
| Revisão compilada e auditada | **`ded903c65213054df55eeda88cc935c5f47641c0`** ("XNetRandom", 2026-11-09), a mesma da Missão 00B |
| Clone isolado (só leitura) | `_audit/out/m00b/upstream/RexLiveless` (fora do build; nada dele entra no repositório) |

## Conferência de revisões posteriores (2026-11-29)

`git ls-remote` (saída em `_audit/out/m02/upstream/revisao_20261129.txt`):

| Referência | Commit |
|---|---|
| `HEAD`, `refs/heads/main` | `885cab97685306890e28e174b33371b2453895a4` — SolarCookies, 2026-11-28 17:09 -0600, "Update submodule URL in README.md" |
| `refs/heads/0.10.1` | `ded903c` |

`git diff --stat ded903c 885cab9`: **só `README.md`, 1 linha** (URL de submódulo na documentação). Nenhum
fonte, CMake ou asset mudou. **Decisão: manter `ded903c`** como revisão de referência; o resultado de
compatibilidade vale igualmente para `885cab9`.

## Licença

Nem `ded903c` nem `885cab9` têm `LICENSE`/`COPYING` (conferido com `git show 885cab9:LICENSE` → não existe).
Estado: **`LICENSE_PENDING`** (ver `SECURITY_AND_LICENSE.md`). Nenhum fonte do RexLiveless foi copiado,
modificado, incorporado ou distribuído nesta missão: ele foi só **lido** e compilado em modo
`-fsyntax-only` (nenhum objeto gerado) a partir do clone isolado.

## Fork masterspike52

Não usado (regra da missão). Só o SolarCookies foi avaliado.
