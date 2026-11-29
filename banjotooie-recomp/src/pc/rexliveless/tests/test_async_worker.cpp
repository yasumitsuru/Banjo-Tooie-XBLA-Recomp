// Testes do AsyncWorker (core/async_worker.h): fila FIFO limitada, cancelamento/prazo cooperativos,
// exceções, Shutdown e destrutor.
//
// Princípios destes testes:
//  - nenhuma espera sem prazo: toda espera usa um limite (kLimit) e devolve false se estourar; o
//    CHECK correspondente falha em vez de pendurar o executável;
//  - nada de sleep "para dar tempo" a uma condição: sincronização por Gate (mutex + condition_variable)
//    ou por consulta limitada de stats(); os poucos sleeps servem só para deixar um PRAZO vencer;
//  - o estado compartilhado com as tarefas vive num shared_ptr copiado para dentro de cada lambda e é
//    declarado antes do AsyncWorker, então um CHECK que lance exceção nunca deixa a thread do
//    trabalhador apontando para memória já destruída;
//  - cada caso termina em bem menos de 2 s (o pior caso de espera é kLimit = 1,5 s e só ocorre quando
//    o caso já está falhando).
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <vector>

#include "core/async_worker.h"
#include "mini_test.h"

namespace {

using banjotooie::rexliveless::AsyncWorker;
using banjotooie::rexliveless::CancellationToken;
using namespace std::chrono_literals;

using Clock = std::chrono::steady_clock;
using St = AsyncWorker::Stats;

// Limite de qualquer espera dos testes.
constexpr std::chrono::milliseconds kLimit = 1500ms;

// Porta de uso único: Open() libera todos os que esperam em WaitFor().
class Gate {
 public:
  void Open() {
    {
      std::lock_guard<std::mutex> lock(mu_);
      open_ = true;
    }
    cv_.notify_all();
  }
  // true se a porta abriu dentro do prazo.
  bool WaitFor(std::chrono::milliseconds limit) {
    std::unique_lock<std::mutex> lock(mu_);
    return cv_.wait_for(lock, limit, [this] { return open_; });
  }

 private:
  std::mutex mu_;
  std::condition_variable cv_;
  bool open_ = false;
};

// Estado compartilhado entre o teste e as tarefas.
struct Shared {
  Gate started;   // aberta pela tarefa bloqueadora quando ela começa a rodar
  Gate release;   // aberta pelo teste para soltar a tarefa bloqueadora
  std::atomic<int> ran{0};
  std::atomic<int> ran2{0};
  std::atomic<bool> saw_cancel{false};
  std::atomic<int> inner_result{-1};
  std::atomic<long long> inner_ms{-1};
  std::mutex mu;
  std::vector<int> order;
};

// Espera (com prazo) até `pred()` ficar verdadeiro; consulta a cada 1 ms.
template <typename Pred>
bool WaitUntil(Pred pred, std::chrono::milliseconds limit = kLimit) {
  const auto end = Clock::now() + limit;
  while (!pred()) {
    if (Clock::now() >= end) return false;
    std::this_thread::sleep_for(1ms);
  }
  return true;
}

// Espera (com prazo) o contador `field` das estatísticas chegar a pelo menos `n`.
bool WaitStat(const AsyncWorker& w, uint64_t St::*field, uint64_t n) {
  return WaitUntil([&w, field, n] { return w.stats().*field >= n; });
}

// Espera cooperativa: true se o token cancelou (Cancel/Shutdown/prazo), false se o limite estourou.
bool CooperativeWait(const CancellationToken& token, std::chrono::milliseconds limit = kLimit) {
  const auto end = Clock::now() + limit;
  while (!token.cancelled()) {
    if (Clock::now() >= end) return false;
    std::this_thread::sleep_for(1ms);
  }
  return true;
}

// Tarefa que ocupa o trabalhador: avisa que começou e fica presa até `release` abrir, IGNORANDO o
// token (como uma tarefa mal comportada). O limite evita que um caso com falha pendure o executável.
AsyncWorker::Job Blocker(std::shared_ptr<Shared> s) {
  return [s](const CancellationToken&) {
    s->started.Open();
    s->release.WaitFor(kLimit);
  };
}

// Tarefa cooperativa: avisa que começou e só sai quando o token cancela (ou o limite estoura).
AsyncWorker::Job CooperativeBlocker(std::shared_ptr<Shared> s) {
  return [s](const CancellationToken& token) {
    s->started.Open();
    s->saw_cancel = CooperativeWait(token);
  };
}

// Tarefa que não faz nada.
void Noop(const CancellationToken&) {}

// Invariante do contrato quando não há mais pendentes nem tarefa em execução.
uint64_t Settled(const St& st) { return st.completed + st.failed + st.cancelled + st.expired; }

}  // namespace

TEST("async: tarefa roda e conta completed") {
  auto s = std::make_shared<Shared>();
  AsyncWorker w("teste-basico");
  const auto id = w.Submit([s](const CancellationToken&) { s->ran.fetch_add(1); });
  CHECK(id.has_value());
  CHECK(WaitStat(w, &St::completed, 1));
  CHECK_EQ(s->ran.load(), 1);
  const St st = w.stats();
  CHECK_EQ(st.submitted, 1u);
  CHECK_EQ(st.completed, 1u);
  CHECK_EQ(st.failed, 0u);
  CHECK_EQ(st.cancelled, 0u);
  CHECK_EQ(st.expired, 0u);
  CHECK_EQ(st.rejected, 0u);
}

TEST("async: parametros (nome, max_queue minimo 1, job vazia rejeitada)") {
  AsyncWorker w("nome-do-trabalhador", 0);
  CHECK(w.name() == "nome-do-trabalhador");
  CHECK_EQ(w.max_queue(), size_t{1});  // 0 vira o mínimo efetivo 1

  AsyncWorker w2("outro", 7);
  CHECK_EQ(w2.max_queue(), size_t{7});

  CHECK(!w.Submit(AsyncWorker::Job{}).has_value());
  const St st = w.stats();
  CHECK_EQ(st.rejected, 1u);
  CHECK_EQ(st.submitted, 0u);
}

TEST("async: ordem FIFO") {
  auto s = std::make_shared<Shared>();
  AsyncWorker w("fifo", 32);
  CHECK(w.Submit(Blocker(s)).has_value());
  CHECK(s->started.WaitFor(kLimit));

  // Com o trabalhador ocupado, as tarefas se acumulam na fila e precisam sair na ordem de entrada.
  std::vector<uint64_t> ids;
  for (int i = 0; i < 10; ++i) {
    const auto id = w.Submit([s, i](const CancellationToken&) {
      std::lock_guard<std::mutex> lock(s->mu);
      s->order.push_back(i);
    });
    CHECK(id.has_value());
    ids.push_back(*id);
  }
  for (size_t i = 1; i < ids.size(); ++i) CHECK(ids[i] > ids[i - 1]);  // ids crescentes

  s->release.Open();
  CHECK(WaitStat(w, &St::completed, 11));  // o bloqueador + as 10
  std::lock_guard<std::mutex> lock(s->mu);
  CHECK_EQ(s->order.size(), size_t{10});
  for (int i = 0; i < 10; ++i) CHECK_EQ(s->order[static_cast<size_t>(i)], i);
}

TEST("async: fila cheia devolve nullopt e conta rejected") {
  auto s = std::make_shared<Shared>();
  AsyncWorker w("fila-cheia", 2);
  CHECK(w.Submit(Blocker(s)).has_value());
  CHECK(s->started.WaitFor(kLimit));  // em execução: NÃO conta no limite da fila

  CHECK(w.Submit(Noop).has_value());  // pendente 1
  CHECK(w.Submit(Noop).has_value());  // pendente 2 (fila cheia)
  CHECK(!w.Submit(Noop).has_value());
  CHECK(!w.Submit(Noop).has_value());

  St st = w.stats();
  CHECK_EQ(st.submitted, 3u);  // bloqueador + 2 pendentes; as recusadas não entram
  CHECK_EQ(st.rejected, 2u);

  s->release.Open();
  CHECK(WaitStat(w, &St::completed, 3));
  st = w.stats();
  CHECK_EQ(st.completed, 3u);
  CHECK_EQ(st.rejected, 2u);
  CHECK(w.Submit(Noop).has_value());  // esvaziou: volta a aceitar
}

TEST("async: Cancel de pendente nunca roda") {
  auto s = std::make_shared<Shared>();
  AsyncWorker w("cancel-pendente", 8);
  CHECK(w.Submit(Blocker(s)).has_value());
  CHECK(s->started.WaitFor(kLimit));

  const auto victim = w.Submit([s](const CancellationToken&) { s->ran.fetch_add(1); });
  CHECK(victim.has_value());
  CHECK(w.Cancel(*victim));
  CHECK(!w.Cancel(*victim));    // já descartada
  CHECK(!w.Cancel(999999));     // id desconhecido
  CHECK_EQ(w.stats().cancelled, 1u);

  // Sentinela depois dela: se a cancelada fosse rodar, rodaria antes (FIFO).
  CHECK(w.Submit([s](const CancellationToken&) { s->ran2.fetch_add(1); }).has_value());
  s->release.Open();
  CHECK(WaitStat(w, &St::completed, 2));  // bloqueador + sentinela
  CHECK_EQ(s->ran.load(), 0);             // a cancelada nunca rodou
  CHECK_EQ(s->ran2.load(), 1);
  const St st = w.stats();
  CHECK_EQ(st.submitted, 3u);
  CHECK_EQ(st.cancelled, 1u);
}

TEST("async: Cancel de em execucao marca o token e a tarefa sai") {
  auto s = std::make_shared<Shared>();
  AsyncWorker w("cancel-execucao", 8);
  const auto id = w.Submit(CooperativeBlocker(s));
  CHECK(id.has_value());
  CHECK(s->started.WaitFor(kLimit));

  CHECK(w.Cancel(*id));
  CHECK(WaitStat(w, &St::cancelled, 1));
  CHECK(s->saw_cancel.load());  // a tarefa viu token.cancelled() e saiu
  const St st = w.stats();
  CHECK_EQ(st.cancelled, 1u);
  CHECK_EQ(st.completed, 0u);
  CHECK_EQ(st.expired, 0u);
  CHECK(!w.Cancel(*id));  // já terminou

  // O trabalhador continua vivo para a próxima tarefa.
  CHECK(w.Submit(Noop).has_value());
  CHECK(WaitStat(w, &St::completed, 1));
}

TEST("async: Cancel de id desconhecido ou ja concluido devolve false") {
  AsyncWorker w("cancel-falso");
  const auto id = w.Submit(Noop);
  CHECK(id.has_value());
  CHECK(WaitStat(w, &St::completed, 1));
  CHECK(!w.Cancel(*id));
  CHECK(!w.Cancel(0));
  CHECK(!w.Cancel(123456789));
  CHECK_EQ(w.stats().cancelled, 0u);
}

TEST("async: prazo vencido antes de comecar vira expired sem rodar") {
  auto s = std::make_shared<Shared>();
  AsyncWorker w("prazo-antes", 8);
  CHECK(w.Submit(Blocker(s)).has_value());
  CHECK(s->started.WaitFor(kLimit));

  CHECK(w.Submit([s](const CancellationToken&) { s->ran.fetch_add(1); }, 20ms).has_value());
  std::this_thread::sleep_for(60ms);  // deixa o prazo (20 ms) vencer enquanto o trabalhador está preso
  s->release.Open();

  CHECK(WaitStat(w, &St::expired, 1));
  CHECK_EQ(s->ran.load(), 0);  // nunca rodou

  // E o trabalhador segue funcionando.
  CHECK(w.Submit(Noop).has_value());
  CHECK(WaitStat(w, &St::completed, 2));  // bloqueador + a nova
  const St st = w.stats();
  CHECK_EQ(st.expired, 1u);
  CHECK_EQ(st.cancelled, 0u);
  CHECK_EQ(st.failed, 0u);
}

TEST("async: prazo vencido durante a execucao faz o token cancelar") {
  auto s = std::make_shared<Shared>();
  AsyncWorker w("prazo-durante", 8);
  const auto t0 = Clock::now();
  CHECK(w.Submit(CooperativeBlocker(s), 30ms).has_value());

  CHECK(WaitStat(w, &St::expired, 1));
  const auto elapsed = Clock::now() - t0;
  CHECK(s->saw_cancel.load());            // a tarefa viu token.cancelled() por causa do prazo
  CHECK(elapsed >= 25ms);                  // não cancelou antes do prazo
  CHECK(elapsed < kLimit);                 // e cancelou logo depois dele
  const St st = w.stats();
  CHECK_EQ(st.expired, 1u);                // terminou com o prazo vencido (sem Cancel explícito)
  CHECK_EQ(st.cancelled, 0u);
  CHECK_EQ(st.completed, 0u);
}

TEST("async: prazo gigante ou negativo nao quebra e a tarefa roda") {
  auto s = std::make_shared<Shared>();
  AsyncWorker w("prazo-extremo", 8);
  CHECK(w.Submit([s](const CancellationToken& t) {
                   if (!t.cancelled()) s->ran.fetch_add(1);
                 },
                 std::chrono::milliseconds::max())
            .has_value());
  CHECK(w.Submit([s](const CancellationToken& t) {
                   if (!t.cancelled()) s->ran2.fetch_add(1);
                 },
                 -5ms)  // prazo <= 0 significa "sem prazo"
            .has_value());
  CHECK(WaitStat(w, &St::completed, 2));
  CHECK_EQ(s->ran.load(), 1);
  CHECK_EQ(s->ran2.load(), 1);
  CHECK_EQ(w.stats().expired, 0u);
}

TEST("async: prazo expirado na fila libera vaga da fila cheia") {
  auto s = std::make_shared<Shared>();
  AsyncWorker w("vaga", 1);
  CHECK(w.Submit(Blocker(s)).has_value());
  CHECK(s->started.WaitFor(kLimit));

  // Ocupa a única vaga com uma tarefa de prazo curto; enquanto está no prazo a fila está cheia.
  CHECK(w.Submit([s](const CancellationToken&) { s->ran.fetch_add(1); }, 100ms).has_value());
  CHECK(!w.Submit(Noop).has_value());
  CHECK_EQ(w.stats().rejected, 1u);

  // Depois do prazo, o Submit descarta a vencida e aproveita a vaga.
  std::this_thread::sleep_for(150ms);
  CHECK(w.Submit([s](const CancellationToken&) { s->ran2.fetch_add(1); }).has_value());
  CHECK_EQ(w.stats().expired, 1u);

  s->release.Open();
  CHECK(WaitStat(w, &St::completed, 2));  // bloqueador + a nova
  CHECK_EQ(s->ran.load(), 0);             // a vencida nunca rodou
  CHECK_EQ(s->ran2.load(), 1);
}

TEST("async: excecao na tarefa vira failed e o trabalhador continua") {
  auto s = std::make_shared<Shared>();
  AsyncWorker w("excecao", 8);
  CHECK(w.Submit([](const CancellationToken&) { throw std::runtime_error("falha de teste"); })
            .has_value());
  CHECK(w.Submit([](const CancellationToken&) { throw 42; }).has_value());  // exceção não-std
  CHECK(w.Submit([s](const CancellationToken&) { s->ran.fetch_add(1); }).has_value());

  CHECK(WaitStat(w, &St::completed, 1));
  const St st = w.stats();
  CHECK_EQ(st.failed, 2u);
  CHECK_EQ(st.completed, 1u);
  CHECK_EQ(s->ran.load(), 1);  // a tarefa depois das que falharam rodou
  CHECK_EQ(st.submitted, 3u);
}

TEST("async: Submit de dentro de uma tarefa nao trava") {
  auto s = std::make_shared<Shared>();
  AsyncWorker w("reentrante", 8);
  CHECK(w.Submit([&w, s](const CancellationToken&) {
                 const auto inner = w.Submit([s](const CancellationToken&) { s->ran2.fetch_add(1); });
                 s->ran.store(inner.has_value() ? 1 : 0);
               })
            .has_value());
  CHECK(WaitStat(w, &St::completed, 2));
  CHECK_EQ(s->ran.load(), 1);
  CHECK_EQ(s->ran2.load(), 1);
}

TEST("async: Submit concorrente de varias threads") {
  auto s = std::make_shared<Shared>();
  AsyncWorker w("concorrente", 1000);
  std::atomic<int> accepted{0};
  std::vector<std::thread> threads;
  for (int t = 0; t < 4; ++t) {
    threads.emplace_back([&w, &accepted, s] {
      for (int i = 0; i < 50; ++i) {
        if (w.Submit([s](const CancellationToken&) { s->ran.fetch_add(1); }).has_value()) {
          accepted.fetch_add(1);
        }
      }
    });
  }
  for (auto& th : threads) th.join();

  CHECK_EQ(accepted.load(), 200);
  CHECK(WaitStat(w, &St::completed, 200));
  CHECK_EQ(s->ran.load(), 200);
  const St st = w.stats();
  CHECK_EQ(st.submitted, 200u);
  CHECK_EQ(st.rejected, 0u);
}

TEST("async: Shutdown descarta pendentes e marca a tarefa em execucao") {
  auto s = std::make_shared<Shared>();
  AsyncWorker w("shutdown", 8);
  CHECK(w.Submit(CooperativeBlocker(s)).has_value());
  CHECK(s->started.WaitFor(kLimit));
  for (int i = 0; i < 3; ++i) {
    CHECK(w.Submit([s](const CancellationToken&) { s->ran.fetch_add(1); }).has_value());
  }

  CHECK(w.Shutdown(kLimit));        // a tarefa cooperativa sai e a thread é juntada
  CHECK_EQ(s->ran.load(), 0);       // nenhuma pendente rodou
  CHECK(s->saw_cancel.load());      // a em execução viu o token cancelado
  const St st = w.stats();
  CHECK_EQ(st.submitted, 4u);
  CHECK_EQ(st.cancelled, 4u);       // 3 pendentes descartadas + a que estava rodando
  CHECK_EQ(st.completed, 0u);
  CHECK_EQ(Settled(st), st.submitted);
}

TEST("async: Shutdown e idempotente e seguro de varias threads") {
  auto s = std::make_shared<Shared>();
  AsyncWorker w("shutdown-multi", 8);
  CHECK(w.Submit(CooperativeBlocker(s)).has_value());
  CHECK(s->started.WaitFor(kLimit));
  for (int i = 0; i < 3; ++i) CHECK(w.Submit(Noop).has_value());

  auto go = std::make_shared<Gate>();
  std::atomic<int> trues{0};
  std::vector<std::thread> threads;
  for (int t = 0; t < 4; ++t) {
    threads.emplace_back([&w, &trues, go] {
      go->WaitFor(kLimit);  // todas largam juntas
      if (w.Shutdown(kLimit)) trues.fetch_add(1);
    });
  }
  go->Open();
  for (auto& th : threads) th.join();

  CHECK_EQ(trues.load(), 4);             // todas viram a thread terminar
  CHECK(w.Shutdown(0ms));                // depois de terminado, de novo: true na hora
  CHECK(w.Shutdown(kLimit));
  const St st = w.stats();
  CHECK_EQ(st.cancelled, 4u);            // as pendentes foram contadas UMA vez só
  CHECK_EQ(st.submitted, 4u);
  CHECK_EQ(Settled(st), st.submitted);
}

TEST("async: Shutdown com tarefa que ignora o token devolve false ate ela terminar") {
  auto s = std::make_shared<Shared>();
  AsyncWorker w("shutdown-preso", 8);
  CHECK(w.Submit(Blocker(s)).has_value());
  CHECK(s->started.WaitFor(kLimit));

  const auto t0 = Clock::now();
  CHECK(!w.Shutdown(30ms));  // a tarefa ignora o token: ainda roda
  CHECK(Clock::now() - t0 < 500ms);

  s->release.Open();
  CHECK(w.Shutdown(kLimit));  // agora a thread termina e é juntada
  const St st = w.stats();
  CHECK_EQ(st.submitted, 1u);
  CHECK_EQ(st.cancelled, 1u);  // terminou com o token cancelado pelo Shutdown
  CHECK_EQ(Settled(st), st.submitted);
}

TEST("async: Shutdown chamado de dentro da tarefa devolve false sem travar") {
  auto s = std::make_shared<Shared>();
  AsyncWorker w("shutdown-interno", 8);
  CHECK(w.Submit([&w, s](const CancellationToken&) {
                 const auto t0 = Clock::now();
                 // Esperar a própria thread terminar seria impossível: precisa devolver false na hora,
                 // apesar do prazo de 5 s pedido.
                 s->inner_result.store(w.Shutdown(5000ms) ? 1 : 0);
                 s->inner_ms.store(std::chrono::duration_cast<std::chrono::milliseconds>(
                                       Clock::now() - t0)
                                       .count());
               })
            .has_value());

  // Espera a tarefa ter rodado ANTES de desligar de fora: senão o Shutdown poderia descartá-la
  // pendente e o caso não provaria nada.
  CHECK(WaitUntil([s] { return s->inner_ms.load() >= 0; }));
  CHECK(w.Shutdown(kLimit));  // de fora: a tarefa termina logo e a thread é juntada
  CHECK_EQ(s->inner_result.load(), 0);
  CHECK(s->inner_ms.load() >= 0);
  CHECK(s->inner_ms.load() < 500);
  const St st = w.stats();
  CHECK_EQ(st.submitted, 1u);
  CHECK_EQ(Settled(st), st.submitted);
}

TEST("async: Submit depois do Shutdown e rejeitado") {
  auto s = std::make_shared<Shared>();
  AsyncWorker w("apos-shutdown", 8);
  CHECK(w.Shutdown(kLimit));
  CHECK(!w.Submit([s](const CancellationToken&) { s->ran.fetch_add(1); }).has_value());
  CHECK(!w.Submit(Noop).has_value());
  CHECK(!w.Cancel(1));
  const St st = w.stats();
  CHECK_EQ(st.rejected, 2u);
  CHECK_EQ(st.submitted, 0u);
  CHECK_EQ(s->ran.load(), 0);
}

TEST("async: destrutor com tarefa cooperativa em execucao termina rapido") {
  auto s = std::make_shared<Shared>();
  auto w = std::make_unique<AsyncWorker>("destrutor", 8);
  CHECK(w->Submit(CooperativeBlocker(s)).has_value());
  CHECK(s->started.WaitFor(kLimit));
  CHECK(w->Submit([s](const CancellationToken&) { s->ran.fetch_add(1); }).has_value());  // pendente

  const auto t0 = Clock::now();
  w.reset();  // Shutdown + join: a tarefa vê o token cancelado e sai
  const auto elapsed = Clock::now() - t0;

  CHECK(elapsed < 500ms);       // muito antes dos 5 s de kDefaultShutdownWait
  CHECK(s->saw_cancel.load());  // a tarefa saiu por cancelamento, não por estouro do limite
  CHECK_EQ(s->ran.load(), 0);   // a pendente foi descartada sem rodar
}

TEST("async: invariante submitted == completed+failed+cancelled+expired depois do Shutdown") {
  auto s = std::make_shared<Shared>();
  auto s2 = std::make_shared<Shared>();
  AsyncWorker w("invariante", 16);

  // Fase 1: uma que completa e uma que falha.
  CHECK(w.Submit(Noop).has_value());
  CHECK(w.Submit([](const CancellationToken&) { throw std::runtime_error("falha de teste"); })
            .has_value());
  CHECK(WaitStat(w, &St::completed, 1));
  CHECK(WaitStat(w, &St::failed, 1));

  // Fase 2: com o trabalhador preso, uma pendente de prazo curto (vai expirar) e outra normal.
  CHECK(w.Submit(Blocker(s)).has_value());
  CHECK(s->started.WaitFor(kLimit));
  CHECK(w.Submit(Noop, 15ms).has_value());
  CHECK(w.Submit(Noop).has_value());
  std::this_thread::sleep_for(50ms);  // o prazo de 15 ms vence na fila
  s->release.Open();
  CHECK(WaitStat(w, &St::expired, 1));
  CHECK(WaitStat(w, &St::completed, 3));  // primeira + bloqueador + a normal

  // Fase 3: tarefa cooperativa em execução com duas pendentes; o Shutdown cancela as três.
  CHECK(w.Submit(CooperativeBlocker(s2)).has_value());
  CHECK(s2->started.WaitFor(kLimit));
  CHECK(w.Submit(Noop).has_value());
  CHECK(w.Submit(Noop).has_value());
  CHECK(w.Shutdown(kLimit));

  const St st = w.stats();
  CHECK_EQ(st.submitted, 8u);
  CHECK_EQ(st.completed, 3u);
  CHECK_EQ(st.failed, 1u);
  CHECK_EQ(st.expired, 1u);
  CHECK_EQ(st.cancelled, 3u);
  CHECK_EQ(Settled(st), st.submitted);  // nada se perdeu nem foi contado duas vezes
}

TEST("async: Submit nunca bloqueia mesmo com a tarefa atual presa") {
  auto s = std::make_shared<Shared>();
  AsyncWorker w("nao-bloqueia", 16);
  CHECK(w.Submit(Blocker(s)).has_value());  // presa até `release`, ignorando o token
  CHECK(s->started.WaitFor(kLimit));

  // 40 Submits: 16 cabem na fila, 24 são recusados. Nenhum pode esperar a tarefa presa.
  int accepted = 0;
  int refused = 0;
  uint64_t first_id = 0;
  Clock::duration worst{0};
  const auto t0 = Clock::now();
  for (int i = 0; i < 40; ++i) {
    const auto a = Clock::now();
    const auto id = w.Submit(Noop);
    const auto b = Clock::now();
    worst = std::max(worst, b - a);
    if (id) {
      if (accepted == 0) first_id = *id;
      ++accepted;
    } else {
      ++refused;
    }
  }
  const bool cancelled = w.Cancel(first_id);  // Cancel de pendente também não espera
  const St st = w.stats();                    // nem stats()
  const auto total = Clock::now() - t0;

  CHECK_EQ(accepted, 16);
  CHECK_EQ(refused, 24);
  CHECK(cancelled);
  CHECK_EQ(st.rejected, 24u);
  CHECK(worst < 50ms);  // cada chamada
  CHECK(total < 50ms);  // todas juntas

  s->release.Open();  // solta a tarefa presa; o destrutor cuida do resto
}
