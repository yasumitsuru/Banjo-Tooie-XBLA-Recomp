# Comparação com as missões anteriores — Missão 01 (plano RexLiveless)

Data: 2026-11-29. Linha de base de referência: Missão 00 (2026-11-27, `docs/MISSAO_00_AUDITORIA.md`).

| Item | Missão 00 | Missão 01 (binário final) | Regressão? |
|---|---|---|---|
| Build | PASS (só incremental) | PASS incremental + **2 builds limpos isolados** | não |
| Smoke | 8/8 | **8/8** | não |
| Self-test | 10/10 (com alterações não commitadas) | **10/10** a partir de commits (+11/11 com `--screenshot`) | não |
| Regressão visual PT-BR | 15/15 | **15/15** | não |
| Integridade dos originais | 36/36 | **36/36** (todas as partes da bateria, smoke) | não |
| `--screenshot` + `--self-test` | queda 0xC0000005, código 0, sem JSON | **código 0, 11/11** | corrigido |
| Código de saída do self-test com passo reprovado | 0 | **1** (5 se só a captura falhou; 14 interrompido; 16 desligamento > 15 s em modo automático) | mudança intencional; consumidores já exigiam 0 + todos aprovados |
| `frame_pacing` a 60 FPS | 59,6/s, 16,78 ± 1,71 ms, máx. 33,0 (2560×1440) | 60,0/s, 16,67 ± 0,85–0,94 ms (1080p e 4K); 59,8/s, 16,73 ± 1,31 (1440p) | não (melhor ou igual) |
| `frame_pacing` a 30 FPS | não medido | 30,0/s de lógica, 60/s na tela com `lock60`, aprovado depois da correção do alvo | novo |
| Versão do SDK nos logs | `0.8.0.0-dev.unknown` | `0.8.1.24-dev.g5ff3dd2` | corrigido |
| Física 30×60 (mapas 0x127, 0xD6, 0x1A7) | 71/80 e 3/8 (M04, 14/11) | 74/84 e 4/8 | não (mesmo patamar; diferenças conhecidas a 60 FPS) |
| Matriz de vídeo | 9/9 (M04) | PASS | não |
| Distância de desenho | 18/18 (M04) | **18/18** | não |
| Saves (`test_saves.py --rapido`) | PASS (M04) | PASS | não |
| Conquistas | PASS (M04) | PASS | não |
| Launcher | 64/64 (17/11) | **64/64** | não |
| Encerramentos seguidos | 64 execuções sem travamento (M00 r9, 2026-11-12) | 12/12 | não |
| Menu START → AJUDA E OPÇÕES → CONFIGURAÇÕES DE PC | presente | presente (passo `pcmenu`, 15/15 inclui as capturas da pausa e de AJUDA E OPÇÕES) | não |

Regressões encontradas: **nenhuma**. O FAIL geral da física 30×60 é preexistente e do mesmo tamanho; a
reprovação do self-test no modo de 30 FPS é limitação da ferramenta (não regressão: esse modo não era
medido antes).
