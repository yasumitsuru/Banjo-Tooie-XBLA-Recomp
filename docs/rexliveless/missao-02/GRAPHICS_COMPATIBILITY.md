# Compatibilidade gráfica (ImGui, D3D12, texturas)

## O que o RexLiveless precisa

- `ImmediateDrawer`/`ImmediateTexture` do app para ícones, avatares e temas (existe:
  `rexglue-sdk/include/rex/ui/immediate_drawer.h`; `ReXApp::immediate_drawer()`, `rex_app.h:182`).
- `rex::ui::AchievementIconCache` (ausente no SDK local).
- `rex::ui::ImGuiDialog` com destrutor virtual (**ausente**: lacuna G1).

## O que o port tem agora

- **`graphics/image_decode`**: PNG/JPEG/BMP → RGBA8 (não pré-multiplicado) por WIC; a assinatura do arquivo
  é conferida nos bytes **antes** de qualquer codec do WIC ser instanciado; recusa nulo/vazio, outros
  formatos (GIF/TIFF/ICO/DDS, codecs de terceiros), > 256 MiB codificado e lados acima do limite (4096, ou
  menor quando pedido: ícones usam 1024) **antes** de alocar pixels; COM por chamada (MTA; reaproveita STA existente sem desinicializar); nunca lança.
- **`graphics/texture_registry`**: handles `{id, geração}` (handle velho nunca enxerga outra textura),
  orçamento LRU de 64 MiB, `BeginFrame/EndFrame` protegem as texturas usadas no quadro, destruição real só
  em `CollectGarbage()` fora do quadro, falhas da fábrica (nullptr/exceção) contadas, até 65 536 posições,
  thread-safe.
- **`glue/achievement_icon_cache_adapter.cpp`**: `AchievementIconCache` do port: imagem do XDBF (pelo
  catálogo do barramento) → decodificação → textura; cache por `image_id`, cache negativo de 5 s (o catálogo
  pode chegar depois do primeiro pedido), ícones ≤ 1024 px, ponteiro válido até o cache ser destruído.

## Fatos do D3D12 do SDK (levantados pelo executor 04)

- Destruir uma textura com a GPU ainda usando é seguro: `D3D12ImmediateDrawer::OnImmediateTextureDestroyed`
  enfileira o recurso com o índice da última submissão e libera no próximo `Begin()`
  (`rexglue-sdk/src/ui/d3d12/d3d12_immediate_drawer.cpp:593-608`, `:331-341`).
- Mas o **objeto C++** é usado no desenho do quadro (`imgui_drawer.cpp:439`, `d3d12_immediate_drawer.cpp:472-483`):
  destruí-lo antes do `RenderDrawLists` seria uso após liberação → por isso a destruição adiada.
- `CreateTexture`/destrutor mexem em listas sem trava: só na thread da interface.
- `~D3D12ImmediateDrawer` exige que não sobrem texturas (`:53-68`): destruir caches antes do drawer.
- `CreateTexture` devolve objeto não nulo mesmo se a criação na GPU falhar (`:297-314`): falha de GPU não é
  detectável por `nullptr` (limitação documentada).

## Evidências

- Testes `graficos: …` (18): ciclo de vida, gerações, LRU com quadro protegido, coleta, concorrência, BMP 24
  e 32 bits montados à mão, limites 4096/4097, GIF recusado, BMP 5000×5000 recusado sem alocar, ícone com
  drawer nulo/`image_id` 0.
- Sonda no jogo (`texturas`): 1 ícone real do XDBF (64×64) + 32 texturas 64×64 criadas pelo
  `ImmediateDrawer` D3D12 do app na thread da interface; 33 criadas, 33 destruídas, 0 falhas.
- O caminho positivo do `AchievementIconCache` com drawer real não tem teste unitário (o executável de
  testes não liga o runtime); a sonda cobre as mesmas peças (XDBF → WIC → registro → drawer).

## Fora do escopo desta missão

RexGlass, ultrawide, DLSS e fundo desfocado do Guide (00B: exigiria textura GPU do quadro do jogo).
Desenho do Guide em si: depende de G1 e da licença.
