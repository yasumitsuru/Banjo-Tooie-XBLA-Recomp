// Implementação do AsyncWorker (ver async_worker.h para o contrato).
#include "core/async_worker.h"

#include <algorithm>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace banjotooie::rexliveless {

namespace {

// Teto para prazos absurdos: evita estouro de inteiro em now() + deadline.
constexpr std::chrono::milliseconds kMaxDeadline = std::chrono::hours(24 * 365);

// Dá um nome à thread no depurador/ETW (só diagnóstico; falhar aqui é inofensivo).
void NameCurrentThread(const std::string& name) {
#ifdef _WIN32
  if (name.empty()) return;
  const int n = MultiByteToWideChar(CP_UTF8, 0, name.c_str(), -1, nullptr, 0);
  if (n <= 0) return;
  std::wstring wide(static_cast<size_t>(n), L'\0');
  if (MultiByteToWideChar(CP_UTF8, 0, name.c_str(), -1, wide.data(), n) <= 0) return;
  SetThreadDescription(GetCurrentThread(), wide.c_str());
#else
  (void)name;
#endif
}

}  // namespace

AsyncWorker::AsyncWorker(std::string name, size_t max_queue)
    : name_(std::move(name)), max_queue_(std::max<size_t>(max_queue, 1)) {
  thread_ = std::thread([this] { Run(); });
  // Gravado só aqui, antes de o objeto ser publicado: nenhuma tarefa existe ainda para lê-lo.
  worker_id_ = thread_.get_id();
}

AsyncWorker::~AsyncWorker() {
  Shutdown(kDefaultShutdownWait);
  JoinWorker();  // se a tarefa atual ignora o token, bloqueia até ela terminar (nunca detach)
}

std::optional<uint64_t> AsyncWorker::Submit(Job job, std::chrono::milliseconds deadline) {
  // Declarados ANTES do lock: seus destrutores (que podem rodar código do chamador, via capturas
  // do std::function) executam depois que o mutex já foi liberado.
  Task task;
  std::vector<Task> descartadas;

  std::unique_lock lock(mutex_);
  if (!job || stopping_) {
    ++stats_.rejected;
    return std::nullopt;
  }
  if (queue_.size() >= max_queue_) {
    // Antes de recusar, libera as vagas ocupadas por tarefas cujo prazo já venceu.
    for (auto it = queue_.begin(); it != queue_.end();) {
      if (it->token.DeadlineExpired()) {
        ++stats_.expired;
        descartadas.push_back(std::move(*it));
        it = queue_.erase(it);
      } else {
        ++it;
      }
    }
    if (queue_.size() >= max_queue_) {
      ++stats_.rejected;
      return std::nullopt;
    }
  }

  task.id = next_id_++;
  task.job = std::move(job);
  if (deadline > std::chrono::milliseconds::zero()) {
    deadline = std::min(deadline, kMaxDeadline);
    task.token.SetDeadline(CancellationToken::Clock::now() + deadline);
  }
  const uint64_t id = task.id;
  queue_.push_back(std::move(task));
  ++stats_.submitted;
  lock.unlock();
  work_cv_.notify_one();
  return id;
}

bool AsyncWorker::Cancel(uint64_t id) {
  Task removida;  // destruída depois do lock
  std::unique_lock lock(mutex_);
  for (auto it = queue_.begin(); it != queue_.end(); ++it) {
    if (it->id == id) {
      removida = std::move(*it);
      queue_.erase(it);
      ++stats_.cancelled;
      return true;
    }
  }
  if (running_ && running_id_ == id) {
    running_token_.RequestCancel();
    return true;
  }
  return false;
}

bool AsyncWorker::Shutdown(std::chrono::milliseconds wait) {
  std::deque<Task> descartadas;  // destruídas depois do lock
  {
    std::unique_lock lock(mutex_);
    if (!stopping_) {
      stopping_ = true;
      stats_.cancelled += queue_.size();
      descartadas.swap(queue_);
    }
    if (running_) running_token_.RequestCancel();
  }
  work_cv_.notify_all();
  descartadas.clear();  // destrói as capturas já descartadas, sem segurar o mutex

  // Chamado de dentro de uma tarefa: esperar a própria thread terminar seria impossível.
  if (std::this_thread::get_id() == worker_id_) return false;

  if (wait < std::chrono::milliseconds::zero()) wait = std::chrono::milliseconds::zero();
  bool exited;
  {
    std::unique_lock lock(mutex_);
    exited = exited_cv_.wait_for(lock, wait, [this] { return exited_; });
  }
  if (exited) JoinWorker();
  return exited;
}

AsyncWorker::Stats AsyncWorker::stats() const {
  std::lock_guard lock(mutex_);
  return stats_;
}

void AsyncWorker::JoinWorker() {
  std::lock_guard lock(join_mutex_);
  if (thread_.joinable()) thread_.join();
}

void AsyncWorker::Run() {
  NameCurrentThread(name_);

  std::unique_lock lock(mutex_);
  for (;;) {
    work_cv_.wait(lock, [this] { return stopping_ || !queue_.empty(); });
    if (stopping_) break;  // o Shutdown já esvaziou a fila e contou as descartadas

    Task task = std::move(queue_.front());
    queue_.pop_front();

    if (task.token.DeadlineExpired()) {
      // Não começou a tempo: descarta sem executar.
      ++stats_.expired;
      lock.unlock();
      task.job = nullptr;  // destrutor das capturas fora do lock
      lock.lock();
      continue;
    }

    running_ = true;
    running_id_ = task.id;
    running_token_ = task.token;
    lock.unlock();

    bool threw = false;
    try {
      task.job(task.token);
    } catch (...) {
      threw = true;  // nunca deixa a exceção derrubar o processo; só é contada
    }
    task.job = nullptr;  // destrutor das capturas fora do lock

    lock.lock();
    running_ = false;
    running_id_ = 0;
    if (threw) {
      ++stats_.failed;
    } else if (task.token.ExplicitlyCancelled()) {
      ++stats_.cancelled;
    } else if (task.token.DeadlineExpired()) {
      ++stats_.expired;
    } else {
      ++stats_.completed;
    }
    running_token_ = CancellationToken();  // solta a referência ao estado da tarefa que acabou
  }

  exited_ = true;
  lock.unlock();
  exited_cv_.notify_all();
}

}  // namespace banjotooie::rexliveless
