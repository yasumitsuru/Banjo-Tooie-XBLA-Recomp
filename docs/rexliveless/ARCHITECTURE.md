# Arquitetura proposta — RexLiveless no Banjo-Tooie PT-BR Recompiled

Data: 2026-11-28. Caminhos relativos à raiz `app/`. Proposta; nada foi implementado. Base: documentos desta
pasta (compatibilidade, perfis/saves, conquistas, UI, offline, segurança, launcher).

## 1. Princípios

1. **O jogo e o SDK do port continuam donos de tudo o que já fazem**: saves, conquistas locais, idioma,
   menu de PC, vídeo, entrada. O RexLiveless é um complemento opcional.
2. **Desligado por padrão**, em dois níveis: opção de build (`BANJO_WITH_REXLIVELESS`, padrão `OFF`) e
   interruptor em tempo de execução (`--rexliveless`, padrão `false`).
3. **Mínimo de mudança no SDK** (nenhuma, se possível) e **mínimo de mudança no RexLiveless** (patches
   pequenos, registrados, sobre a revisão fixada `ded903c`).
4. Toda adaptação fica numa **camada de compatibilidade do port**, com dono único e testes.
5. Sem rede na thread do jogo; sem efeito local de nada que venha do servidor.

## 2. Componentes

```
app/
├─ banjotooie-recomp/
│  ├─ src/banjotooie_app.*            (existente) chama a ponte quando a opção está ligada
│  ├─ src/pc/*                         (existente) dono de saves, conquistas, idioma, menu de PC
│  └─ src/liveless/                    (NOVO — camada do port, código nosso)
│     ├─ liveless_bridge.{h,cpp}       Install/Shutdown/IsOpen protegidos pelo interruptor; Config portátil
│     ├─ liveless_compat.h             aliases e constantes que faltam no SDK local
│     │                                (copy_and_swap_truncating, X_USER_XUID_ONLINE, X_ONLINE_FRIEND…)
│     ├─ achievement_adapter.{h,cpp}   interface do gerenciador de conquistas do upstream,
│     │                                alimentada por pc::achievements (fonte da verdade)
│     ├─ icon_cache.{h,cpp}            ícones de conquista a partir do XDBF
│     ├─ guard.{h,cpp}                 verificação dos 46 originais; desliga tudo se faltar um
│     └─ locale/{ptbr,en}.*            tabela de textos do Guide
├─ thirdparty/RexLiveless/             (NOVO, só com licença) cópia fixada em ded903c + patches/
└─ rexglue-sdk/                         sem mudança (preferência); backport mínimo só se inevitável
```

## 3. Fluxos

### 3.1 Inicialização

`OnConfigureFonts` → base + `ConfigureFonts` (só se ligado) · `OnCreateDialogs` → diálogos do port →
`guard::CheckOriginals()` → `rexglue_guide::Install(this, drawer, cfg)` com:
`title_name = "Banjo-Tooie"`, `data_dir = <user_data_root>/guide`, `immediate_drawer = immediate_drawer()`,
`sign_in_at_startup = []{ return false; }`, `show_setting` (esconde vídeo/janela/apresentação/sessão),
`save_settings` (gravação do port), `leaderboard_block` (motivo enquanto as classificações estiverem
fechadas), `on_quit` (mesmo caminho de "SAIR PARA O DESKTOP"), sem `game_frame` na primeira versão.

### 3.2 Entrada

`SetBlockedCallback([]{ return pc::menu::BlocksGameInput() || liveless::IsOpen(); })`; F10
(`bind_guide`); `guide_button` ligado só com o interruptor; `SetKeyboardPad` alimentado pelo mapeamento de
teclado do runtime; ao abrir fora de cena, pausa do próprio jogo.

### 3.3 Substituições de imports

Com o interruptor desligado, cada `__imp__` do RexLiveless chama o original na primeira linha (patch pequeno
num ponto único: `guest::Enabled()`), deixando o exe com comportamento idêntico ao de hoje. Com ligado e sem
conta: o próprio código do RexLiveless já cai no original.

### 3.4 Conquistas

`xgi_app (0x000B0008)` → `pc::achievements::OnWritten` (grava `conquistas.txt`) → lista de ouvintes do
port → `achievement_adapter` → evento para o Guide (toast em PT-BR, envio). `ListAchievements`/`IsUnlocked`
/`GetUnlockTime` do adaptador leem o XDBF e `conquistas.txt`.

### 3.5 Encerramento

`OnShutdown` → `liveless::Shutdown()` (com tempo limite) → resto do encerramento do port; o watchdog de 15 s
continua como rede de segurança.

## 4. Dados

| Dado | Dono | Local |
|---|---|---|
| saves, backups | jogo + camada de PC | `<user_data>/B13EBABEBABEBABE/58410955/…`, `<user_data>/backups` |
| conquistas locais | `pc::achievements` | `<user_data>/conquistas.txt` |
| conta, preferências do Guide | RexLiveless | `<user_data>/guide/` (fora da exportação padrão) |
| caches do Guide | RexLiveless | `<cache>/guide/` |
| opções (incl. interruptor) | `pc_settings` / launcher | `<user_data>/pc_settings.toml`, `config\launcher.ini` |

## 5. Pontos de extensão futuros (não agora)

- **DLSS/upscaler:** nada nesta arquitetura toca no presenter além de, opcionalmente, um passe de desfoque
  para o fundo do Guide; o caminho de resolução interna/saída fica igual, preservando a futura inserção de
  um upscaler.
- RexGlass: `rexglass_attach` depois do Guide funcionando (Missão 12).
- `AddMenu`: blade "Banjo-Tooie" com atalhos (só depois de decidir não duplicar opções).

## 6. Recomendações de segurança e teste incorporadas

Token fora da exportação; `https://` obrigatório fora de `127.0.0.1`; `try/catch` em toda thread do Guide;
leitura de estatísticas assíncrona ou bloqueada; envio de ícones do jogo desligado; consentimento na
primeira ativação; verificação dos originais na inicialização; testes sempre em pastas isoladas; servidor
falso local para os testes automáticos.
