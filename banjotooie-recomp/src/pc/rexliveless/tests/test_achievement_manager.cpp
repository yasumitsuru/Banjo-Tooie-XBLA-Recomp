// Testes do gerenciador de conquistas do port (glue/achievement_manager_adapter.cpp) sobre o barramento
// do processo. O gerenciador implementa o contrato do SDK (<rex/system/achievement_manager.h>) e aqui é
// sempre usado pela referência da base, como o SDK o entrega em KernelState::achievements().
#include <rex/system/achievement_manager.h>

#include <atomic>
#include <chrono>
#include <stdexcept>
#include <type_traits>

#include "core/achievement_bus.h"
#include "glue/port_achievement_manager.h"
#include "mini_test.h"

using namespace banjotooie::rexliveless;
using namespace std::chrono_literals;

namespace {
void InstallCatalog() {
  AchievementBus::Instance().SetCatalog(
      [] {
        std::vector<AchievementRecord> v;
        AchievementRecord a;
        a.id = 1;
        a.name = "Ei, Banjo!";
        a.description = "Descrição obtida";
        a.locked_description = "Descrição bloqueada";
        a.image_id = 11;
        a.gamerscore = 10;
        a.unlocked = true;
        a.unlock_filetime = 133000000000000000ull;
        AchievementRecord b;
        b.id = 2;
        b.name = "Bloqueada";
        b.image_id = 12;
        v.push_back(a);
        v.push_back(b);
        return v;
      },
      nullptr);
}

// Consome o gerenciador só pela interface do SDK (o que um consumidor como o Guide enxerga).
std::size_t CountViaBase(rex::system::AchievementManager& manager) {
  return manager.ListAchievements().size();
}
}  // namespace

TEST("gerenciador: lista e busca convertem nomes PT-BR e estado") {
  InstallCatalog();
  rex::system::AchievementManager& m = PortAchievementManager();
  const auto list = m.ListAchievements();
  CHECK_EQ(list.size(), 2u);
  CHECK_EQ(list[0].label, std::string("Ei, Banjo!"));
  CHECK_EQ(list[0].unachieved_description, std::string("Descrição bloqueada"));
  CHECK_EQ(list[0].gamerscore, 10u);
  CHECK(m.IsUnlocked(1));
  CHECK(!m.IsUnlocked(2));
  CHECK(!m.IsUnlocked(99));
  CHECK_EQ(m.GetUnlockTime(1), 133000000000000000ull);
  CHECK_EQ(m.GetUnlockTime(2), 0ull);
  CHECK(m.FindAchievement(2).has_value());
  CHECK(!m.FindAchievement(3).has_value());
  AchievementBus::Instance().ClearCatalog();
  CHECK(m.ListAchievements().empty());
}

TEST("gerenciador: chamada por referencia da interface do SDK (instancia unica, sem catalogo = vazio)") {
  static_assert(std::is_same_v<decltype(PortAchievementManager()), rex::system::AchievementManager&>,
                "PortAchievementManager() deve devolver a interface do SDK");
  AchievementBus::Instance().ClearCatalog();
  rex::system::AchievementManager& base = PortAchievementManager();
  // A mesma instância do processo em toda chamada (o app a instala no KernelState e a sonda compara).
  CHECK(&base == &PortAchievementManager());
  CHECK_EQ(CountViaBase(base), 0u);  // sem fonte de catálogo: vazio, não erro
  CHECK(!base.IsUnlocked(1));
  CHECK_EQ(base.GetUnlockTime(1), 0ull);
  CHECK(!base.FindAchievement(1).has_value());
  InstallCatalog();
  CHECK_EQ(CountViaBase(base), 2u);
  AchievementBus::Instance().ClearCatalog();
}

TEST("gerenciador: callback recebe evento com info do catalogo e para apos Unregister") {
  InstallCatalog();
  auto& bus = AchievementBus::Instance();
  bus.ResetDuplicates();
  rex::system::AchievementManager& m = PortAchievementManager();
  std::atomic<int> n{0};
  std::atomic<uint32_t> gs{0};
  const auto h = m.RegisterUnlockCallback([&](const rex::system::AchievementEvent& ev) {
    ++n;
    gs = ev.achievement.gamerscore;
  });
  CHECK(h != 0);
  CHECK(bus.Publish({1, 5}));
  CHECK(bus.Flush(2000ms));
  CHECK_EQ(n.load(), 1);
  CHECK_EQ(gs.load(), 10u);
  m.UnregisterCallback(h);
  // Revisão 05: com outro inscrito o evento É enfileirado e entregue, então o teste prova que o
  // callback removido não é chamado (sem ninguém inscrito o Publish nem enfileiraria).
  std::atomic<int> testemunha{0};
  const auto outro = bus.Subscribe([&](const AchievementUnlock&) { ++testemunha; });
  CHECK(bus.Publish({2, 6}));
  CHECK(bus.Flush(2000ms));
  CHECK_EQ(testemunha.load(), 1);
  CHECK_EQ(n.load(), 1);
  bus.Unsubscribe(outro);
  CHECK_EQ(m.RegisterUnlockCallback(nullptr), 0u);
  bus.ClearCatalog();
  bus.ResetDuplicates();
}

TEST("gerenciador: conquista reinformada (ja obtida neste PC) nao gera evento") {
  InstallCatalog();
  auto& bus = AchievementBus::Instance();
  bus.ResetDuplicates();
  rex::system::AchievementManager& m = PortAchievementManager();
  std::atomic<int> n{0};
  const auto h = m.RegisterUnlockCallback([&](const rex::system::AchievementEvent&) { ++n; });
  CHECK(bus.Publish({1, 5, false}));
  CHECK(bus.Flush(2000ms));
  CHECK_EQ(n.load(), 0);
  CHECK(bus.Publish({2, 5, true}));
  CHECK(bus.Flush(2000ms));
  CHECK_EQ(n.load(), 1);
  m.UnregisterCallback(h);
  bus.ClearCatalog();
  bus.ResetDuplicates();
}

TEST("gerenciador: evento de conquista fora do catalogo entrega so o id") {
  InstallCatalog();
  auto& bus = AchievementBus::Instance();
  bus.ResetDuplicates();
  rex::system::AchievementManager& m = PortAchievementManager();
  std::atomic<uint32_t> id{0};
  std::atomic<uint32_t> gs{99};
  std::atomic<uint64_t> filetime{0};
  const auto h = m.RegisterUnlockCallback([&](const rex::system::AchievementEvent& ev) {
    id = ev.achievement.id;
    gs = ev.achievement.gamerscore;
    filetime = ev.unlocked_at_filetime;
  });
  CHECK(h != 0);
  CHECK(bus.Publish({77, 123456789ull}));  // 77 não existe no catálogo
  CHECK(bus.Flush(2000ms));
  CHECK_EQ(id.load(), 77u);
  CHECK_EQ(gs.load(), 0u);
  CHECK_EQ(filetime.load(), 123456789ull);
  m.UnregisterCallback(h);
  bus.ClearCatalog();
  bus.ResetDuplicates();
}

TEST("gerenciador: Unregister de handle 0, desconhecido ou repetido nao faz nada") {
  InstallCatalog();
  auto& bus = AchievementBus::Instance();
  bus.ResetDuplicates();
  rex::system::AchievementManager& m = PortAchievementManager();
  const size_t base_count = bus.SubscriberCount();
  std::atomic<int> n{0};
  const auto h = m.RegisterUnlockCallback([&](const rex::system::AchievementEvent&) { ++n; });
  CHECK(h != 0);
  CHECK_EQ(bus.SubscriberCount(), base_count + 1);

  m.UnregisterCallback(0);              // inválido
  m.UnregisterCallback(h + 1000000);    // desconhecido
  CHECK_EQ(bus.SubscriberCount(), base_count + 1);  // nada mudou
  CHECK(bus.Publish({1, 5}));
  CHECK(bus.Flush(2000ms));
  CHECK_EQ(n.load(), 1);  // o callback legítimo continua inscrito

  m.UnregisterCallback(h);
  CHECK_EQ(bus.SubscriberCount(), base_count);
  m.UnregisterCallback(h);  // segunda vez: já removido, sem efeito
  CHECK_EQ(bus.SubscriberCount(), base_count);
  bus.ClearCatalog();
  bus.ResetDuplicates();
}

TEST("gerenciador: callback que lanca e contado pelo barramento e os outros recebem") {
  InstallCatalog();
  auto& bus = AchievementBus::Instance();
  bus.ResetDuplicates();
  rex::system::AchievementManager& m = PortAchievementManager();
  const auto before = bus.stats();
  std::atomic<int> thrower_calls{0};
  std::atomic<int> ok_calls{0};
  // Inscrito primeiro: roda antes do outro; a exceção não pode impedir a entrega ao segundo.
  const auto h1 = m.RegisterUnlockCallback([&](const rex::system::AchievementEvent&) {
    ++thrower_calls;
    throw std::runtime_error("falha de teste do consumidor");
  });
  const auto h2 = m.RegisterUnlockCallback([&](const rex::system::AchievementEvent&) { ++ok_calls; });
  CHECK(h1 != 0);
  CHECK(h2 != 0);
  CHECK(h1 != h2);
  CHECK(bus.Publish({1, 5}));
  CHECK(bus.Flush(2000ms));
  CHECK_EQ(thrower_calls.load(), 1);
  CHECK_EQ(ok_calls.load(), 1);
  const auto after = bus.stats();
  CHECK_EQ(after.consumer_failures - before.consumer_failures, 1ull);
  CHECK(after.delivered > before.delivered);  // o consumidor que não lançou foi contado como entregue

  // O barramento segue funcionando depois da exceção.
  CHECK(bus.Publish({2, 6}));
  CHECK(bus.Flush(2000ms));
  CHECK_EQ(ok_calls.load(), 2);
  m.UnregisterCallback(h1);
  m.UnregisterCallback(h2);
  bus.ClearCatalog();
  bus.ResetDuplicates();
}

TEST("gerenciador: reentrancia, o callback consulta e se desinscreve no mesmo gerenciador") {
  InstallCatalog();
  auto& bus = AchievementBus::Instance();
  bus.ResetDuplicates();
  rex::system::AchievementManager& m = PortAchievementManager();
  const size_t base_count = bus.SubscriberCount();
  std::atomic<rex::system::AchievementListenerHandle> handle{0};
  std::atomic<int> n{0};
  std::atomic<size_t> listed{0};
  std::atomic<bool> unlocked1{false};
  std::atomic<bool> unlocked2{true};
  std::atomic<uint64_t> time1{0};
  std::atomic<bool> found2{false};
  handle = m.RegisterUnlockCallback([&](const rex::system::AchievementEvent&) {
    ++n;
    // De dentro do callback (thread do barramento): as consultas não podem travar nem lançar.
    listed = m.ListAchievements().size();
    unlocked1 = m.IsUnlocked(1);
    unlocked2 = m.IsUnlocked(2);
    time1 = m.GetUnlockTime(1);
    found2 = m.FindAchievement(2).has_value();
    // E pode se desinscrever sem esperar a si mesmo (senão o Flush abaixo expiraria).
    m.UnregisterCallback(handle.load());
  });
  CHECK(handle.load() != 0);
  CHECK(bus.Publish({1, 5}));
  CHECK(bus.Flush(2000ms));  // false = deadlock/espera de si mesmo
  CHECK_EQ(n.load(), 1);
  CHECK_EQ(listed.load(), 2u);
  CHECK(unlocked1.load());
  CHECK(!unlocked2.load());
  CHECK_EQ(time1.load(), 133000000000000000ull);
  CHECK(found2.load());
  CHECK_EQ(bus.SubscriberCount(), base_count);  // desinscreveu de dentro do callback
  CHECK(!bus.Publish({2, 6}));                  // ninguém inscrito: o callback não roda de novo
  CHECK_EQ(n.load(), 1);
  bus.ClearCatalog();
  bus.ResetDuplicates();
}
