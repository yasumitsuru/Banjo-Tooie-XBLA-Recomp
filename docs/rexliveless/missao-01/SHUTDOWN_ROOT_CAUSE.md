# Crash de `--screenshot` + `--self-test` — causa-raiz e correção (Missão 01)

Data: 2026-11-28. Caminhos relativos à raiz `app/`. Evidências em `_audit/out/m01/crash/`.

## 1. Sintomas (reproduzidos com o binário anterior à correção)

Comando (perfil isolado): `out/native/banjotooie.exe --game_data_root "../Banjo Tooie BR" --user_data_root <iso>/user
--cache_path <iso>/cache --audio_mute --screenshot <iso>/shot.png --self-test <iso>/self_test.json`
(`_audit/out/m01/crash/rep1/`).

| Observado | Valor |
|---|---|
| Duração / código de saída | 5 s / **0** |
| `shot.png` | gravado (3840×2160, 24,9 MB) |
| `self_test.json` | **ausente** |
| Relatório de falha | `user/crashes/crash-20261128-135242.txt`: **0xC0000005**, leitura em `0x0000000000000008`, thread 15464 iniciada pelo `ucrtbase` (thread de `std::thread`), quadros rotulados `sub_822FA358` |
| Log da sessão | captura aos 130 quadros → `exit_requested: codigo 0: captura de tela concluida` → `guest_thread_exit` → `shutdown` → falha |

## 2. Causa-raiz

1. **Dois donos para `--screenshot`.** Neste projeto a captura pertence ao app
   (`banjotooie-recomp/src/banjotooie_app.cpp`, `TakeScreenshotOnUiThread`): depois de `--screenshot_frames`
   (120) quadros ela grava o PNG e chama `RequestExitOnUiThread(0, "captura de tela concluida")`, a menos
   que `--smoke_seconds` esteja ativo. A automação (`pc_automation.cpp`, `ParseCommandLine`) só consome o
   argumento ("--screenshot fica com a implementacao da Missao 01") e roda o `--self-test` numa
   `std::thread` **desanexada** (`Start`), que leva ~70 s e termina o processo ela mesma (`Finish` →
   `TerminateProcess` com o código do resultado).
2. Com as duas opções, o app pedia a saída aos ~2 s. A janela fechava, o runtime desligava e o `main`
   retornava 0: a CRT rodava os destrutores de objetos globais **enquanto a thread do self-test ainda
   executava** (lendo estado do jogo e do port) → acesso a objeto já destruído (leitura em `0x8`).
3. O filtro de exceção do port (`pc_crash.cpp`, `OnUnhandled`) chegou a gravar o relatório (FATO), mas não
   houve minidump nem a linha "FALHA" no stderr que o filtro seguinte (`port_diagnostics.cpp`,
   `CrashFilter`) escreveria antes de encerrar com o código da exceção (FATO). INFERÊNCIA: o fim normal do
   processo (`ExitProcess(0)` depois do `main`) terminou as outras threads no meio do filtro — por isso
   **código 0, sem minidump e sem JSON** (o cão de guarda de 80 s do self-test também morreu junto).
4. Os rótulos `sub_822FA358` na pilha não são confiáveis: o mapa de `pc_crash` associa um endereço do
   executável à função do jogo mais próxima abaixo dele; `sub_822FA358` tem uma definição forte no código do
   host (`src/main.cpp`), então endereços de código do host próximos recebem esse nome (INFERÊNCIA; ver a
   revisão do subagente 03 em `FINAL_REPORT.md`).

Classificação: problema de **ciclo de vida/propriedade da saída** (não de D3D12 nem de memória do jogo):
dois caminhos de encerramento sem coordenação e uma thread desanexada que sobrevive ao `main`.

## 3. Correção (commits `b459986` e `3543836`, menor alteração estrutural)

| Mudança | Onde |
|---|---|
| `pc::automation::OwnsExit()`: verdadeiro enquanto há `--self-test`; a captura do app **não encerra** nesse caso, só registra o resultado com `NoteScreenshot(ok, detalhe)` | `src/pc/pc_automation.{h,cpp}`; `src/banjotooie_app.cpp` (`TakeScreenshotOnUiThread`) |
| O self-test acrescenta o passo `screenshot` ao relatório quando `--screenshot` foi pedido (aprovado/reprovado com o detalhe da captura; reprovado se ela não aconteceu) | fim do self-test em `pc_automation.cpp` |
| Código de saída do self-test: **0** só com todos os passos aprovados; **1** se algum reprovar; **5** se só a captura falhou | idem |
| Saída pedida pelo app durante o self-test (janela, `--smoke_seconds`, tempo limite): `AbortRun` grava o relatório com o que já foi medido + passo `interrupted` reprovado e encerra com o código pedido ou **14** (`kExitAutomationInterrupted`; o 6 já era a opção de teste inválida do app) | `RequestExitOnUiThread`; `pc_automation.cpp` (`AbortRun`) |
| Janela fechada de fora (X, Alt+F4, `WM_CLOSE`) durante o self-test: um ouvinte de janela (o `OnClosing` do `ReXApp` é privado) chama o mesmo `AbortRun` | `src/banjotooie_app.{h,cpp}` (`SelfTestCloseListener`) |
| `Finish` de disparo único: o primeiro a terminar decide o código; o `AbortRun` espera o fim do teste quando o relatório já foi gravado | `pc_automation.cpp` |
| Cão de guarda de 15 s do desligamento: numa execução **automática**, sai com **16** (`kExitShutdownTimeout`) em vez do 0 pedido; na execução normal do jogador, o código pedido (inalterado) | `RequestExitOnUiThread`; `src/port_diagnostics.h` |

Revisão independente (subagentes 03 e 05, somente leitura) confirmou a causa (`~KernelState` zera o ponteiro global, `rexglue-sdk/src/system/kernel_state.cpp:204-205`; `memory_` fica no deslocamento 0x8) e motivou os ajustes de `3543836`. Limitação que fica: as sondas `--probe-*` combinadas com `--screenshot` ou `--smoke_seconds` não são cobertas por `OwnsExit` (ferramentas manuais; a thread da automação continua desanexada, sem parada coordenada).

Nada foi mascarado: o filtro de falhas continua igual; os critérios dos passos não mudaram; a combinação de
opções passou a funcionar em vez de ser rejeitada.

## 4. Verificação (binário corrigido)

| Caso | Esperado | Obtido | Evidência |
|---|---|---|---|
| `--screenshot` + `--self-test` | 0, JSON com 10 passos + `screenshot`, sem falha | **0**, 70 s, **11/11** aprovados, `shot.png` 2560×1440, nenhuma pasta `crashes` | `_audit/out/m01/crash/fix1/` |
| captura impossível de gravar (caminho com um arquivo no lugar da pasta) | 5, `screenshot` reprovado, demais aprovados | **5**, 10/11 (só `screenshot` reprovado) | `crash/neg_shot2/` |
| saída pedida no meio (`--smoke_seconds 12` + `--self-test`) | ≠ 0, JSON com `interrupted` | **14** (binário final; 6 antes da revisão), 14 s, 3 passos, último `interrupted` | `testes_saida/interrompido/` |
| janela fechada aos 25 s (`taskkill` sem `/F`) | 14, JSON com `interrupted` | **14**, 3 passos, nenhum relatório de falha | `crash/fechar_janela/` |
| laço de 12 encerramentos (`--screenshot --screenshot_seconds 6`) | 12/12 código 0, sem travamento | **12/12**, 7,6–9,1 s cada | `testes_saida/resumo.txt` |
| caminho cujas pastas não existem | o gravador cria as pastas: captura OK | 0, `screenshot` aprovado | `crash/neg_shot/` |

Os consumidores do código de saída do self-test já exigem "código 0 **e** todos os passos aprovados"
(`tools/m04/bateria.py:77-81`, `tools/launcher/testar_launcher.py:219-226`), então a mudança não os quebra.
A regressão completa com o binário final está em `TEST_RESULTS.md`.
