# Plano de reversão da Missão 02

Nenhum passo abaixo usa `git reset --hard`, `git clean`, `push --force` nem apaga referências.

## 1. Desligar sem reverter nada

O build padrão já não usa o RexLiveless (`BANJOTOOIE_ENABLE_REXLIVELESS` OFF). A camada própria no jogo faz
só duas coisas: republicar conquistas no barramento (sem consumidores) e passar o bloqueio de entrada pela
porta (uma fonte, mesma resposta). Não há nada a desligar para voltar ao comportamento da Missão 01.

## 2. Reverter os commits da Missão 02 (preferido)

Os commits estão listados em `GIT_HISTORY.md`. Para desfazer criando commits novos (histórico preservado):

```
git revert --no-edit <último commit M02>..<primeiro commit M02>^   (ou um por vez, do mais novo ao mais velho)
tools\build_native.cmd
```

O SDK (`rexglue-sdk`) **não foi alterado** nesta missão: nada a reverter nele.

## 3. Voltar ao checkpoint numa branch nova

```
git switch -c volta-pre-m02 checkpoint/pre-rexliveless-m02-20261129-005453
git -C rexglue-sdk switch -c volta-pre-m02 checkpoint/pre-rexliveless-m02-20261129-005453
tools\build_native.cmd
```

A branch atual continua intacta; dá para voltar a ela com `git switch master`.

## 4. Recuperação a partir dos bundles (perda da pasta)

Bundles verificados em `_audit/out/backup-git/pre-rexliveless-m02-20261129-005453/` (`SHA256SUMS.txt`).
Clonar `app.bundle` e `rexglue-sdk.bundle` para pastas novas, conferir a tag e materializar
`libmspack`/`o1heap` como na Missão 01 (`docs/rexliveless/missao-01/ROLLBACK_PLAN.md`). Validação já feita:
`_audit/out/m02/restauracao-20261129-005453/` (PASS).

## 5. Conferência depois de reverter

`tools\build_native.cmd` (código 0, carimbo do codegen OK), `tools\smoke_port.ps1` (8/8), auto-teste
(10/10) e integridade dos 36 originais — os mesmos critérios da Missão 01.
