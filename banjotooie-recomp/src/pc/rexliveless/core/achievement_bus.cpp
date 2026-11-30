// Implementação do barramento de conquistas (contrato em achievement_bus.h).
#include "core/achievement_bus.h"

#include <atomic>
#include <condition_variable>
#include <map>
#include <mutex>
#include <unordered_set>
#include <utility>

#include "core/async_worker.h"

namespace banjotooie::rexliveless {

namespace {

// true enquanto a thread atual está entregando um evento do barramento (para o Unsubscribe/Flush
// saberem que não podem esperar o próprio callback terminar).
thread_local const void* t_dispatching_bus = nullptr;

class DispatchScope {
 public:
  explicit DispatchScope(const void* bus) : previous_(t_dispatching_bus) { t_dispatching_bus = bus; }
  ~DispatchScope() { t_dispatching_bus = previous_; }
  DispatchScope(const DispatchScope&) = delete;
  DispatchScope& operator=(const DispatchScope&) = delete;

 private:
  const void* previous_;
};

constexpr size_t kMaxPendingEvents = 256;

}  // namespace

struct AchievementBus::Impl {
  struct Subscriber {
    AchievementConsumer fn;
    std::atomic<bool> active{true};
    std::mutex call_mutex;  // segurado durante a chamada: Unsubscribe espera por ele
  };

  // Decrementa `outstanding` quando o evento termina, seja entregue ou descartado pelo Shutdown
  // (o AsyncWorker destrói a tarefa descartada, e com ela este objeto).
  struct PendingGuard {
    Impl* impl;
    explicit PendingGuard(Impl* i) : impl(i) {}
    ~PendingGuard() {
      std::lock_guard lock(impl->mutex);
      if (impl->outstanding > 0) --impl->outstanding;
      if (impl->outstanding == 0) impl->idle_cv.notify_all();
    }
  };

  mutable std::mutex mutex;
  std::condition_variable idle_cv;
  std::map<AchievementSubscription, std::shared_ptr<Subscriber>> subscribers;
  AchievementSubscription next_handle = 1;
  std::unordered_set<uint32_t> published_ids;
  uint64_t outstanding = 0;
  bool shutdown = false;
  Stats stats;

  mutable std::mutex catalog_mutex;
  AchievementListFn list_fn;
  AchievementImageFn image_fn;
  mutable std::optional<std::vector<AchievementRecord>> catalog_cache;
  mutable uint64_t catalog_generation = 0;  // muda a cada invalidação

  // ÚLTIMO membro: destruído primeiro, enquanto mutex/idle_cv acima ainda existem (o PendingGuard das
  // tarefas descartadas no destrutor do trabalhador usa os dois). Criado só no primeiro Subscribe
  // (sem consumidores não há thread). Escrito só com `mutex`.
  std::unique_ptr<AsyncWorker> worker;

  void Invalidate() {
    std::lock_guard lock(catalog_mutex);
    catalog_cache.reset();
    ++catalog_generation;
  }

  void Deliver(const AchievementUnlock& unlock, const CancellationToken& token) {
    std::vector<std::shared_ptr<Subscriber>> snapshot;
    {
      std::lock_guard lock(mutex);
      snapshot.reserve(subscribers.size());
      for (const auto& [handle, sub] : subscribers) snapshot.push_back(sub);
    }
    DispatchScope scope(this);
    for (const auto& sub : snapshot) {
      if (token.cancelled()) break;  // desligando: não começa novos consumidores
      std::lock_guard call(sub->call_mutex);
      if (!sub->active.load(std::memory_order_acquire)) continue;
      bool ok = true;
      try {
        sub->fn(unlock);
      } catch (...) {
        ok = false;  // exceção do consumidor nunca derruba o barramento nem os outros consumidores
      }
      std::lock_guard lock(mutex);
      if (ok) {
        ++stats.delivered;
      } else {
        ++stats.consumer_failures;
      }
    }
  }
};

AchievementBus::AchievementBus() : impl_(std::make_unique<Impl>()) {}

AchievementBus::~AchievementBus() { Shutdown(std::chrono::milliseconds(2000)); }

AchievementBus& AchievementBus::Instance() {
  // De propósito nunca destruída: o jogo pode sair por caminhos que não rodam destrutores estáticos
  // em ordem; o desligamento ordenado chama Shutdown() explicitamente (BanjoTooieApp::OnShutdown).
  static AchievementBus* bus = new AchievementBus();
  return *bus;
}

AchievementSubscription AchievementBus::Subscribe(AchievementConsumer consumer) {
  if (!consumer) return 0;
  auto sub = std::make_shared<Impl::Subscriber>();
  sub->fn = std::move(consumer);
  std::lock_guard lock(impl_->mutex);
  if (impl_->shutdown) return 0;
  if (!impl_->worker) {
    try {
      impl_->worker = std::make_unique<AsyncWorker>("rl-conquistas", kMaxPendingEvents);
    } catch (...) {
      return 0;  // não conseguiu criar a thread: inscrição recusada (nunca sucesso falso)
    }
  }
  const AchievementSubscription handle = impl_->next_handle++;
  impl_->subscribers.emplace(handle, std::move(sub));
  return handle;
}

bool AchievementBus::Unsubscribe(AchievementSubscription handle, bool wait) {
  std::shared_ptr<Impl::Subscriber> sub;
  {
    std::lock_guard lock(impl_->mutex);
    auto it = impl_->subscribers.find(handle);
    if (it == impl_->subscribers.end()) return false;
    sub = std::move(it->second);
    impl_->subscribers.erase(it);
  }
  sub->active.store(false, std::memory_order_release);
  // Fora de um callback do barramento: espera a chamada em andamento deste consumidor terminar.
  // Dentro de um callback: não espera (seria esperar a si mesmo); `active` já impede novas chamadas.
  if (wait && t_dispatching_bus != impl_.get()) {
    std::lock_guard wait_call(sub->call_mutex);
  }
  return true;
}

size_t AchievementBus::SubscriberCount() const {
  std::lock_guard lock(impl_->mutex);
  return impl_->subscribers.size();
}

bool AchievementBus::Publish(const AchievementUnlock& unlock) {
  impl_->Invalidate();  // o estado de uma conquista pode ter mudado (conquistas.txt)
  AsyncWorker* worker = nullptr;
  {
    std::lock_guard lock(impl_->mutex);
    if (impl_->shutdown) {
      ++impl_->stats.rejected;
      return false;
    }
    if (impl_->subscribers.empty() || !impl_->worker) {
      ++impl_->stats.no_consumers;  // ninguém para entregar: não enfileira nem marca como visto
      return false;
    }
    if (!impl_->published_ids.insert(unlock.id).second) {
      ++impl_->stats.duplicates;
      return false;
    }
    ++impl_->outstanding;
    worker = impl_->worker.get();  // vive até o destrutor do Impl (nunca é trocado depois de criado)
  }
  Impl* impl = impl_.get();
  auto guard = std::make_shared<Impl::PendingGuard>(impl);
  const auto id = worker->Submit([impl, unlock, guard](const CancellationToken& token) {
    impl->Deliver(unlock, token);
  });
  guard.reset();  // a tarefa (se aceita) tem a sua cópia; se recusada, o guard já decrementou
  std::lock_guard lock(impl_->mutex);
  if (!id) {
    // Fila cheia ou trabalhador desligando: o evento não vai ser entregue. Libera o id para uma nova
    // tentativa e conta como recusado.
    impl_->published_ids.erase(unlock.id);
    ++impl_->stats.rejected;
    return false;
  }
  ++impl_->stats.published;
  return true;
}

bool AchievementBus::Flush(std::chrono::milliseconds timeout) {
  if (t_dispatching_bus == impl_.get()) return false;  // esperaria o próprio evento
  std::unique_lock lock(impl_->mutex);
  return impl_->idle_cv.wait_for(lock, timeout, [this] { return impl_->outstanding == 0; });
}

bool AchievementBus::Shutdown(std::chrono::milliseconds wait) {
  AsyncWorker* worker = nullptr;
  {
    std::lock_guard lock(impl_->mutex);
    impl_->shutdown = true;
    worker = impl_->worker.get();
  }
  const bool done = worker ? worker->Shutdown(wait) : true;
  if (done) {
    // Nenhum callback roda mais: solta os consumidores fora da trava (os destrutores das capturas
    // podem rodar codigo de quem se inscreveu).
    std::map<AchievementSubscription, std::shared_ptr<Impl::Subscriber>> gone;
    {
      std::lock_guard lock(impl_->mutex);
      gone.swap(impl_->subscribers);
    }
  }
  return done;
}

bool AchievementBus::IsShutdown() const {
  std::lock_guard lock(impl_->mutex);
  return impl_->shutdown;
}

void AchievementBus::ResetDuplicates() {
  std::lock_guard lock(impl_->mutex);
  impl_->published_ids.clear();
}

AchievementBus::Stats AchievementBus::stats() const {
  std::lock_guard lock(impl_->mutex);
  return impl_->stats;
}

void AchievementBus::SetCatalog(AchievementListFn list, AchievementImageFn image) {
  std::lock_guard lock(impl_->catalog_mutex);
  impl_->list_fn = std::move(list);
  impl_->image_fn = std::move(image);
  impl_->catalog_cache.reset();
  ++impl_->catalog_generation;
}

void AchievementBus::ClearCatalog() { SetCatalog(nullptr, nullptr); }

void AchievementBus::InvalidateCatalog() { impl_->Invalidate(); }

std::vector<AchievementRecord> AchievementBus::ListAchievements() const {
  AchievementListFn fn;
  uint64_t generation = 0;
  {
    std::lock_guard lock(impl_->catalog_mutex);
    if (impl_->catalog_cache) return *impl_->catalog_cache;
    fn = impl_->list_fn;
    generation = impl_->catalog_generation;
  }
  if (!fn) return {};
  std::vector<AchievementRecord> list;
  try {
    list = fn();  // fora da trava: a fonte pode demorar (lê o XDBF e conquistas.txt)
  } catch (...) {
    return {};
  }
  if (!list.empty()) {
    std::lock_guard lock(impl_->catalog_mutex);
    // Só guarda se ninguém invalidou enquanto a lista era montada (senão ela pode estar velha).
    if (impl_->catalog_generation == generation) impl_->catalog_cache = list;
  }
  return list;
}

std::optional<AchievementRecord> AchievementBus::FindAchievement(uint32_t id) const {
  for (auto& r : ListAchievements()) {
    if (r.id == id) return std::move(r);
  }
  return std::nullopt;
}

std::optional<std::vector<uint8_t>> AchievementBus::AchievementImage(uint32_t image_id) const {
  if (image_id == 0) return std::nullopt;
  AchievementImageFn fn;
  {
    std::lock_guard lock(impl_->catalog_mutex);
    fn = impl_->image_fn;
  }
  if (!fn) return std::nullopt;
  try {
    return fn(image_id);
  } catch (...) {
    return std::nullopt;
  }
}

}  // namespace banjotooie::rexliveless
