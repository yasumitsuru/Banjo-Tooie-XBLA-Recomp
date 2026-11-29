// Cabeçalho de compatibilidade do port Banjo-Tooie (código próprio; Missão 02 do plano RexLiveless).
//
// O SolarCookies/RexLiveless (revisão ded903c) inclui <rex/system/achievement_manager.h>, que existiu no
// rexglue-sdk público entre 2026-06-24 (d6d327c6) e 2026-10-01 (b75ca552) e não existe no SDK do port
// (fork 0.8.0, 5ff3dd2). Este arquivo reproduz só a FORMA da API que o RexLiveless usa (nomes, tipos e
// assinaturas); a implementação é do port, em rexliveless/glue/achievement_manager_adapter.cpp, sobre
// pc::achievements (fonte da verdade: conquistas.txt) e o barramento de eventos do port.
//
// Fica num diretório próprio (compat_include) que NÃO entra no build padrão: só nos fontes do RexLiveless
// quando BANJOTOOIE_ENABLE_REXLIVELESS for ligado (ainda não disponível) e na compilação exploratória.
//
// Diferença inevitável (ver docs/rexliveless/missao-02/COMPATIBILITY_MATRIX.md): o RexLiveless chama
// `kernel->achievements()`, um método do KernelState que o SDK do port não tem; um cabeçalho não pode
// acrescentar métodos a uma classe do SDK. O ponto de acesso do port é PortAchievementManager().
#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace rex::system {

struct AchievementInfo {
  uint32_t id = 0;
  std::string label;
  std::string description;
  std::string unachieved_description;
  std::string icon_path;
  uint32_t image_id = 0;
  uint32_t gamerscore = 0;
  uint32_t flags = 0;
};

struct AchievementEvent {
  AchievementInfo achievement;
  uint64_t unlocked_at_filetime = 0;  // FILETIME (100 ns desde 1601), 0 = desconhecido
};

using AchievementListenerHandle = uint64_t;  // 0 = nenhum
using AchievementCallback = std::function<void(const AchievementEvent&)>;

// Visão das conquistas do título para consumidores (o Guide). Sem estado próprio: delega ao port.
class AchievementManager {
 public:
  std::vector<AchievementInfo> ListAchievements() const;
  std::optional<AchievementInfo> FindAchievement(uint32_t id) const;
  bool IsUnlocked(uint32_t id) const;
  uint64_t GetUnlockTime(uint32_t id) const;  // FILETIME; 0 se bloqueada ou sem data
  AchievementListenerHandle RegisterUnlockCallback(AchievementCallback callback);
  void UnregisterCallback(AchievementListenerHandle handle);
};

// Ponto de acesso do port (substitui `KernelState::achievements()`, ausente no SDK local).
AchievementManager& PortAchievementManager();

}  // namespace rex::system
