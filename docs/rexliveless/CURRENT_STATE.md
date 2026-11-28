# Estado atual do projeto — Missão 00B

Data: 2026-11-27. Caminhos relativos à raiz do repositório (`app/`). Esta missão não repete a
Missão 00: só confirma o que mudou desde ela e o que importa para o RexLiveless. Resultados de teste
citados aqui são **históricos** (Missão 00, mesma data), salvo indicação.

## 1. Repositório

| Item | Valor |
|---|---|
| Raiz real | `app/` (o workspace acima dela é do Craft Anything; um repositório Git vazio) |
| Branch | `port-pc-4k60`, rastreando `origin/port-pc-4k60` (0/0) |
| HEAD | `d4efda554dd03c03a62d99d5a5b937041535f52b` — só acrescentou `docs/MISSAO_00_AUDITORIA.md` sobre `48f1d09` |
| Commit-base auditado na Missão 00 | `48f1d0934839911e931f11073ce4c0299c3b0340` |
| Remoto | `origin` = GitHub `yasumitsuru/Banjo-Tooie-XBLA-Recomp` (visibilidade não reverificada nesta missão) |
| Commits sobre `master` | 48 (`master` = `cbe6da8` = `origin/master`) |
| Outras branches locais | `missao-01-port-nativo`, `missao-02-traducao`, `backup/pre-rexliveless-20261127-000849` |
| Tags | `v0.1.0`, `v0.1.1`, `launcher-v1.0.0`, `launcher-v1.0.1`, `checkpoint/pre-rexliveless-20261127-000849`, **`checkpoint/pre-rexliveless-00b-20261127-104845`** (nova, local) |
| Refs de checkpoint | 10 em `refs/checkpoints/*` (histórico das missões; locais) |
| Identidade Understory | `.understory-project-id` = `project-42039e52-0c7a-4f45-89f6-fbf393f6e15f` (ignorado pelo Git) |

### 1.1 SDK (`rexglue-sdk/`, submódulo)

| Item | Valor |
|---|---|
| Commit | `1830775575317a887f360fc026c1a399e10ace72` (`v0.8.0-21-g1830775`), branch `ptbr-port-banjo3` |
| Remotos | `banjo` = fork `yasumitsuru/Banjo-Tooie-XBLA-Recomp-rexglue-sdk` (URL do `.gitmodules`); `origin` = `iron-jay/rexglue-sdk` |
| Base pública | `035aa253bdf8ad5bbf419b5b150a7be35189bf4f` (`iron-jay/rexglue-sdk` `main`) |
| Upstream público atual | `rexglue/rexglue-sdk` `ebac1cf0` "Release v0.11.0" (o fork local está três versões menores atrás) |
| Licença | BSD-3-Clause |

Os 16 commits locais sobre `035aa25` (todos específicos do port):

| Commit | Data | Assunto |
|---|---|---|
| `998f522` | 11-07 | port inicia: codegen PT-BR, ganchos 60 FPS/Draw Distance, configurações de PC, `--screenshot/--self-test` |
| `c2968a3` | 11-07 | volume geral e ajustes de gamepad |
| `379978b` | 11-08 | `host_present_fps_cap` e estatísticas de frametime |
| `8427756` | 11-08 | presenter repete quadros das cenas a 30 FPS |
| `fff4ba9` | 11-08 | VBlank do convidado com waitable timer |
| `35bfd0d` | 11-08 | ganchos mid-asm com `lr`; `InputSystem::SetBlockedCallback` |
| `37d93db` | 11-08 | viagem entre mundos no início do quadro; sondas; gamepads reais no menu |
| `57cff84` | 11-09 | `GetKeystroke` continua no próximo driver |
| `d65a999` | 11-12 | relógio sem trava e vblank que sai no desligamento |
| `f59f140` | 11-13 | `host_vsync` (sem tearing) |
| `c37e63a` | 11-13 | journal de escrita (`savegame.dat.port-prev`) |
| `1bf6e6d` | 11-14 | aviso do `XGIUserWriteAchievements` ao app (`SetAchievementWrittenCallback`) |
| `38f7885` | 11-14 | modo de vídeo do console fixo |
| `e4c6100` | 11-16 | codegen: `vaddsws` |
| `edcfc32` / `1830775` | 11-17 | `guest_vblank_divisor` e o revert (rejeitado pela pessoa) |

## 2. Alterações locais não commitadas

Duas, ambas de medição (frame pacing do `--self-test`), feitas pelas rodadas automáticas da
Missão 00: `rexglue-sdk/src/ui/presenter.cpp` e `banjotooie-recomp/src/pc/pc_automation.cpp`.
Mais os links simbólicos materializados de `libmspack`/`o1heap` e os não rastreados
`docs/rexliveless/` e `_audit/missao00/`. Detalhes, origem e proteção: `CHECKPOINT_VALIDATION.md`.
O `.gitmodules` do projeto tem `ignore = dirty`, então `git status` do projeto não denuncia a
alteração dentro do SDK — é preciso olhar `git -C rexglue-sdk status`.

## 3. Arquitetura relevante para o RexLiveless

```
banjotooie.exe (out/native)                       rexruntime.dll (SDK: kernel, XAM, GPU D3D12, UI, input, áudio)
├─ código recompilado generated/ (sub_8XXXXXXX)  ──chama──▶ imports __imp__Xam*/Xe*/Nt*/… (181 usados)
├─ src/banjotooie_app.* (subclasse de rex::ReXApp: preflight, vídeo, menus de PC, F1)
├─ src/pc/* (camada de PC: ganchos, menu na página 7, saves, conquistas, idioma, automação)
└─ (futuro) RexLiveless: fontes compiladas DENTRO do exe, definindo __imp__Xam* para vencer o runtime
```

- O jogo usa 181 imports `__imp__*` (`_audit/out/m00b/agente-01/game_imp_used.txt`). O RexLiveless
  `ded903c` define 46; **11** estão na interseção (`rl_imp_used_by_game.txt`): `XamUserGetSigninState`,
  `XamUserGetSigninInfo`, `XamUserGetXUID`, `XamUserGetName`, `XamContentGetCreator`,
  `XamInputGetState`, `XamShowSigninUI`, `XamShowGamerCardUIForXUID`, `XamUserCreateStatsEnumerator`,
  `XMsgInProcessCall`, `XMsgStartIORequest`. **Nenhum** `NetDll_*`/`XNet*` é usado pelo jogo.
- Dos 26 cabeçalhos `rex/…` que o RexLiveless inclui, 24 existem no SDK local; faltam
  `rex/system/achievement_manager.h` e `rex/ui/overlay/achievement_icon_cache.h` (este entrou no
  rexglue público no commit `a7351450` "feat(ui): add achievement icon cache").
- Menu de PC: página 7 do menu do próprio jogo (START → AJUDA E OPÇÕES → CONFIGURAÇÕES DE PC), F1,
  Shift+F1 (overlay ImGui), F3 (estatísticas), F4 (configurações do SDK). Precisa ser preservado.
- Conquistas: `src/pc/pc_achievements.*` + aviso `SetAchievementWrittenCallback` do SDK (`1bf6e6d`).
- Saves: formato original, journal `.port-prev`, backups, pasta do usuário escolhida pelo jogo ou
  por `--user_data_root` (launcher portátil).

Análise detalhada: `SDK_COMPATIBILITY.md`, `COMPATIBILITY_MATRIX.md`, `PROFILE_XUID_SAVES.md`,
`ACHIEVEMENTS_PLAN.md`, `UI_INPUT_LOCALIZATION.md`.

## 4. Resultados de referência (históricos, Missão 00, 2026-11-27)

| Verificação | Resultado | Observação |
|---|---|---|
| Build `tools/build_native.cmd` | PASS (exit 0) | build incremental com gerados existentes e árvore com as alterações locais |
| Smoke `tools/smoke_port.ps1` | PASS 8/8 | captura 3840×2160 |
| `--self-test` | PASS 10/10 | 2560×1440; 59,6 FPS; 16,78 ± 1,71 ms (máx. 33,0 ms); com as alterações locais |
| Tradução `tools/test_traducao.ps1` | PASS; regressão visual 15/15 | |
| Integridade dos 36 arquivos originais | PASS 36/36 | |
| 4K/60 sustentado | PARCIAL | 4K e 60 FPS medidos em execuções diferentes |

Nesta Missão 00B não foram feitos build, smoke nem self-test (não exigidos; o código não mudou).
A integridade dos originais é reconferida no fim (`FINAL_REPORT.md`).

## 5. RexLiveless no projeto hoje

Não há código, submódulo, dependência, gancho nem build do RexLiveless no projeto; `docs/rexliveless/`
tinha só o relatório de checkpoint. Classificação e evidências em `UPSTREAM_AUDIT.md` (seção de
integração preexistente).
