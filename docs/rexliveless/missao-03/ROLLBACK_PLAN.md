# Plano de reversão da Missão 03

Nenhum passo usa `git reset --hard`, `git clean`, `push --force` ou apaga referências. Projeto e SDK precisam
voltar **juntos** (a ABI do SDK mudou: exe e `rexruntime.dll` de versões diferentes não carregam).

## 1. Desligar sem reverter

O build padrão não usa o RexLiveless (`BANJOTOOIE_ENABLE_REXLIVELESS` OFF). As mudanças ativas no jogo são:
correção do destrutor do `ImGuiDialog` (só corrige UB), o gerenciador de conquistas do port instalado no SDK
(mesmos dados de antes) e uma raiz de metadados que só existe se houver `bin/metadata`. Não há o que desligar
para voltar ao comportamento da M02.

## 2. Reverter por commits novos (preferido)

Projeto (do mais novo ao mais velho): docs → `50833e6` → `3117194` → `5e1e5f3` → `0141991` (gitlink).
SDK: `10a85dd` → `f9b5370` → `7f753b9` → `15c1f2d`.

```
git revert --no-edit <commits do projeto da M03, do mais novo ao mais velho>
git -C rexglue-sdk revert --no-edit 10a85dd f9b5370 7f753b9 15c1f2d
git add rexglue-sdk && git commit -m "Gitlink do SDK revertido"   (se o revert do 0141991 nao bastar)
tools\build_native.cmd
```

Depois de reverter, apague nada: o `build_native` recompila exe e DLL juntos; o `check_abi_pair.py` só existe
a partir do `50833e6` (se ele for revertido, o empacotamento volta a não conferir o par).

## 3. Voltar ao checkpoint numa branch nova

```
git switch -c volta-pre-m03 checkpoint/pre-rexliveless-m03-20261129-211217
git -C rexglue-sdk switch -c volta-pre-m03 checkpoint/pre-rexliveless-m03-20261129-211217
tools\build_native.cmd
```

`port-pc-4k60` e `ptbr-port-banjo3` continuam intactas (voltar com `git switch`).

## 4. Recuperação pelos bundles

`_audit/out/backup-git/pre-rexliveless-m03-20261129-211217/` (`SHA256SUMS.txt`; verify PASS 4/4). Restauração
já validada em `_audit/out/m03/restauracao-20261129-211217/` (`CHECKPOINT.md`).

## 5. Conferência depois de reverter

`tools\build_native.cmd` (código 0, carimbo do codegen OK), `tools\smoke_port.ps1` (8/8), auto-teste (10/10),
36/36 originais e `tools\test_rexliveless_compat.cmd` (o adaptador de conquistas volta a usar o cabeçalho de
compatibilidade da M02).
