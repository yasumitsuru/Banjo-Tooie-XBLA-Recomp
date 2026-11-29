# Perfis, XUID e segurança dos saves

Base factual: `docs/rexliveless/PROFILE_XUID_SAVES.md` (00B): o save fica em
`<dados>/B13EBABEBABEBABE/58410955/00000001/BanjoSave.bin/`; o jogo só abre o save se
`XamContentGetCreator` escrever `is_creator != 0` e, se não, oferece **apagá-lo**; o runtime do SDK sempre
escreve 1 para save existente (`rexglue-sdk/src/kernel/xam/xam_content.cpp:293-320`).

## Contratos implementados (`core/identity_policy.h`, funções puras)

| # | Regra | Função |
|---|---|---|
| 1 | O XUID dos **dados** (pasta do save, conteúdo) é sempre o do perfil local do runtime; XUID 0/inválido cai no offline `B13EBABEBABEBABE` | `ContentXuid` |
| 2 | O XUID online só vai ao jogo quando ele pede o tipo online (`type_mask & 0x02`); sem conta, logout ou XUID online inválido → local | `GuestXuidFor` |
| 3 | `is_creator` nunca é decidido pela camada: vem do original do runtime; **sem o original resolvido a substituição não é instalada**; com ele, o XUID do criador também fica o do runtime (mais conservador que o upstream, que o troca pelo online) | `CreatorOverride` + `ImportGate` |
| 4 | Troca de login com o jogo em andamento não é anunciada (só na tela de título/menu) | `ShouldNotifySigninChange` |
| 5 | Nomes de conteúdo e XUIDs que gerariam caminhos perigosos são recusados (`..`, separadores, `:`, não-ASCII, > 42) | `IsSafeContentName`, `IsValidXuid`, `SaveRoot` |

Nenhuma regra grava em disco, migra, renomeia ou converte saves.

## Testes em cópias isoladas (8 cenários)

Cada cenário monta `minitest::FreshDir("identidade/cN")/dados/B13EBABEBABEBABE/58410955/00000001/BanjoSave.bin/savegame.dat`
com uma **cópia** de um save do corpus do projeto (`_audit/out/m04/B/corpus-reais`, só lido) e confere o
SHA-256 da árvore antes/depois (`HashTree`, BCrypt):

| Cenário | Resultado |
|---|---|
| 1 sem conta: save achado no caminho de sempre | PASS |
| 2 com conta online: pasta do save não muda; pasta do XUID online nunca criada | PASS |
| 3 `XamUserGetXUID`: online só com o tipo online pedido | PASS |
| 4 `XamContentGetCreator`: mantém original; sem original → recusa instalar | PASS |
| 5 troca de login em jogo não anunciada | PASS |
| 6 logout volta ao perfil local sem mexer no save | PASS |
| 7 XUID inválido e nomes perigosos recusados | PASS |
| 8 10 entradas/saídas de conta: cópias e corpus intactos (mesmo SHA-256) | PASS |

Pasta pessoal (`Documentos\My Games\Banjo-Tooie XBLA`): **nunca usada** pelos testes; a bateria fotografa-a
(só leitura) no início e no fim (`REGRESSION_REPORT.md`).

## No runtime real

Sonda (`identidade`): XUID do perfil do runtime = `B13EBABEBABEBABE` = XUID de conteúdo.

## Ainda não verificado

- Reação do jogo a `XN_SYS_SIGNINCHANGED` durante a partida (NOT_VERIFIED; política: não anunciar).
- Comportamento com conta real do RexLiveless (BLOCKED_LICENSE: o upstream não é compilado no jogo).
- Se o Banjo monta caminhos de conteúdo com o XUID de `XamUserGetSigninInfo` (00B §3 risco 3): a regra 1
  cobre o lado do port; teste com conta real pendente.
