// Cabeçalho de compatibilidade do port Banjo-Tooie (código próprio; Missão 02 do plano RexLiveless).
//
// Forma da API <rex/ui/overlay/achievement_icon_cache.h> que o RexLiveless ded903c usa (entrou no
// rexglue-sdk público em a7351450; ausente no SDK do port). Implementação do port em
// rexliveless/glue/achievement_icon_cache_adapter.cpp: lê a imagem da conquista no XDBF do jogo,
// decodifica (WIC) e envia como textura RGBA pelo ImmediateDrawer do app, com cache e liberação seguras.
// Só para os fontes do RexLiveless, o executável de testes e a compilação exploratória.
// Missão 03: <rex/system/achievement_manager.h> agora vem do próprio SDK (contrato genérico, G2).
#pragma once

#include <memory>

#include <rex/system/achievement_manager.h>

namespace rex {
class Runtime;
}  // namespace rex

namespace rex::ui {

class ImmediateDrawer;
class ImmediateTexture;

class AchievementIconCache {
 public:
  AchievementIconCache(ImmediateDrawer* immediate_drawer, rex::Runtime* runtime);
  ~AchievementIconCache();
  AchievementIconCache(const AchievementIconCache&) = delete;
  AchievementIconCache& operator=(const AchievementIconCache&) = delete;

  // Textura do ícone da conquista (cache por image_id), ou nullptr se não houver imagem ou drawer.
  // O ponteiro vale até o cache ser destruído.
  ImmediateTexture* GetIcon(const rex::system::AchievementInfo& achievement);

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

}  // namespace rex::ui
