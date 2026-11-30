# Segurança e permissões pendentes

## Licença do RexLiveless: `LICENSE_PENDING` (inalterado)

- O SolarCookies/RexLiveless continua sem `LICENSE`/`COPYING` (revisão de referência `ded903c`; o HEAD
  `885cab9` só muda o README — `docs/rexliveless/missao-02/UPSTREAM_REVISION.md`). Nenhuma licença foi
  atribuída a ele.
- Seguindo a orientação da pessoa (a licença não interrompe o desenvolvimento independente), a Missão 03 fez
  só o que é próprio do projeto: correções e contratos genéricos no SDK do port, adaptadores do port, testes
  e ferramentas.
- Nada do RexLiveless foi copiado, modificado, incorporado ao repositório, empacotado ou distribuído. Ele foi
  **lido** e **compilado localmente sem modificação** a partir do clone isolado
  (`_audit/out/m00b/upstream/RexLiveless`) para verificar a compatibilidade: sintaxe, objetos e uma
  linkedição experimental em `_audit/out/m03/` (pasta ignorada pelo Git).
- O executável experimental (`_audit/out/m03/experimental/exp2/banjotooie.exe`) contém código de terceiros:
  **não foi executado**, não entra em `Build/`, `out/portable` nem em commits, e deve ser apagado pela pessoa
  quando não for mais útil. Carregamento e execução com o RexLiveless ficam **BLOCKED_LICENSE** (executar
  código de terceiros integrado ao jogo, com possíveis acessos à rede, depende da permissão).
- `BANJOTOOIE_ENABLE_REXLIVELESS=ON` continua parando o configure com `FATAL_ERROR`; a mensagem agora diz que
  as lacunas técnicas G1–G4 foram resolvidas e que o bloqueio restante é a licença.

## Segurança das mudanças

| Tema | Medida |
|---|---|
| G1 destruição polimórfica | corrige UB preexistente (destrutor do derivado e tamanho do `delete`); exe antigo não carrega com o SDK novo (nome decorado mudou), então não há mistura silenciosa de ABIs |
| G2 ponteiro do gerenciador | o SDK não é dono; ponteiro atômico; o port instala em `OnPreLaunchModule` e retira em `OnShutdown` antes de o catálogo sair; sem gerenciador, `NullAchievementManager` responde vazio e recusa inscrições (não finge sucesso) |
| G3 caminhos | só nomes relativos validados (sem raiz, `..`, `.`, `:`/ADS, controles, `<>"|?*`, nomes reservados do Windows, ponto/espaço no fim, limites 255/260); arquivo regular ≤ 64 MiB; caminho canônico precisa ficar dentro da raiz canônica (bloqueia junction/symlink de fuga); nunca escreve; a pasta do jogo nunca é raiz; o port só registra `<pasta do exe>/metadata` se existir |
| G4 dados incorporados | itens ≤ 16 MiB e total ≤ 64 MiB; bytes mantidos vivos por `shared_ptr` enquanto o resultado existir; o port não registra nada (sem metadados fictícios) |
| Sonda | as checagens G3/G4 criam uma raiz de teste **só dentro da pasta de usuário isolada** da execução automatizada e um item embutido removido em seguida |
| Saves | nenhum save real tocado; testes de identidade em cópias isoladas (SHA-256 antes/depois) |
| Credenciais/rede | nenhuma credencial criada; nenhuma rede implementada |

## Não adicionado ao repositório

Arquivos do jogo, código recompilado proprietário, saves reais, credenciais, tokens, código ou binários do
RexLiveless, saídas de teste e arquivos temporários: conferido no `git status` antes de cada commit
(`GIT_HISTORY.md`).
