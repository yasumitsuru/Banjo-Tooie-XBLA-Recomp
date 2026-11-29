# Entrada (controle/teclado) e estratégia PT-BR

## Entrada

**Antes:** `banjotooie_app.cpp` registrava `InputSystem::SetBlockedCallback([]{ return
pc::menu::BlocksGameInput(); })`. O Guide do RexLiveless pede `WantsUIInputMode()`, que não existe no SDK
local (00B, `COMPATIBILITY_MATRIX.md`).

**Agora:** `core/input_gate` junta várias fontes de bloqueio; o callback do SDK consulta a porta, e a porta
consulta a fonte `pc_menu` (a mesma função de antes). Com uma fonte só, a resposta é idêntica à anterior.
O Guide entraria como **mais uma fonte** (`AddSource("guide", …)`), sem trocar o callback nem disputar o
ponteiro.

| Regra | Como |
|---|---|
| Bloqueia se qualquer fonte ativa bloquear | lista imutável (copy-on-write); fontes chamadas **sem nenhuma trava** |
| Fonte com exceção não congela o controle | conta como "não bloqueia" e a falha é contada |
| Barato e de qualquer thread | 100 000 consultas < 200 ms no teste (< 2 µs cada) |
| Fonte lenta não atrasa mudanças na lista nem outras threads | teste: `AddSource` < 50 ms com fonte presa |
| Remover de outra thread espera a chamada em andamento daquela fonte | contador `in_flight` (seq_cst); `RemoveSource(h, false)` nunca espera |
| Remover/consultar de dentro de uma fonte não trava nem recursa | `thread_local` com escopo RAII (restaura o anterior; portas aninhadas) |

Onde o SDK consulta: `InputSystem::IsBlocked()` em `GetState` (zera o gamepad) e `GetKeystroke` (consome a
tecla) — `rexglue-sdk/src/input/input_system.cpp:117-123,234`. Só quando algum dispositivo responde; sem
controle conectado (rodadas automáticas) as consultas espontâneas podem ser 0. Por isso a sonda chama o
próprio `IsBlocked()` do sistema de entrada do runtime e confere que ele passa pela porta (`entrada`:
`sdk_consulta_a_porta = true`, mesma resposta do menu).

Preservado: F1 (Configurações de PC), F3, F4, crase; F10 continua livre para o Guide; caminho
**START → AJUDA E OPÇÕES → CONFIGURAÇÕES DE PC** intacto (bateria `autoteste` e tradução visual).
Controle físico: **BLOCKED** (sem homologação com controle físico nesta sessão, como na M01).

Testes: `entrada: …` (13 casos, inclusive fonte lenta, remoção sem espera e portas aninhadas). Regressão: auto-teste (passos de menu/F1), `testes_saida.sh` (F1),
tradução visual (menus) — `REGRESSION_REPORT.md`.

## Estratégia de localização PT-BR (preparada; implementação depende da licença)

1. **Conquistas já saem em PT-BR pelo port**: o catálogo do barramento usa a tabela `kPtBr` do port na versão
   PT-BR e o texto do XEX na global; o Guide, lendo `PortAchievementManager()`, mostraria os mesmos nomes
   do menu CONQUISTAS do jogo. Nada a traduzir no upstream para isso.
2. **Textos do Guide** (≈ 212 literais em inglês, levantamento 00B): tabela de textos própria do port
   (`pt-BR` e `en`, chave estável, inglês como reserva) com `T("chave")`/`TF(...)`; idioma pelo mesmo
   critério do port (`pc_lang`: idioma do jogo; opção `idioma` do launcher) — sem seletor próprio.
3. Erros do servidor traduzidos por código; datas relativas e plurais por funções de formatação.
4. Glifos: Selawik cobre o PT-BR exceto ª/º (00B §3.2) — evitar nos textos.
5. Testes: cobertura de chaves (toda chave nas duas tabelas) e capturas do Guide a 1080p/4K comparadas como
   em `tools/test_traducao.ps1`.

Aplicar `T()` nos fontes do Guide é modificar o RexLiveless (obra derivada): **não feito**
(`LICENSE_PENDING`). A tabela e a função podem ser do port quando houver permissão; o conteúdo traduzido é
do projeto.
