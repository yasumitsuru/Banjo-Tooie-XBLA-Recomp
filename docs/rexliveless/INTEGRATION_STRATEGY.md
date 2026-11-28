# Estratégia de integração — Missão 00B

Data: 2026-11-28. Escolha fundamentada em `SDK_COMPATIBILITY.md`, `COMPATIBILITY_MATRIX.md`,
`PROFILE_XUID_SAVES.md`, `ACHIEVEMENTS_PLAN.md` e `SECURITY_AND_LICENSE.md`. Não executada.

## 1. Comparação

Notas qualitativas (sem percentuais). "SDK" = fork local `1830775`.

| Critério | A — Direta | B — Camada de compatibilidade | C — Backport seletivo no SDK | D — Adaptar o RexLiveless | E — Migrar o SDK (v0.11) |
|---|---|---|---|---|---|
| Viabilidade técnica | **não compila** (APIs ausentes) | alta | alta | alta | possível, mas reescreve o port |
| Quantidade de mudanças | — | média (código nosso, isolado) | média (no SDK) | pequena–média (no RexLiveless) | muito grande (16 commits do port + camada de PC sobre API nova) |
| Risco de regressão | — | baixo (fora do caminho do jogo, desligável) | médio (SDK é a base de tudo: vídeo, 60 FPS, saves) | baixo–médio | **alto** (perde correções como `vaddsws`, `host_vsync`, journal de saves) |
| Manutenção futura | — | média (adaptador acompanha o upstream) | ruim (fork do SDK mais distante do público) | média (patches a reaplicar) | boa no longo prazo, cara agora |
| Desempenho | igual | igual | igual | igual | desconhecido |
| Saves | — | preservados (sem tocar no VFS/perfil) | risco se mexer em XAM | preservados | risco alto |
| Conquistas | — | adaptador sobre `pc::achievements` | backport do gerenciador do upstream criaria 2ª fonte da verdade | patch para usar o callback do port | API nova inteira |
| Controles | — | `SetBlockedCallback` (já existe) | backport de `WantsUIInputMode` | patch pequeno | — |
| Tradução | — | tabela do port | — | patch nos textos | — |
| Portabilidade | — | `data_dir` relativo | — | — | — |
| Segurança | — | camada pode impor regras (https, token) | — | patches | — |
| Licenciamento | depende de permissão | depende de permissão (patches mínimos) | idem | depende de permissão para **modificar** | idem |
| Rollback | — | trivial (opção de build `OFF`) | difícil (SDK) | fácil (patches) | difícil |

## 2. Decisão

**Estratégia selecionada: B + D (camada de compatibilidade no port, com adaptações mínimas e registradas no
RexLiveless fixado em `ded903c`). Sem C e sem E.**

Justificativa:

1. As lacunas do SDK são **acréscimos isolados** (gerenciador de conquistas, cache de ícones,
   `WantsUIInputMode`, nomes/constantes) — `COMPATIBILITY_MATRIX.md`. Todas podem ser satisfeitas fora do SDK
   por um cabeçalho de compatibilidade e adaptadores no `banjotooie-recomp/src/liveless/`.
2. O SDK local carrega correções específicas do Banjo (codegen `vaddsws`, `host_vsync`, `video_mode_fixed`,
   journal de saves, VBlank sem trava) que a estratégia E poria em risco; a missão pede preservá-las.
3. A estratégia C criaria uma segunda fonte da verdade de conquistas no SDK e afastaria o fork do público.
4. Patches no RexLiveless (D) são necessários de qualquer forma para: interruptor global (`guest::Enabled`),
   tradução, `try/catch`, leitura de estatísticas assíncrona ou bloqueada, `https` obrigatório e desligar o
   envio de ícones. Ficam numa pasta `patches/` com um arquivo por mudança.
5. A interceptação de imports foi provada no link (`_audit/out/m00b/linktest/`), então não é preciso mexer
   no mecanismo de importação do SDK.
6. Rollback simples: com a opção de build desligada o exe é o mesmo de hoje.

Condicionante não técnica: **B e D exigem permissão para modificar/incorporar** (o código não tem licença).
Sem ela, só é possível um protótipo local, isolado, para estudo — nada commitado no repositório público
nem distribuído (`SECURITY_AND_LICENSE.md` §4).

## 3. O que fica fora

- PR8/`masterspike52` `latest-sdk` (API do SDK novo).
- Multiplayer online, convites e System Link (o Banjo não usa a rede do título).
- RexGlass até o Guide funcionar (missão própria, opcional).
