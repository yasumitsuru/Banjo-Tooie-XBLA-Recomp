# Histórico Git da Missão 02

Todos os commits são **locais** (branch `master`), sem push, sem reescrita de histórico, sem `reset --hard`
nem `clean`. Nenhuma tag ou referência anterior foi sobrescrita.

## Projeto (`app/`)

Ponto de partida: `ad4b309` (= tag local `checkpoint/pre-rexliveless-m02-20261129-005453`).

| Commit | Assunto | Conteúdo |
|---|---|---|
| `f3dd479` | infraestrutura própria de compatibilidade | `core/async_worker`, `tests/mini_test.h`, `tests/test_main.cpp`, `tests/test_async_worker.cpp` |
| `63ca339` | cabeçalhos de forma de API e adaptador de conquistas | `compat_include/**`, `glue/achievement_manager_adapter.cpp`, `tests/test_achievement_manager.cpp` |
| `a11436b` | barramento de conquistas com vários consumidores | `core/achievement_bus`, `tests/test_achievement_bus.cpp` |
| `a21b18c` | contratos de identidade/XUID que preservam os saves | `core/identity_policy`, `tests/test_identity.cpp` |
| `f5b47b9` | decodificação de imagens e registro de texturas | `graphics/**`, `glue/achievement_icon_cache_adapter.cpp`, `tests/test_graphics.cpp` |
| `b8b15a5` | porta de entrada com várias fontes | `core/input_gate`, `tests/test_input_gate.cpp` |
| `7831173` | portão de imports e armazenamento protegido | `core/import_gate`, `core/credential_store`, testes |
| `7045e66` | integração opcional no CMake, testes e sonda | `rexliveless.cmake`, `CMakeLists.txt`, `tools/test_rexliveless_compat.cmd`, `probe/**`, ligações em `banjotooie_app.cpp`, `pc_achievements.cpp`, `pc_automation.{h,cpp}` |
| `b65c747` | documentação da compatibilidade técnica | `docs/rexliveless/missao-02/*.md` (16) |

Os sete primeiros só acrescentam arquivos que o build ainda não usa (cada commit compila igual ao anterior);
o `7045e66` liga tudo de uma vez — é o primeiro em que o build muda. Total do código: 40 arquivos,
+6408/−2 (`git diff --stat ad4b309..7045e66`).

Mensagens em `_audit/out/m02/commits/` (gravadas com `git commit -F`), todas com a linha
`Co-Authored-By`.

## SDK (`rexglue-sdk/`)

**Sem commits nesta missão.** HEAD continua `5ff3dd2` ("Submodulos: libmspack e o1heap com ignore = dirty");
árvore de trabalho limpa. As 4 lacunas G1–G4 que pediriam mudança no SDK foram só documentadas
(`BUILD_COMPATIBILITY.md`).

## Conferência antes de cada commit

`git status --porcelain -uall`: só fontes próprios, CMake, o script `.cmd` e docs. Nenhum arquivo do jogo,
save, credencial, token, binário, saída de teste (`out/`, `_audit/out/` são ignorados) ou código de
terceiros.
