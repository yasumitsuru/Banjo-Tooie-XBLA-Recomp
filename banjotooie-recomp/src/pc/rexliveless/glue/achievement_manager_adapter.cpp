// Adaptador do port para rex::system::AchievementManager (Missão 02 do plano RexLiveless; código
// próprio). Implementa a forma de API do cabeçalho de compatibilidade
// compat_include/rex/system/achievement_manager.h sobre o barramento do port (core/achievement_bus.h),
// cuja fonte da verdade é pc::achievements (conquistas.txt + tabela PT-BR + XDBF do jogo).
//
// Só entra no executável de testes e, no futuro, no build com BANJOTOOIE_ENABLE_REXLIVELESS ligado.
#include <rex/system/achievement_manager.h>

#include <utility>

#include "core/achievement_bus.h"

namespace rex::system {

namespace {

using banjotooie::rexliveless::AchievementBus;
using banjotooie::rexliveless::AchievementRecord;
using banjotooie::rexliveless::AchievementUnlock;

AchievementInfo ToInfo(const AchievementRecord& r) {
  AchievementInfo info;
  info.id = r.id;
  info.label = r.name;
  info.description = r.description;
  info.unachieved_description = r.locked_description;
  info.image_id = r.image_id;  // o ícone vem do catálogo (AchievementIconCache), não de arquivo
  info.gamerscore = r.gamerscore;
  info.flags = r.flags;
  return info;
}

}  // namespace

std::vector<AchievementInfo> AchievementManager::ListAchievements() const {
  std::vector<AchievementInfo> out;
  for (const auto& r : AchievementBus::Instance().ListAchievements()) out.push_back(ToInfo(r));
  return out;
}

std::optional<AchievementInfo> AchievementManager::FindAchievement(uint32_t id) const {
  if (auto r = AchievementBus::Instance().FindAchievement(id)) return ToInfo(*r);
  return std::nullopt;
}

bool AchievementManager::IsUnlocked(uint32_t id) const {
  const auto r = AchievementBus::Instance().FindAchievement(id);
  return r && r->unlocked;
}

uint64_t AchievementManager::GetUnlockTime(uint32_t id) const {
  const auto r = AchievementBus::Instance().FindAchievement(id);
  return (r && r->unlocked) ? r->unlock_filetime : 0;
}

AchievementListenerHandle AchievementManager::RegisterUnlockCallback(AchievementCallback callback) {
  if (!callback) return 0;
  return AchievementBus::Instance().Subscribe(
      [cb = std::move(callback)](const AchievementUnlock& unlock) {
        // O Guide do upstream mostra "conquista obtida" a cada evento; uma conquista que o jogo
        // informa de novo (já obtida neste PC) não deve repetir o aviso (revisão 05).
        if (!unlock.first_time) return;
        AchievementEvent ev;
        if (auto r = AchievementBus::Instance().FindAchievement(unlock.id)) {
          ev.achievement = ToInfo(*r);
        } else {
          ev.achievement.id = unlock.id;  // fora do catálogo: só o id
        }
        ev.unlocked_at_filetime = unlock.unlock_filetime;
        cb(ev);
      });
}

void AchievementManager::UnregisterCallback(AchievementListenerHandle handle) {
  AchievementBus::Instance().Unsubscribe(handle);
}

AchievementManager& PortAchievementManager() {
  static AchievementManager manager;
  return manager;
}

}  // namespace rex::system
