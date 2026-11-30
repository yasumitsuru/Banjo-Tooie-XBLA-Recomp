# Histórico Git da Missão 03

Só commits **locais**; sem push, sem release, sem reescrita, sem `reset --hard`/`clean`. Nenhuma tag ou
referência anterior sobrescrita. Mensagens em `_audit/out/m03/commits/` (gravadas com `git commit -F`, com a
linha `Co-Authored-By`).

## Estado inicial e final

| | Projeto (`app/`, branch `port-pc-4k60`) | SDK (`rexglue-sdk/`, branch `ptbr-port-banjo3`) |
|---|---|---|
| Inicial | `461a5ba` (tag `checkpoint/pre-rexliveless-m03-20261129-211217`) | `5ff3dd2ac43eb834a29fb8a78a3f78af09d109c1` (mesma tag) |
| Final (código) | `50833e65ea2b0698d34be0ed797639429fc408e2` | `10a85dd1ba0bfadecef7be2ff001adfe61378e05` |
| Final (com docs) | commit de documentação logo após `50833e6` (ver `git log`) | — |
| Árvore | limpa | limpa |

## SDK

| Commit completo | Assunto |
|---|---|
| `15c1f2daaa333926891ed4afb177e6b10006030c` | ImGuiDialog: destrutor virtual (corrige UB do delete this) — G1 |
| `7f753b93b68996264013d1a2c199165bf66b8bd9` | KernelState::achievements(): contrato genérico de conquistas — G2 |
| `f9b537074e598a89c8ce55a95ba602b3b15dfe69` | Runtime::FindMetadataPath/FindEmbeddedMetadata: registro de metadados — G3/G4 |
| `10a85dd1ba0bfadecef7be2ff001adfe61378e05` | Testes unitários: G1–G4 no unit_tests e ws2_32 para o alvo de testes |

Total: 14 arquivos, +2114/−2. Versão do SDK: `0.8.1.24-dev.g5ff3dd2` → `0.8.1.28-dev.g10a85dd`. Recuperável
pelos próprios commits (`git fsck` OK) e, para o estado anterior, pelos bundles do checkpoint.

## Projeto

| Commit completo | Assunto |
|---|---|
| `014199177f77baf6bcc10c48322274d0eececc96` | SDK com as correções G1–G4 (só o gitlink: `5ff3dd2` → `10a85dd`) |
| `5e1e5f35d79f079ce26948b99789287f76b6ad3f` | integração do port com G1–G4 (adaptador de conquistas pelo contrato do SDK, raiz de metadados, sonda g1–g4 com guarda de pasta isolada, cabeçalho de compat removido, CMake) |
| `31171945f23b53e83c6387b8722d9862b3534886` | Shutdown do barramento solta os consumidores + testes (correção da revisão 05) |
| `50833e65ea2b0698d34be0ed797639429fc408e2` | conferir o par exe/DLL antes de empacotar (`tools/check_abi_pair.py`, `tools/build_launcher.ps1`) |
| (seguinte) | documentação `docs/rexliveless/missao-03/` (15 documentos) |

Total de código: 17 arquivos, +889/−130 (`git diff --stat 461a5ba..50833e6`).

Cada commit compila: o `0141991` só troca o SDK (o código do port da M02 compila contra ele, porque o SDK só
acrescenta), e o `5e1e5f3` liga o resto. G3 e G4 ficaram num commit só no SDK porque compartilham os mesmos
arquivos (`metadata.h/.cpp`, `runtime.h/.cpp`); a separação está nos documentos `G3_*`/`G4_*`.

## Conferência antes de cada commit

`git status --porcelain`: só fontes próprios, CMake, testes, ferramentas e docs. Nenhum arquivo do jogo, save,
credencial, token, binário, saída de teste (`out/`, `_audit/out/` são ignorados) ou código do RexLiveless.
