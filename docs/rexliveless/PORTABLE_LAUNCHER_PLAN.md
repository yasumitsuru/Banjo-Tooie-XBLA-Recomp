# Launcher portátil e RexLiveless — Missão 00B

Data: 2026-11-28. Caminhos relativos à raiz `app/`. Nenhum arquivo do launcher foi alterado. (Frente do
subagente 04, interrompido por limite de uso da API; concluída pelo orquestrador.)

## 1. Como o launcher monta as pastas hoje (FATO)

| Pasta da instalação portátil | Uso | Onde |
|---|---|---|
| `bin\` | executável do jogo e `rexruntime.dll` (diretório de trabalho do jogo) | `launcher/Core.cs` (`Paths.Bin`, `WorkingDirectory=Paths.Bin`, linha 163) |
| `dados\` | saves, `pc_settings.toml`, `conquistas.txt`, backups, logs de sessão (`dados\logs`) | `Core.cs:39,46` → `--user_data_root` (`Core.cs:247`) |
| `cache\` | cache de shaders | `Core.cs:40` → `--cache_path` |
| `config\launcher.ini` | opções do launcher (inclui `idioma`) | `Core.cs:42` |
| `logs\` | logs do launcher | `Core.cs:43` |
| pasta do jogo do usuário | **o usuário fornece** a cópia descompactada (PT-BR ou global) | `--game_data_root`; validação por `--preflight_only --boot_report` + SHA-256 (`Core.cs:163`, `docs/LAUNCHER-RELATORIO.md`) |

O launcher também **exporta e importa** a pasta `dados\` como ZIP (`Core.cs:419`, "dados-antes-da-importacao-…zip").

## 2. Onde o RexLiveless guardaria os dados (FATO no `ded903c`)

- `Config::data_dir`, padrão `<pasta do executável>/guide` (`src/guide.cpp:73-75`) → no portátil, `bin\guide\`
  (seria apagado/substituído numa atualização do `bin\`).
- `REXGLUE_GUIDE_DATA` sobrepõe (`guide.cpp:74`).
- Conteúdo: `account.json` com **`server`, `token` (de sessão, em texto puro), `gamertag`, `xuid`,
  `gamerpic`** (`src/server_backend.cpp:1005-1025`); `preferences.json` (sons, pop-ups, modo, tema); caches
  de gamerpics e imagens de tema; `player2..4\` para outros jogadores (`guide.cpp:277`). A **senha não** é
  gravada (só enviada no login, `server_backend.cpp:123-131`).
- Não há criptografia (nem DPAPI) do token.

## 3. Plano de armazenamento relativo

| Dado | Destino proposto | Motivo |
|---|---|---|
| Conta (`account.json`) | `dados\guide\account.json` | segue o jogador junto com os saves; nunca em `bin\` |
| Preferências e temas | `dados\guide\preferences.json`, `dados\guide\themes\` | idem |
| Caches (gamerpics, ícones, imagens de tema) | `cache\guide\` | descartável; fora da exportação de `dados\` |
| Logs do Guide | no registro de sessão do port (`dados\logs\sessao-*.txt`) | um lugar só |
| Conquistas | continuam em `dados\conquistas.txt` (port) | fonte da verdade (`ACHIEVEMENTS_PLAN.md`) |
| Gamerpics enviados pelo jogador | `dados\guide\` | dado do jogador |

Implementação (futura): o port passa `Config::data_dir = <user_data_root>/guide` no `Install`, e um cvar
`rexliveless_cache_dir` ligado a `--cache_path`. Nada de variável de ambiente para o produto.

## 4. Ligar e desligar

1. **Build:** opção CMake `BANJO_WITH_REXLIVELESS` (padrão `OFF` enquanto não houver licença); com `OFF`, o
   exe é idêntico ao de hoje.
2. **Execução:** cvar/argumento `--rexliveless=false|true` (padrão `false`). Desligado: `Install` não roda e
   cada substituição `__imp__` chama o original imediatamente (camada fina do port por cima do RexLiveless).
3. **Launcher:** caixa "Xbox Guide (RexLiveless) — beta" nas opções, que grava em `config\launcher.ini` e
   passa o argumento; texto em PT-BR/EN via `launcher/Lang.cs`. Aviso na primeira ativação: conta num
   serviço de terceiros, o que é enviado (`SECURITY_AND_LICENSE.md` §5) e que o jogo funciona sem isso.
4. **Menu de PC (opcional):** linha nas CONFIGURAÇÕES DE PC com o mesmo cvar (aplica no próximo início).

## 5. Credenciais ao mover a pasta

- Copiar a pasta portátil para outro PC leva o `token` junto: quem tiver a cópia entra na conta. Mitigações
  propostas: (a) a exportação de `dados\` do launcher **exclui** `dados\guide\account.json` por padrão (com
  aviso); (b) opcional: proteger o token com DPAPI do usuário do Windows (deixa de funcionar em outro PC/
  usuário → pede login de novo, que é o comportamento seguro); (c) botão "sair da conta" no launcher, que
  apaga o token local.
- O README da instalação portátil deve avisar para não compartilhar `dados\guide\`.

## 6. Garantias que não mudam

- O usuário continua fornecendo a **própria** cópia descompactada do Banjo-Tooie XBLA; o pacote não leva
  arquivos do jogo nem do RexLiveless sem licença.
- A validação do jogo (`--preflight_only`, SHA-256) não depende do RexLiveless.
- Os testes do launcher (`python -I tools/launcher/testar_launcher.py --jogo <pasta>`, 64/64 em 2026-11-17)
  ganham casos: opção desligada por padrão, argumento passado, exportação sem token.
