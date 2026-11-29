// Testes da porta de entrada (core/input_gate.h).
#include <atomic>
#include <chrono>
#include <stdexcept>
#include <thread>
#include <vector>

#include "core/input_gate.h"
#include "mini_test.h"

using namespace banjotooie::rexliveless;
using namespace std::chrono_literals;

TEST("entrada: sem fontes nao bloqueia") {
  InputGate gate;
  CHECK(!gate.BlocksGameInput());
  CHECK_EQ(gate.SourceCount(), 0u);
}

TEST("entrada: fonte unica reproduz exatamente a resposta dela (comportamento atual do port)") {
  InputGate gate;
  std::atomic<bool> menu{false};
  gate.AddSource("pc_menu", [&] { return menu.load(); });
  CHECK(!gate.BlocksGameInput());
  menu = true;
  CHECK(gate.BlocksGameInput());
  menu = false;
  CHECK(!gate.BlocksGameInput());
}

TEST("entrada: qualquer fonte bloqueando bloqueia; nomes de quem bloqueia") {
  InputGate gate;
  std::atomic<bool> a{false}, b{false};
  gate.AddSource("pc_menu", [&] { return a.load(); });
  gate.AddSource("guide", [&] { return b.load(); });
  CHECK(!gate.BlocksGameInput());
  b = true;
  CHECK(gate.BlocksGameInput());
  const auto names = gate.BlockingSources();
  CHECK_EQ(names.size(), 1u);
  CHECK_EQ(names[0], std::string("guide"));
}

TEST("entrada: fonte desligada nao conta; removida some") {
  InputGate gate;
  const auto h = gate.AddSource("guide", [] { return true; });
  CHECK(gate.BlocksGameInput());
  CHECK(gate.SetSourceEnabled(h, false));
  CHECK(!gate.BlocksGameInput());
  CHECK(gate.SetSourceEnabled(h, true));
  CHECK(gate.RemoveSource(h));
  CHECK(!gate.RemoveSource(h));
  CHECK(!gate.BlocksGameInput());
  CHECK(!gate.SetSourceEnabled(h, true));
  CHECK_EQ(gate.AddSource("vazia", nullptr), 0u);
}

TEST("entrada: fonte com excecao nao congela o controle e e contada") {
  InputGate gate;
  gate.AddSource("defeito", []() -> bool { throw std::runtime_error("x"); });
  CHECK(!gate.BlocksGameInput());
  CHECK_EQ(gate.stats().source_failures, 1u);
  gate.AddSource("menu", [] { return true; });
  CHECK(gate.BlocksGameInput());
}

TEST("entrada: fonte que se remove durante a consulta nao trava") {
  InputGate gate;
  InputSourceHandle self = 0;
  self = gate.AddSource("uma_vez", [&] {
    gate.RemoveSource(self);
    return true;
  });
  CHECK(gate.BlocksGameInput());
  CHECK(!gate.BlocksGameInput());
  CHECK_EQ(gate.SourceCount(), 0u);
}

TEST("entrada: fonte que consulta a porta de volta nao entra em recursao") {
  InputGate gate;
  gate.AddSource("recursiva", [&] { return gate.BlocksGameInput(); });
  CHECK(!gate.BlocksGameInput());
}

TEST("entrada: RemoveSource de outra thread espera a consulta em andamento") {
  InputGate gate;
  std::atomic<bool> inside{false}, finished{false};
  const auto h = gate.AddSource("lenta", [&] {
    inside = true;
    std::this_thread::sleep_for(120ms);
    finished = true;
    return false;
  });
  std::thread q([&] { gate.BlocksGameInput(); });
  while (!inside.load()) std::this_thread::sleep_for(1ms);
  CHECK(gate.RemoveSource(h));
  CHECK(finished.load());
  q.join();
}

TEST("entrada: consultas concorrentes com mudancas na lista") {
  InputGate gate;
  std::atomic<bool> stop{false};
  gate.AddSource("menu", [] { return false; });
  std::vector<std::thread> readers;
  std::atomic<uint64_t> n{0};
  for (int i = 0; i < 3; ++i) {
    readers.emplace_back([&] {
      while (!stop.load()) {
        gate.BlocksGameInput();
        ++n;
      }
    });
  }
  for (int i = 0; i < 200; ++i) {
    const auto h = gate.AddSource("tmp", [] { return true; });
    gate.RemoveSource(h);
  }
  stop = true;
  for (auto& t : readers) t.join();
  CHECK(n.load() > 0);
  CHECK_EQ(gate.SourceCount(), 1u);
  CHECK(!gate.BlocksGameInput());
}

TEST("entrada: custo por consulta baixo (fonte unica)") {
  InputGate gate;
  gate.AddSource("menu", [] { return false; });
  const auto t0 = std::chrono::steady_clock::now();
  for (int i = 0; i < 100000; ++i) gate.BlocksGameInput();
  const auto us =
      std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - t0);
  // 100 mil consultas em menos de 200 ms = < 2 us cada (o jogo consulta algumas vezes por quadro).
  CHECK(us.count() < 200000);
}

TEST("entrada: fonte lenta nao atrasa AddSource nem consultas de outras threads") {
  InputGate gate;
  std::atomic<bool> inside{false}, release{false};
  gate.AddSource("lenta", [&] {
    inside = true;
    while (!release.load()) std::this_thread::sleep_for(1ms);
    return false;
  });
  std::thread q([&] { gate.BlocksGameInput(); });
  while (!inside.load()) std::this_thread::sleep_for(1ms);
  const auto t0 = std::chrono::steady_clock::now();
  const auto h = gate.AddSource("nova", [] { return true; });  // não espera a fonte lenta
  CHECK(h != 0);
  CHECK(gate.SetSourceEnabled(h, true));
  CHECK_EQ(gate.SourceCount(), 2u);
  CHECK(std::chrono::steady_clock::now() - t0 < 50ms);
  release = true;
  q.join();
  CHECK(gate.BlocksGameInput());  // a nova fonte bloqueia
}

TEST("entrada: RemoveSource sem espera volta na hora com a fonte em andamento") {
  InputGate gate;
  std::atomic<bool> inside{false}, release{false};
  const auto h = gate.AddSource("lenta", [&] {
    inside = true;
    while (!release.load()) std::this_thread::sleep_for(1ms);
    return false;
  });
  std::thread q([&] { gate.BlocksGameInput(); });
  while (!inside.load()) std::this_thread::sleep_for(1ms);
  const auto t0 = std::chrono::steady_clock::now();
  CHECK(gate.RemoveSource(h, false));
  CHECK(std::chrono::steady_clock::now() - t0 < 50ms);
  release = true;
  q.join();
  CHECK_EQ(gate.SourceCount(), 0u);
}

TEST("entrada: portas aninhadas na mesma thread nao se confundem") {
  InputGate outer, inner;
  inner.AddSource("interna", [] { return false; });
  outer.AddSource("consulta_a_interna", [&] { return !inner.BlocksGameInput(); });
  outer.AddSource("depois", [] { return true; });
  CHECK(outer.BlocksGameInput());
  // Depois da consulta aninhada, a thread continua podendo consultar as duas normalmente.
  CHECK(!inner.BlocksGameInput());
  CHECK(outer.BlocksGameInput());
  CHECK(outer.AddSource("mais", [] { return false; }) != 0);
}
