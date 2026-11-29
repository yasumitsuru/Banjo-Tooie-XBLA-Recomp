# Segurança e licença

## Licença do RexLiveless: `LICENSE_PENDING`

- `ded903c` e `885cab9` (HEAD em 2026-11-29) **não têm** `LICENSE`/`COPYING` (`UPSTREAM_REVISION.md`).
  Sem licença, o padrão legal é "todos os direitos reservados" ao autor (SolarCookies e contribuidores).
- `LICENSE_PENDING` é só um **indicador documental** de que a permissão não foi confirmada; não autoriza
  uso. Nenhuma licença (MIT/BSD/GPL/…) foi atribuída ao projeto deles.
- Nesta missão o código do RexLiveless foi **só lido** e analisado sem gerar objetos (`-fsyntax-only`) a
  partir do clone isolado `_audit/out/m00b/upstream/RexLiveless`. Nada dele foi copiado, modificado,
  incorporado, compilado no jogo, empacotado ou distribuído. O pacote portátil (`out/portable/…zip`)
  não contém nada do RexLiveless.
- Créditos e avisos: a fonte Selawik do upstream é OFL (`assets/fonts/OFL.txt`) — não usada. Quando houver
  integração, preservar autoria e avisos do upstream e listar em `CREDITS.md`.
- A opção `BANJOTOOIE_ENABLE_REXLIVELESS=ON` para o configure com `FATAL_ERROR` explicando a pendência.

## O que é próprio do port

Todo `banjotooie-recomp/src/pc/rexliveless/**` foi escrito nesta missão pelo projeto. Os cabeçalhos de
`compat_include/` reproduzem só **nomes, tipos e assinaturas** de API que o upstream consome (necessários
para interoperar; a API pública existiu no rexglue-sdk público), com corpo e comentários próprios. A
revisão independente (executor 05) conferiu ausência de cópia (`FINAL_REPORT.md` §Revisão).

## Segurança da camada

| Tema | Medida |
|---|---|
| Credenciais | `credential_store`: DPAPI do usuário atual (`CRYPTPROTECT_UI_FORBIDDEN`), entropia `banjotooie.rexliveless.credential.v1|<propósito>`, arquivo `BTRLCRD1`+versão+tamanho+blob, gravação atômica (`.tmp` `CREATE_NEW` + flush + `MoveFileExW` com `WRITE_THROUGH`, até 3 tentativas em violação de compartilhamento; o `.tmp` nunca sobra, nem com falha de escrita — corrigido pela revisão 05 e testado com falha injetada), limites (512 KiB texto, 1 MiB arquivo), zeragem (`SecureWipe`, `SecretBytes` move-only), nunca registra conteúdo. **Nenhuma credencial real foi criada ou guardada.** |
| Rede | nenhuma rede implementada; `AsyncWorker` pronto para que nenhuma operação futura bloqueie a thread do jogo |
| Imagens | só PNG/JPEG/BMP; limites antes de alocar; exceções contidas |
| Imports | portão desligado; nunca resolve no próprio exe; tudo-ou-nada |
| Caminhos | nomes de conteúdo/XUID validados contra travessia de pastas |
| Saves | nenhum save real tocado; testes em cópias isoladas com SHA-256 antes/depois |
| Fila/memória | nenhum segredo, token ou credencial em docs, fila Understory ou memória |

## Não adicionado ao repositório

Arquivos originais do jogo, código recompilado proprietário, saves reais, credenciais, tokens, código de
terceiros e arquivos temporários: conferido no `git status` antes de cada commit (`GIT_HISTORY.md`).
Saídas de teste ficam em `out/` e `_audit/out/` (fora dos commits desta missão).
