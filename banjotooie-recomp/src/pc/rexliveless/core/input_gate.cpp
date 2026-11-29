// Implementação da porta de entrada (contrato em input_gate.h).
//
// Revisão 05: as fontes são chamadas SEM nenhuma trava. A lista é imutável e trocada inteira
// (copy-on-write): cada consulta pega uma referência à lista atual sob uma trava curtíssima e chama as
// fontes fora dela. Assim uma fonte lenta nunca faz a thread do jogo esperar por uma mudança na lista
// (o SRWLOCK do shared_mutex prioriza escritores) e não há inversão de travas com quem remove.
#include "core/input_gate.h"

#include <atomic>
#include <mutex>
#include <thread>
#include <utility>

namespace banjotooie::rexliveless {

namespace {

// Porta que a thread atual está consultando agora (fonte que chama a porta de volta). RAII guarda e
// restaura o valor anterior (portas diferentes aninhadas, exceções).
thread_local const void* t_querying_gate = nullptr;

class QueryScope {
 public:
  explicit QueryScope(const void* gate) : previous_(t_querying_gate) { t_querying_gate = gate; }
  ~QueryScope() { t_querying_gate = previous_; }
  QueryScope(const QueryScope&) = delete;
  QueryScope& operator=(const QueryScope&) = delete;

 private:
  const void* previous_;
};

}  // namespace

struct InputGate::Impl {
  struct Source {
    InputSourceHandle handle = 0;
    std::string name;
    InputBlockFn fn;
    std::atomic<bool> enabled{true};
    std::atomic<bool> removed{false};
    std::atomic<int> in_flight{0};  // consultas desta fonte em andamento (todas as threads)
  };
  using List = std::vector<std::shared_ptr<Source>>;

  mutable std::mutex mutex;  // protege só o ponteiro `list` e `next_handle` (nunca durante chamadas)
  std::shared_ptr<const List> list = std::make_shared<const List>();
  InputSourceHandle next_handle = 1;

  std::atomic<uint64_t> queries{0};
  std::atomic<uint64_t> blocked{0};
  std::atomic<uint64_t> failures{0};

  std::shared_ptr<const List> Snapshot() const {
    std::lock_guard lock(mutex);
    return list;
  }

  // Chama a fonte fora de qualquer trava, contando a chamada em andamento.
  bool Ask(Source& s) {
    // seq_cst de propósito (Dekker com RemoveSource: marca `removed` e depois lê `in_flight`).
    s.in_flight.fetch_add(1);
    bool r = false;
    if (!s.removed.load()) {
      try {
        r = s.fn();
      } catch (...) {
        failures.fetch_add(1, std::memory_order_relaxed);
        r = false;
      }
    }
    s.in_flight.fetch_sub(1);
    return r;
  }
};

InputGate::InputGate() : impl_(std::make_unique<Impl>()) {}
InputGate::~InputGate() = default;

InputGate& InputGate::Instance() {
  static InputGate* gate = new InputGate();  // nunca destruída (ver achievement_bus.cpp)
  return *gate;
}

InputSourceHandle InputGate::AddSource(std::string name, InputBlockFn fn) {
  if (!fn) return 0;
  auto s = std::make_shared<Impl::Source>();
  s->name = std::move(name);
  s->fn = std::move(fn);
  std::lock_guard lock(impl_->mutex);
  s->handle = impl_->next_handle++;
  auto next = std::make_shared<Impl::List>();
  next->reserve(impl_->list->size() + 1);
  for (const auto& old : *impl_->list) {
    if (!old->removed.load()) next->push_back(old);
  }
  next->push_back(std::move(s));
  const InputSourceHandle h = next->back()->handle;
  impl_->list = std::move(next);
  return h;
}

bool InputGate::RemoveSource(InputSourceHandle handle, bool wait) {
  if (handle == 0) return false;
  std::shared_ptr<Impl::Source> victim;
  {
    std::lock_guard lock(impl_->mutex);
    auto next = std::make_shared<Impl::List>();
    for (const auto& s : *impl_->list) {
      if (s->handle == handle && !s->removed.load()) {
        victim = s;
      } else if (!s->removed.load()) {
        next->push_back(s);
      }
    }
    if (!victim) return false;
    victim->removed.store(true);  // seq_cst (ver Ask)
    impl_->list = std::move(next);
  }
  // Espera as chamadas em andamento desta fonte terminarem (nenhuma trava segurada aqui). De dentro de
  // uma consulta desta porta não espera: a própria thread pode estar dentro da fonte.
  if (wait && t_querying_gate != impl_.get()) {
    while (victim->in_flight.load() != 0) std::this_thread::yield();
  }
  return true;
}

bool InputGate::SetSourceEnabled(InputSourceHandle handle, bool enabled) {
  const auto list = impl_->Snapshot();
  for (const auto& s : *list) {
    if (s->handle == handle && !s->removed.load()) {
      s->enabled.store(enabled);
      return true;
    }
  }
  return false;
}

bool InputGate::BlocksGameInput() {
  impl_->queries.fetch_add(1, std::memory_order_relaxed);
  if (t_querying_gate == impl_.get()) return false;  // fonte consultando a porta: sem recursão
  const auto list = impl_->Snapshot();
  QueryScope scope(impl_.get());
  bool blocks = false;
  for (const auto& s : *list) {
    if (!s->enabled.load(std::memory_order_acquire)) continue;
    if (impl_->Ask(*s)) {
      blocks = true;
      break;
    }
  }
  if (blocks) impl_->blocked.fetch_add(1, std::memory_order_relaxed);
  return blocks;
}

std::vector<std::string> InputGate::BlockingSources() {
  std::vector<std::string> names;
  if (t_querying_gate == impl_.get()) return names;
  const auto list = impl_->Snapshot();
  QueryScope scope(impl_.get());
  for (const auto& s : *list) {
    if (!s->enabled.load()) continue;
    if (impl_->Ask(*s)) names.push_back(s->name);
  }
  return names;
}

size_t InputGate::SourceCount() const {
  const auto list = impl_->Snapshot();
  size_t n = 0;
  for (const auto& s : *list) n += s->removed.load() ? 0 : 1;
  return n;
}

InputGate::Stats InputGate::stats() const {
  return {impl_->queries.load(), impl_->blocked.load(), impl_->failures.load()};
}

}  // namespace banjotooie::rexliveless
