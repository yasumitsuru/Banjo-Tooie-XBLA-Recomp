// AsyncWorker: uma thread de trabalho com fila limitada, para a futura integração do RexLiveless
// (Guide estilo Xbox 360 com serviço online). Objetivo: NUNCA bloquear a thread do jogo — quem
// chama Submit/Cancel/stats só segura um mutex por instantes e nunca espera uma tarefa terminar.
//
// Contrato resumido:
//  - Uma única thread consome a fila em ordem FIFO (as tarefas de um mesmo AsyncWorker nunca
//    rodam em paralelo entre si).
//  - A fila é limitada (conta só as tarefas PENDENTES, não a que está em execução). Fila cheia ou
//    trabalhador desligando => Submit devolve std::nullopt na hora, sem bloquear.
//  - Cancelamento e prazo são COOPERATIVOS: a tarefa recebe um CancellationToken e deve consultá-lo
//    com frequência (ex.: entre etapas de rede). Nada mata uma tarefa à força, e a thread nunca é
//    solta com detach — por isso uma tarefa que ignora o token atrasa o Shutdown e o destrutor.
//  - Exceções lançadas pela tarefa são capturadas e contadas em Stats::failed.
//  - Totalmente thread-safe (mutex + condition_variable, sem espera ativa).
//
// Não chame Shutdown nem destrua o AsyncWorker de dentro de uma tarefa dele mesmo (o Shutdown
// detecta e devolve false sem esperar, mas o destrutor tentaria um join na própria thread).
#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

namespace banjotooie::rexliveless {

// Token de cancelamento: copiável, todas as cópias compartilham o mesmo estado. Fica "cancelado"
// quando (a) alguém pede cancelamento (Cancel/Shutdown) ou (b) o prazo da tarefa vence.
// Um token construído por conta própria nunca cancela (útil para chamar uma Job diretamente).
class CancellationToken {
 public:
  CancellationToken() : state_(std::make_shared<State>()) {}

  // true se a tarefa deve parar o quanto antes. Barato e seguro para chamar de qualquer thread.
  bool cancelled() const noexcept { return ExplicitlyCancelled() || DeadlineExpired(); }

 private:
  friend class AsyncWorker;

  using Clock = std::chrono::steady_clock;
  static constexpr Clock::rep kNoDeadline = std::numeric_limits<Clock::rep>::max();

  struct State {
    std::atomic<bool> cancel_requested{false};
    std::atomic<Clock::rep> deadline_ticks{kNoDeadline};
  };

  void RequestCancel() noexcept { state_->cancel_requested.store(true, std::memory_order_release); }
  void SetDeadline(Clock::time_point tp) noexcept {
    state_->deadline_ticks.store(tp.time_since_epoch().count(), std::memory_order_release);
  }
  bool ExplicitlyCancelled() const noexcept {
    return state_->cancel_requested.load(std::memory_order_acquire);
  }
  bool DeadlineExpired() const noexcept {
    const Clock::rep d = state_->deadline_ticks.load(std::memory_order_acquire);
    return d != kNoDeadline && Clock::now().time_since_epoch().count() >= d;
  }

  std::shared_ptr<State> state_;
};

class AsyncWorker {
 public:
  using Job = std::function<void(const CancellationToken&)>;

  // Contadores acumulados desde a criação. Invariante: submitted = completed + failed + cancelled
  // + expired + (pendentes) + (em execução). `rejected` conta Submit recusado e NÃO entra em
  // `submitted`.
  struct Stats {
    uint64_t submitted = 0;  // aceitas na fila
    uint64_t completed = 0;  // terminaram sem exceção e sem cancelamento/prazo vencido
    uint64_t failed = 0;     // lançaram exceção (capturada)
    uint64_t cancelled = 0;  // Cancel/Shutdown: pendentes descartadas + em execução que terminaram
                             // com o token cancelado explicitamente
    uint64_t expired = 0;    // prazo venceu antes de começar, ou terminaram com o prazo vencido
    uint64_t rejected = 0;   // Submit devolveu nullopt (fila cheia, desligando ou Job vazia)
  };

  // Prazo que o destrutor concede ao Shutdown antes do join incondicional.
  static constexpr std::chrono::milliseconds kDefaultShutdownWait{5000};

  // `max_queue` = máximo de tarefas pendentes (mínimo efetivo 1). `name` aparece no depurador.
  explicit AsyncWorker(std::string name, size_t max_queue = 64);

  // Shutdown(kDefaultShutdownWait) e depois join. Se uma tarefa ignorar o token, o destrutor
  // espera ela terminar (nunca faz detach): tarefas DEVEM respeitar o cancelamento.
  ~AsyncWorker();

  AsyncWorker(const AsyncWorker&) = delete;
  AsyncWorker& operator=(const AsyncWorker&) = delete;

  // Enfileira `job`; devolve o id ou std::nullopt se a fila está cheia, se o trabalhador está
  // desligando ou se `job` é vazia. Nunca bloqueia. `deadline` > 0: contado a partir do Submit; se
  // a tarefa não começou até o prazo é descartada como "expirada"; se já começou, o token passa a
  // reportar cancelled() quando o prazo vence (a tarefa precisa consultá-lo). 0 = sem prazo.
  std::optional<uint64_t> Submit(Job job,
                                 std::chrono::milliseconds deadline = std::chrono::milliseconds{0});

  // Pendente: sai da fila (conta em `cancelled`) e nunca roda. Em execução: marca o token (a
  // tarefa decide quando parar). true se o id estava pendente ou em execução; false caso contrário
  // (já terminou, já foi descartado ou id desconhecido).
  bool Cancel(uint64_t id);

  // Para de aceitar tarefas, descarta as pendentes (contam em `cancelled`), marca o token da que
  // está em execução e espera até `wait` a thread terminar. true = a thread terminou dentro do
  // prazo (e já foi juntada). false = a tarefa atual ainda roda; o destrutor ainda fará o join.
  // Idempotente e seguro de chamar de várias threads.
  bool Shutdown(std::chrono::milliseconds wait);

  Stats stats() const;
  const std::string& name() const noexcept { return name_; }
  size_t max_queue() const noexcept { return max_queue_; }

 private:
  struct Task {
    uint64_t id = 0;
    Job job;
    CancellationToken token;
  };

  void Run();
  void JoinWorker();

  const std::string name_;
  const size_t max_queue_;

  mutable std::mutex mutex_;
  std::condition_variable work_cv_;    // acorda o trabalhador (nova tarefa ou desligamento)
  std::condition_variable exited_cv_;  // acorda quem espera a thread terminar
  std::deque<Task> queue_;
  uint64_t next_id_ = 1;
  bool stopping_ = false;
  bool exited_ = false;
  bool running_ = false;
  uint64_t running_id_ = 0;
  CancellationToken running_token_;
  Stats stats_;

  std::mutex join_mutex_;
  std::thread::id worker_id_;
  std::thread thread_;  // sempre o ÚLTIMO membro: só inicia com todo o resto construído
};

}  // namespace banjotooie::rexliveless
