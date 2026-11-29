# Linha de base de desempenho e frame pacing — Missão 01 (plano RexLiveless)

Data: 2026-11-29. Caminhos relativos à raiz `app/`. Binário final (`74682a7`, SDK `5ff3dd2`). Dados brutos
em `_audit/out/m01/perf/` (uma pasta por configuração: `self_test.json`, `counters.json`, `run.json`,
`user/logs/sessao-*.txt`) e o resumo em `_audit/out/m01/perf/resumo.json`/`resumo.txt`.

## 1. Método

- `_audit/out/m01/scripts/perf_run.ps1`: perfil isolado com `pc_settings.toml` fixo (`resolution`,
  `resolution_auto = false`, `internal_scale`, `fps60`), `--self-test` (e `--self-test-f1` nos modos de 30
  FPS, ver §3) e amostragem a cada 1 s dos contadores do Windows para o processo: CPU (tempo de processador
  / núcleos), RAM privada, GPU 3D (`\GPU Engine(pid_*engtype_3D)\Utilization Percentage`) e VRAM dedicada
  (`\GPU Process Memory(pid_*)\Dedicated Usage`). Uma amostra absurda de GPU (> 100%) foi descartada.
- Métricas do próprio port: passo `fps` (quadros do jogo e atualizações da lógica em 5 s de jogo livre),
  passo `frame_pacing` (apresentações do host: média ± desvio e máximo do frametime, quadros repetidos,
  redesenhos só da interface descartados; agora com todas as janelas listadas) e os blocos de desempenho do
  registro de sessão (`[sessao] desempenho:` a cada 30 s: média, p95, máximo, quadros > 33,4 ms, CPU,
  memória, VRAM).
- Janela do jogo: modo "Janela" do port (1763×992 no monitor 4K a 150% de escala); a resolução de saída e a
  interna seguem as opções (`PC video: resolution=… scale=…`).
- Máquina: RTX 5080, monitor 3840×2160 a 60 Hz, Windows 11; nada mais rodando durante as medições.

## 2. Resultados — 60 FPS (`fps60 = true`, padrão)

| Saída / interna | FPS jogo / lógica (jogo livre) | Apresentações na tela | Frametime host (média ± desvio, máx.) | Repetidos | Bloco final da sessão (média, p95, máx., >33,4 ms) | CPU | GPU 3D média (máx.) | RAM privada máx. | VRAM máx. |
|---|---|---|---|---|---|---|---|---|---|
| 1080p / 1440p (escala 2) | 60,0 / 60,0 | 60,0/s | 16,67 ± 0,85 ms, 18,8 | 0 | 16,80 ms, 19,47, 33,0, 0 | 21,7% | 9,1% (15,1) | 1321 MB | 617 MB |
| 1440p / 1440p (escala 2) | 59,8 / 59,8 | 59,8/s | 16,73 ± 1,31 ms, 32,9 | 0 | 16,73 ms, 19,15, 33,3, 0 | 21,9% | 9,2% (14,1) | 1319 MB | 617 MB |
| 4K / 4K (escala 3) | 60,0 / 60,0 | 60,0/s | 16,67 ± 0,94 ms, 19,7 | 0 | 16,76 ms, 19,17, 35,3, 1 | 21,6% | 15,2% (22,8) | 1769 MB | 997 MB |

Self-test 10/10 e código 0 nas três. **4K/60 na mesma execução:** saída/render 3840×2160 e 60,0 FPS com
16,67 ± 0,94 ms em jogo livre (janela de 5 s) — cumprido **neste trecho**; não é prova de 4K/60 sustentado
no jogo inteiro (cenas, mundos pesados, sessões longas), que segue PENDENTE (`unk_f254c06e094fb742`).

## 3. Resultados — 30 FPS original (`fps60 = false`)

| Saída / interna | FPS jogo / lógica (jogo livre) | Apresentações na tela | Frametime host | Repetidos em 5 s | Bloco de 30 s no título (média, p95, máx.) | CPU | RAM / VRAM máx. |
|---|---|---|---|---|---|---|---|
| 1080p / 1440p | 30,0 / 30,0 | 60,0/s | 16,67 ± 0,99 ms, 19,2 | 150 | — | 20% | 1270 MB / 605 MB |
| 1440p / 1440p | 30,0 / 30,0 | 60,0/s | 16,66 ± 0,99 ms, 18,7 | 150 | — | 20% | 1271 MB / 605 MB |
| 4K / 4K | 30,0 / 30,0 | 60,0/s | 16,67 ± 0,88 ms, 18,6 | 150 | 33,35 ms, 35,26, 82,6 | 21% | 1670 MB / 985 MB |

Leitura: o jogo roda a 30 quadros e 30 atualizações por segundo, como o original; com `lock60` (padrão) o
presenter mostra cada quadro duas vezes e a tela fica em 60 apresentações/s estáveis (150 repetidos em 5 s =
exatamente metade).

## 4. O que a medição mostrou sobre a automação

| Achado | Situação |
|---|---|
| O CSV por quadro do SDK (`--perf_log_csv`) só grava o cabeçalho neste build (a gravação por quadro vem do perfilador, desligado: Tracy OFF) | registrado; por isso não há **1% low** nem percentis por quadro além do p95 do registro de sessão (NÃO MENSURÁVEL com a instrumentação atual) |
| No modo de 30 FPS o passo `frame_pacing` comparava as 60 apresentações/s (corretas, com `lock60`) com o alvo 30 e reprovava | **corrigido** em `74682a7`: alvo das apresentações = 60 com `lock60`, o do jogo sem ele; medido de novo a 1080p/30: 60,0/s, 16,67 ± 0,92 ms, aprovado; no modo padrão nada muda |
| No modo de 30 FPS o `--self-test` não chega ao fim no orçamento (80 s; 120 s com F1): logos e navegação andam na velocidade do jogo (título aos 49 s contra ~14 s a 60) → passos `navigate` e `time_budget` reprovados, código 4 | limitação da ferramenta, documentada; não muda o jogo. Ajustar a navegação/orçamento para 30 FPS é missão futura |
| Cargas de mapa: um quadro de ~1,6 s (0xAF) nos dois modos | normal (carregamento); entra no "máximo" dos blocos de sessão |
| Distinção feita pela automação | apresentado pelo host (`frame_pacing`), lógica do jogo e quadros do jogo (`fps`), quadros repetidos, redesenhos só da interface descartados (300 em 5 s), VBlank do convidado a 60 Hz (`vsync`) e apresentação no retraço do monitor (`host_vsync`, sem tearing: "present on the monitor vblank (sync interval 1, no tearing)") |
| Resolução interna × saída | o passo `render` captura a imagem **interna** (2560×1440 com escala 2; 3840×2160 com escala 3); a saída segue a opção de resolução |

## 5. Critérios para futuras regressões

Com o mesmo método (`perf_run.ps1`, mesma máquina): em 60 FPS, ≥ 59,4/s no `fps` e no `frame_pacing`,
desvio < 2,5 ms, 0 repetidos, p95 do bloco final ≤ 20 ms; em 30 FPS, 30,0/s de lógica e 60/s na tela com
`lock60`; CPU, RAM e VRAM dentro de +10% dos valores acima. Isso é a linha de base para medir o impacto do
RexLiveless (Guide aberto/fechado) nas missões seguintes.
