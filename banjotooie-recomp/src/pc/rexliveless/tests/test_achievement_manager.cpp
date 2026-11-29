// Testes do adaptador rex::system::AchievementManager (glue/achievement_manager_adapter.cpp) sobre o
// barramento do processo. Compilado com compat_include (forma de API que o RexLiveless espera).
#include <rex/system/achievement_manager.h>

#include <atomic>
#include <chrono>

#include "core/achievement_bus.h"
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
}  // namespace

TEST("gerenciador: lista e busca convertem nomes PT-BR e estado") {
  InstallCatalog();
  auto& m = rex::system::PortAchievementManager();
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

TEST("gerenciador: callback recebe evento com info do catalogo e para apos Unregister") {
  InstallCatalog();
  auto& bus = AchievementBus::Instance();
  bus.ResetDuplicates();
  auto& m = rex::system::PortAchievementManager();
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
  CHECK(!bus.Publish({2, 6}));  // ninguém mais inscrito: não enfileira
  CHECK(bus.Flush(2000ms));
  CHECK_EQ(n.load(), 1);
  CHECK_EQ(m.RegisterUnlockCallback(nullptr), 0u);
  bus.ClearCatalog();
  bus.ResetDuplicates();
}

TEST("gerenciador: conquista reinformada (ja obtida neste PC) nao gera evento") {
  InstallCatalog();
  auto& bus = AchievementBus::Instance();
  bus.ResetDuplicates();
  auto& m = rex::system::PortAchievementManager();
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
