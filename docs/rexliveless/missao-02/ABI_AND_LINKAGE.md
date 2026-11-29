# ABI e linkagem

## Como o RexLiveless se conecta ao jogo

- O código gerado chama cada import do jogo como `extern "C" void __imp__X(PPCContext&, uint8_t*)`
  (sem `dllimport`). O `rexruntime.dll` exporta esses nomes (`REX_EXPORT` = `extern "C" REX_FUNC`;
  `rexglue-sdk/src/system/CMakeLists.txt:53` também exporta todos os símbolos C++).
- O RexLiveless define 46 desses nomes **no executável**; a definição forte no exe vence a biblioteca de
  importação (provado na 00B com `lld-link`: `_audit/out/m00b/linktest/`).
- Para o comportamento original, ele procura o nome por `GetProcAddress` (`CallOriginal`).

## Conferência no runtime real (Missão 02)

Sonda `--probe-rexliveless-compat` (`_audit/out/m02/sonda/r2/compat.json`), com o build padrão:

| Verificação | Resultado |
|---|---|
| `rexruntime.dll` carregado | sim |
| Os 46 `__imp__` resolvidos por `GetProcAddress` no `rexruntime.dll` | **46/46**, nenhum faltando |
| Algum dos 46 exportado/resolvido pelo próprio `banjotooie.exe` | **0** (o build padrão não intercepta nada) |
| Porta de imports desligada autoriza instalar? | não |
| Porta ligada autorizaria (todos resolvidos)? | sim |

## Portão de segurança do port (`core/import_gate.h`)

- Lista fixa dos 46 nomes (`kRexLivelessImports`) e das 11 que o Banjo usa (`kBanjoUsedImports`).
- `LoadedModuleResolver({L"rexruntime.dll"})`: só módulos **já carregados**, nunca `LoadLibrary`, e **nunca o
  próprio executável** (evita a substituição achar a si mesma → recursão infinita).
- `Verify()` só autoriza com a porta ligada **e** todos resolvidos; um único faltando reprova tudo (instalar
  pela metade é exatamente o caso em que `is_creator` fica com lixo e o jogo oferece apagar o save).
- `Forward<Ctx>(nome, ctx, base)` chama o original com a assinatura exata `void(Ctx&, uint8_t*)`, só se
  autorizado.

Testes: `imports: …` (6 casos), inclusive resolvedor que lança exceção, lista vazia e resolvedor real que
não olha o exe.

## ABI da camada própria

- `banjotooie_rexliveless_core` é uma biblioteca **estática** ligada ao `banjotooie.exe`; nenhum símbolo novo é
  exportado; nada muda na interface do `rexruntime.dll`.
- Os adaptadores de forma de API (`glue/`) só entram no executável de testes (e, no futuro, no build com o
  RexLiveless). Cabeçalhos de compatibilidade (`compat_include/`) nunca entram no alvo `banjotooie`.
- Tipos do SDK usados pela camada: `rex::ui::ImmediateDrawer/ImmediateTexture` (interfaces virtuais),
  `XdbfGameData` e `UserProfile::xuid()` (só no jogo). Nenhum layout de classe do SDK é replicado.

## Riscos de ABI conhecidos

- **G1**: `ImGuiDialog` sem destrutor virtual (ver `BUILD_COMPATIBILITY.md`) — risco de ABI/UB, não só de
  compilação.
- Mesmo compilador/flags para o upstream e o jogo são obrigatórios (`-march=x86-64-v3`, `/MD`); o driver
  exploratório usa as flags do `build.ninja` do jogo.
