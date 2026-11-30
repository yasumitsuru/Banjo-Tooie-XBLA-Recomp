// Gerenciador de conquistas do port para o contrato do SDK rex::system::AchievementManager (Missão 02
// do plano RexLiveless, reescrito na Missão 03; código próprio). Implementa a interface abstrata de
// <rex/system/achievement_manager.h> (fornecida pelo SDK) sobre o barramento do port
// (core/achievement_bus.h), cuja fonte da verdade é pc::achievements (conquistas.txt + tabela PT-BR +
// XDBF do jogo).
//
// Instalação: KernelState::SetAchievementManager(&PortAchievementManager()) (ver
// glue/port_achievement_manager.h). Só entra no executável de testes, na sonda de compatibilidade e no
// build com BANJOTOOIE_ENABLE_REXLIVELESS ligado.
#include "glue/port_achievement_manager.h"

#include <utility>

#include "core/achievement_bus.h"

namespace banjotooie::rexliveless {

namespace {

using rex::system::AchievementCallback;
using rex::system::AchievementEvent;
using rex::system::AchievementInfo;
using rex::system::AchievementListenerHandle;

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

// Sem estado próprio: tudo delega ao AchievementBus do processo (que já é thread-safe). Os callbacks
// rodam na thread do barramento, em ordem de publicação (ver garantias em core/achievement_bus.h).
class PortAchievementManagerImpl final : public rex::system::AchievementManager {
 public:
  std::vector<AchievementInfo> ListAchievements() const override {
    std::vector<AchievementInfo> out;
    for (const auto& r : AchievementBus::Instance().ListAchievements()) out.push_back(ToInfo(r));
    return out;
  }

  std::optional<AchievementInfo> FindAchievement(uint32_t id) const override {
    if (auto r = AchievementBus::Instance().FindAchievement(id)) return ToInfo(*r);
    return std::nullopt;
  }

  bool IsUnlocked(uint32_t id) const override {
    const auto r = AchievementBus::Instance().FindAchievement(id);
    return r && r->unlocked;
  }

  uint64_t GetUnlockTime(uint32_t id) const override {
    const auto r = AchievementBus::Instance().FindAchievement(id);
    return (r && r->unlocked) ? r->unlock_filetime : 0;
  }

  // 0 = recusado: callback vazio, barramento desligado ou sem como criar a thread de entrega.
  AchievementListenerHandle RegisterUnlockCallback(AchievementCallback callback) override {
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
          cb(ev);  // exceção do callback é capturada e contada pelo barramento
        });
  }

  // Handle 0 ou desconhecido: o barramento devolve false e nada muda. Fora de um callback, ao voltar o
  // callback não está mais rodando nem será chamado; de dentro de um callback não espera.
  void UnregisterCallback(AchievementListenerHandle handle) override {
    AchievementBus::Instance().Unsubscribe(handle);
  }
};

}  // namespace

rex::system::AchievementManager& PortAchievementManager() {
  // Nunca destruída de propósito (ver glue/port_achievement_manager.h).
  static PortAchievementManagerImpl* manager = new PortAchievementManagerImpl();
  return *manager;
}

}  // namespace banjotooie::rexliveless
