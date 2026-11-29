# Resultados dos testes — Missão 02

Binário de homologação (build padrão, RexLiveless **desligado**): `out/native/banjotooie.exe`
SHA-256 `803d60d3…4be62d`, `rexruntime.dll` `7d662895…d36125` (`_audit/out/m02/binarios_homologacao.sha256`),
compilado do commit `7045e66` com a árvore limpa. Regressão completa: `_audit/out/m02/regressao/r2/`
(`regressao_m02.sh`, partes retomáveis, perfis isolados).

| # | Teste (§21 da missão) | Comando / ferramenta | Resultado | Evidência |
|---|---|---|---|---|
| 1 | Checkpoint | `checkpoint_m02.sh` | **PASS** (tags locais, 4 bundles verificados, restauração isolada, fsck) | `_audit/out/m02/checkpoint_20261129-005453.log` |
| 2 | Integridade do Git | `git fsck` (vivos e restaurados) | **PASS** | idem |
| 3 | Evidência de API/ABI | sonda `imports` + matriz | **PASS** 46/46 originais no `rexruntime.dll`; exe exporta 0 | `_audit/out/m02/sonda/r3/compat.json` |
| 4 | Compilação do upstream | `compilar_upstream.cmd` (`-fsyntax-only`) | **PARTIAL** 20/38 puro → **21/38** com shims; 4 lacunas G1–G4 | `_audit/out/m02/compile/{puro,com_shim_final}/` |
| 5 | Compilação dos adaptadores | `tools\test_rexliveless_compat.cmd` + `sintaxe.cmd` (`-Wall -Wextra`) | **PASS** sem avisos | `_audit/out/m02/testes_4.log` |
| 6 | Linkagem | build padrão + alvo de testes | **PASS** (core no jogo; glue só nos testes) | `_audit/out/m02/build_native_final.log` |
| 7 | Callbacks (conquistas) | testes `conquistas:`/`gerenciador:` + sonda `barramento` | **PASS** 17 casos (14 + 3); evento entregue em outra thread, `Publish` 8 µs | `_audit/out/m02/testes/resultado_final.json` |
| 8 | Identidade/XUID simulados | testes `identidade 1–8` + sonda `identidade` | **PASS** 8/8; XUID do runtime `B13EBABEBABEBABE` | idem |
| 9 | Saves em cópias isoladas | `identidade 1,2,6,8` (SHA-256 antes/depois, corpus só lido) + `test_saves.py --rapido` | **PASS**; pasta pessoal igual no início e no fim de cada parte | idem; `_audit/out/m04/F/bateria-20261129-154936/` |
| 10 | Texturas | testes `graficos:` (18) + sonda `texturas`/`icones` | **PASS**; 33 criadas/33 destruídas no D3D12 do app; 12/12 ícones 64×64 | idem |
| 11 | Entrada | testes `entrada:` (13) + sonda `entrada` | **PASS**; `IsBlocked()` do SDK passa pela porta, mesma resposta do menu | idem |
| 12 | Assíncrono / credenciais / imports | testes `async:` (22), `credenciais:` (23), `imports:` (6) | **PASS** | idem |
| 13 | Testes unitários (total) | `banjotooie_rexliveless_tests` × 3 | **PASS 107/107** nas 3 execuções | `_audit/out/m02/testes/` |
| 14 | Build nativo | `tools\build_native.cmd` (= `npm run build`) | **PASS** código 0 (jogo, launcher do Craft, seletor, launcher portátil, ZIP) | `build_native_final.log` |
| 15 | Codegen sem regressão | `check_generated.py check` (dentro do build) | **PASS** (carimbo atual; nada regenerado) | idem |
| 16 | Smoke | `tools\smoke_port.ps1 -ShotSeconds 75` | **PASS 8/8** (captura 3840×2160, minidump provocado, 36/36) | `regressao/r2/smoke.log` |
| 17 | Self-test | bateria `autoteste` | **PASS 10/10**, registro de sessão completo | `_audit/out/m04/F/bateria-20261129-154936/` |
| 18 | Self-test + captura | `testes_saida.sh` (`combinado`) | **PASS 11/11**, código 0, 0 relatórios de falha | `regressao/r2/saida/resumo.txt` |
| 19 | `--self-test-f1` / interrupção | idem | **10/10** código 0; interrupção código **14** + JSON | idem |
| 20 | Desligamento | 12 execuções seguidas | **PASS 12/12** código 0, 7,5–8,8 s | idem |
| 21 | PT-BR visual | bateria `--longos --so traducao` | **PASS**: estático 17/0/3, memória 29/0/0, menus, diálogos, 4b, **visual 15/15**, 36/36 | `_audit/out/m04/F/bateria-20261129-155804/` |
| 22 | Launcher | `testar_launcher.py` | **PASS 64/64** | `regressao/r2/launcher.log` |
| 23 | Distância de desenho | bateria `mundos` | **PASS 18/18** mapas | bateria `…154936` |
| 24 | Conquistas no jogo | bateria `conquistas` | **PASS** (menu principal e pausa; painel do Xbox 0 vezes) | idem |
| 25 | Monitores / DPI | bateria `monitores` | **PASS** | idem |
| 26 | Matriz de vídeo 3×3 | bateria `--longos --so matriz` | **PASS** (código 2 = só limite físico, igual à M01) | `_audit/out/m04/F/bateria-20261129-160351/` |
| 27 | Originais 36/36 | bateria (início/fim de cada parte) + smoke | **PASS 36/36** em todas | baterias acima |
| 28 | Desempenho | `perf_run.ps1` × 6 | **comparável à M01** (ver `REGRESSION_REPORT.md` §3) | `regressao/r2/perf/`, `perf_comparacao.json` |
| 29 | Física 30×60 | bateria `--longos --so fisica` (+ repetição) | **FAIL preexistente**, sem regressão atribuível (ver `REGRESSION_REPORT.md` §4) | `_audit/out/m04/D/fisica-20261129-160809/` + repetição |
| 30 | Sonda no jogo | `--probe-rexliveless-compat` | **PASS 7/7** (r2, r3 e regressão) | `_audit/out/m02/sonda/` |
| 31 | Revisão independente | executor 05 (somente leitura) | **PASS condicional**; 2 itens importantes e 11 de robustez **corrigidos** antes do binário final | `FINAL_REPORT.md` §Revisão |
| 32 | `rebuild_check` (Craft) | ferramenta do Craft | ver `REGRESSION_REPORT.md` §5 | relatório da ferramenta |

## Não executado ou bloqueado

| Teste | Estado | Motivo |
|---|---|---|
| Compilar/linkar/rodar o RexLiveless no jogo | **BLOCKED_LICENSE** (+ lacunas G1–G4) | sem licença publicada; não incorporar código de terceiros |
| Conta online real, rede | **NOT_RUN** | fora do escopo (sem serviços online nesta missão) |
| Controle físico | **BLOCKED** | sem homologação com controle físico nesta sessão (igual à M01) |
| `AchievementIconCache` com drawer real em teste unitário | **NOT_RUN** | o executável de testes não liga o runtime; a sonda cobre as mesmas peças no jogo |
| Self-test completo a 30 FPS | **FAIL conhecido** | orçamento de tempo calibrado para 60 FPS (M01) |
