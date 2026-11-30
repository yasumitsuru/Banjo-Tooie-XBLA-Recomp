// Testes do barramento de conquistas (core/achievement_bus.h).
#include <atomic>
#include <chrono>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <vector>

#include "core/achievement_bus.h"
#include "mini_test.h"

using namespace banjotooie::rexliveless;
using namespace std::chrono_literals;

namespace {
bool WaitFor(const std::function<bool()>& cond, std::chrono::milliseconds max = 2000ms) {
  const auto end = std::chrono::steady_clock::now() + max;
  while (std::chrono::steady_clock::now() < end) {
    if (cond()) return true;
    std::this_thread::sleep_for(1ms);
  }
  return cond();
}
}  // namespace

TEST("conquistas: varios consumidores recebem o mesmo evento") {
  AchievementBus bus;
  std::atomic<int> a{0}, b{0}, c{0};
  bus.Subscribe([&](const AchievementUnlock& u) { a += static_cast<int>(u.id); });
  bus.Subscribe([&](const AchievementUnlock& u) { b += static_cast<int>(u.id); });
  bus.Subscribe([&](const AchievementUnlock& u) { c += static_cast<int>(u.id); });
  CHECK(bus.Publish({7, 123}));
  CHECK(bus.Flush(2000ms));
  CHECK_EQ(a.load(), 7);
  CHECK_EQ(b.load(), 7);
  CHECK_EQ(c.load(), 7);
  CHECK_EQ(bus.stats().delivered, 3u);
}

TEST("conquistas: duplicada na sessao entregue uma vez; ResetDuplicates libera") {
  AchievementBus bus;
  std::atomic<int> n{0};
  bus.Subscribe([&](const AchievementUnlock&) { ++n; });
  CHECK(bus.Publish({3, 0}));
  CHECK(!bus.Publish({3, 0}));
  CHECK(bus.Flush(2000ms));
  CHECK_EQ(n.load(), 1);
  CHECK_EQ(bus.stats().duplicates, 1u);
  bus.ResetDuplicates();
  CHECK(bus.Publish({3, 0}));
  CHECK(bus.Flush(2000ms));
  CHECK_EQ(n.load(), 2);
}

TEST("conquistas: Unsubscribe para de entregar") {
  AchievementBus bus;
  std::atomic<int> n{0};
  const auto h = bus.Subscribe([&](const AchievementUnlock&) { ++n; });
  CHECK(h != 0);
  CHECK(bus.Publish({1, 0}));
  CHECK(bus.Flush(2000ms));
  CHECK(bus.Unsubscribe(h));
  CHECK(!bus.Unsubscribe(h));
  CHECK(!bus.Publish({2, 0}));  // sem consumidores: nada enfileirado
  CHECK(bus.Flush(2000ms));
  CHECK_EQ(n.load(), 1);
  CHECK_EQ(bus.SubscriberCount(), 0u);
  CHECK_EQ(bus.stats().no_consumers, 1u);
}

TEST("conquistas: excecao de um consumidor nao impede os outros") {
  AchievementBus bus;
  std::atomic<int> ok{0};
  bus.Subscribe([](const AchievementUnlock&) { throw std::runtime_error("falha simulada"); });
  bus.Subscribe([&](const AchievementUnlock&) { ++ok; });
  CHECK(bus.Publish({9, 0}));
  CHECK(bus.Publish({10, 0}));
  CHECK(bus.Flush(2000ms));
  CHECK_EQ(ok.load(), 2);
  CHECK_EQ(bus.stats().consumer_failures, 2u);
  CHECK_EQ(bus.stats().delivered, 2u);
}

TEST("conquistas: Publish nao bloqueia com consumidor lento") {
  AchievementBus bus;
  std::atomic<bool> release{false};
  bus.Subscribe([&](const AchievementUnlock&) {
    while (!release.load()) std::this_thread::sleep_for(1ms);
  });
  const auto t0 = std::chrono::steady_clock::now();
  for (uint32_t i = 1; i <= 20; ++i) CHECK(bus.Publish({i, 0}));
  const auto dt = std::chrono::steady_clock::now() - t0;
  CHECK(dt < 50ms);
  release = true;
  CHECK(bus.Flush(2000ms));
}

TEST("conquistas: Unsubscribe de dentro do proprio callback nao trava") {
  AchievementBus bus;
  std::atomic<int> n{0};
  AchievementSubscription self = 0;
  std::mutex m;
  self = bus.Subscribe([&](const AchievementUnlock&) {
    ++n;
    std::lock_guard lock(m);
    bus.Unsubscribe(self);
  });
  {
    std::lock_guard lock(m);  // garante que `self` já foi gravado antes do callback ler
  }
  CHECK(bus.Publish({1, 0}));
  CHECK(bus.Publish({2, 0}));
  CHECK(bus.Flush(2000ms));
  CHECK_EQ(n.load(), 1);
}

TEST("conquistas: Unsubscribe de outra thread espera o callback em andamento") {
  AchievementBus bus;
  std::atomic<bool> inside{false}, finished{false};
  const auto h = bus.Subscribe([&](const AchievementUnlock&) {
    inside = true;
    std::this_thread::sleep_for(150ms);
    finished = true;
  });
  CHECK(bus.Publish({5, 0}));
  CHECK(WaitFor([&] { return inside.load(); }));
  CHECK(bus.Unsubscribe(h));
  CHECK(finished.load());  // só voltou depois de o callback terminar
  CHECK(bus.Flush(2000ms));
}

TEST("conquistas: Shutdown durante callback e Publish depois recusado") {
  AchievementBus bus;
  std::atomic<bool> inside{false};
  std::atomic<int> calls{0};
  bus.Subscribe([&](const AchievementUnlock&) {
    ++calls;
    inside = true;
    std::this_thread::sleep_for(100ms);
  });
  CHECK(bus.Publish({1, 0}));
  CHECK(bus.Publish({2, 0}));
  CHECK(bus.Publish({3, 0}));
  CHECK(WaitFor([&] { return inside.load(); }));
  CHECK(bus.Shutdown(2000ms));
  CHECK(bus.IsShutdown());
  CHECK(!bus.Publish({4, 0}));
  CHECK(calls.load() >= 1);
  CHECK(calls.load() <= 1);  // os pendentes foram descartados
  CHECK(bus.Flush(500ms));   // nada pendente depois do desligamento
  CHECK_EQ(bus.Subscribe([](const AchievementUnlock&) {}), 0u);
}

TEST("conquistas: concorrencia de publicacao e inscricao") {
  AchievementBus bus;
  std::atomic<int> total{0};
  bus.Subscribe([&](const AchievementUnlock&) { ++total; });
  std::vector<std::thread> ts;
  for (int t = 0; t < 4; ++t) {
    ts.emplace_back([&, t] {
      for (uint32_t i = 0; i < 50; ++i) bus.Publish({static_cast<uint32_t>(t * 1000 + i), 0});
      for (int i = 0; i < 20; ++i) {
        const auto h = bus.Subscribe([](const AchievementUnlock&) {});
        bus.Unsubscribe(h);
      }
    });
  }
  for (auto& th : ts) th.join();
  CHECK(bus.Flush(3000ms));
  CHECK_EQ(total.load(), 200);
  CHECK_EQ(bus.stats().published, 200u);
  CHECK_EQ(bus.SubscriberCount(), 1u);
}

TEST("conquistas: catalogo lista, busca, imagem e fonte com excecao") {
  AchievementBus bus;
  CHECK(bus.ListAchievements().empty());
  CHECK(!bus.AchievementImage(5).has_value());
  bus.SetCatalog(
      [] {
        AchievementRecord r;
        r.id = 4;
        r.name = "Cadê o Mumbo?";
        r.image_id = 40;
        r.unlocked = true;
        r.unlock_filetime = 1234;
        return std::vector<AchievementRecord>{r};
      },
      [](uint32_t image_id) -> std::optional<std::vector<uint8_t>> {
        if (image_id == 40) return std::vector<uint8_t>{1, 2, 3};
        return std::nullopt;
      });
  CHECK_EQ(bus.ListAchievements().size(), 1u);
  CHECK(bus.FindAchievement(4).has_value());
  CHECK_EQ(bus.FindAchievement(4)->name, std::string("Cadê o Mumbo?"));
  CHECK(!bus.FindAchievement(5).has_value());
  CHECK_EQ(bus.AchievementImage(40)->size(), 3u);
  CHECK(!bus.AchievementImage(0).has_value());
  bus.SetCatalog([]() -> std::vector<AchievementRecord> { throw std::runtime_error("x"); },
                 [](uint32_t) -> std::optional<std::vector<uint8_t>> { throw 1; });
  CHECK(bus.ListAchievements().empty());
  CHECK(!bus.AchievementImage(40).has_value());
  bus.ClearCatalog();
  CHECK(bus.ListAchievements().empty());
}

TEST("conquistas: sem consumidores nada roda e o evento nao fica marcado como visto") {
  AchievementBus bus;
  CHECK(!bus.Publish({21, 0}));
  CHECK_EQ(bus.stats().no_consumers, 1u);
  CHECK_EQ(bus.stats().published, 0u);
  CHECK(bus.Shutdown(100ms));  // sem thread criada: desliga na hora
  AchievementBus bus2;
  CHECK(!bus2.Publish({21, 0}));
  std::atomic<int> n{0};
  bus2.Subscribe([&](const AchievementUnlock&) { ++n; });
  CHECK(bus2.Publish({21, 0}));  // quem se inscreveu depois ainda recebe
  CHECK(bus2.Flush(2000ms));
  CHECK_EQ(n.load(), 1);
}

TEST("conquistas: Flush de dentro do consumidor nao espera o proprio evento") {
  AchievementBus bus;
  std::atomic<int> flush_result{-1};
  bus.Subscribe([&](const AchievementUnlock&) { flush_result = bus.Flush(2000ms) ? 1 : 0; });
  const auto t0 = std::chrono::steady_clock::now();
  CHECK(bus.Publish({1, 0}));
  CHECK(bus.Flush(2000ms));
  CHECK_EQ(flush_result.load(), 0);
  CHECK(std::chrono::steady_clock::now() - t0 < 500ms);
}

TEST("conquistas: Unsubscribe sem espera volta na hora com callback em andamento") {
  AchievementBus bus;
  std::atomic<bool> inside{false}, release{false};
  const auto h = bus.Subscribe([&](const AchievementUnlock&) {
    inside = true;
    while (!release.load()) std::this_thread::sleep_for(1ms);
  });
  CHECK(bus.Publish({1, 0}));
  CHECK(WaitFor([&] { return inside.load(); }));
  const auto t0 = std::chrono::steady_clock::now();
  CHECK(bus.Unsubscribe(h, false));
  CHECK(std::chrono::steady_clock::now() - t0 < 50ms);
  release = true;
  CHECK(bus.Flush(2000ms));
}

TEST("conquistas: catalogo em cache, invalidado por Publish e SetCatalog; lista vazia nao fica") {
  AchievementBus bus;
  std::atomic<int> calls{0};
  std::atomic<bool> ready{false};
  bus.SetCatalog(
      [&] {
        ++calls;
        std::vector<AchievementRecord> v;
        if (ready.load()) v.push_back(AchievementRecord{});
        return v;
      },
      nullptr);
  CHECK(bus.ListAchievements().empty());  // jogo ainda sem tabela: não guarda
  CHECK(bus.ListAchievements().empty());
  CHECK_EQ(calls.load(), 2);
  ready = true;
  CHECK_EQ(bus.ListAchievements().size(), 1u);
  CHECK_EQ(bus.ListAchievements().size(), 1u);
  CHECK(bus.FindAchievement(0).has_value());
  CHECK_EQ(calls.load(), 3);  // as duas últimas consultas vieram do cache
  bus.Publish({5, 0});        // sem consumidores, mas invalida (o estado pode ter mudado)
  CHECK_EQ(bus.ListAchievements().size(), 1u);
  CHECK_EQ(calls.load(), 4);
  bus.InvalidateCatalog();
  CHECK_EQ(bus.ListAchievements().size(), 1u);
  CHECK_EQ(calls.load(), 5);
}

TEST("conquistas: Shutdown solta os consumidores (capturas destruidas)") {
  AchievementBus bus;
  auto vivo = std::make_shared<int>(1);
  std::weak_ptr<int> fraco = vivo;
  bus.Subscribe([vivo](const AchievementUnlock&) {});
  vivo.reset();
  CHECK(!fraco.expired());  // a captura do consumidor ainda o mantém
  CHECK(bus.Shutdown(2000ms));
  CHECK_EQ(bus.SubscriberCount(), 0u);
  CHECK(fraco.expired());
}
