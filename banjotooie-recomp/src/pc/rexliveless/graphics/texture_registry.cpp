// Registro de texturas RGBA (Missão 02 do plano RexLiveless; código próprio). Contrato, regra de quadros e
// o que o SDK faz ao destruir texturas: ver texture_registry.h.
//
// Estrutura interna: tabela de posições (Slot) com três listas encadeadas por índice, sem alocar nada
// depois que a posição existe:
//   - LRU das vivas (lru_head_ = mais recente, lru_tail_ = menos recente);
//   - posições livres (LIFO);
//   - posições "no lixo": a textura já saiu da tabela, mas o objeto só é destruído em CollectGarbage().
// Uma posição no lixo NÃO é reaproveitada antes da coleta; assim um handle antigo nunca enxerga outra
// textura, mesmo sem olhar a geração.
#include "graphics/texture_registry.h"

#include <array>
#include <utility>

namespace banjotooie::rexliveless {

namespace {

// Texturas destruídas por vez (fora da trava) em CollectGarbage(). Lote fixo na pilha: coletar nunca
// aloca memória.
constexpr size_t kGcBatch = 32;

// Próxima geração de uma posição; pula o 0 (reservado para "handle nulo") se o contador der a volta.
uint32_t NextGeneration(uint32_t generation) {
  ++generation;
  return generation == 0 ? 1u : generation;
}

}  // namespace

TextureRegistry::TextureRegistry(Factory factory, size_t budget_bytes)
    : factory_(std::move(factory)), budget_bytes_(budget_bytes) {}

TextureRegistry::~TextureRegistry() {
  // Contrato: ninguém mais usa o registro aqui. Move a tabela inteira para fora da trava e a destrói
  // (vivas e no lixo), mesmo que haja um quadro aberto.
  std::vector<Slot> doomed;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    doomed.swap(slots_);
    lru_head_ = lru_tail_ = free_head_ = garbage_head_ = kNil;
    live_count_ = live_bytes_ = garbage_count_ = 0;
  }
  doomed.clear();
}

void TextureRegistry::CountFailure() {
  std::lock_guard<std::mutex> lock(mutex_);
  ++stats_.failed;
}

std::optional<TextureHandle> TextureRegistry::Create(uint32_t w, uint32_t h, const uint8_t* rgba) {
  if (w == 0 || h == 0 || w > kMaxImageDimension || h > kMaxImageDimension || rgba == nullptr ||
      !factory_) {
    CountFailure();
    return std::nullopt;
  }
  const uint64_t bytes = uint64_t{w} * h * 4;  // <= 64 MiB graças ao limite de dimensões
  if (budget_bytes_ != 0 && bytes > budget_bytes_) {
    CountFailure();
    return std::nullopt;
  }

  // A Factory roda fora da trava: pode ser lenta (GPU) e não deve bloquear Get() de outras threads.
  std::unique_ptr<rex::ui::ImmediateTexture> texture;
  try {
    texture = factory_(w, h, rgba);
  } catch (...) {
    texture.reset();
  }
  if (!texture) {
    CountFailure();
    return std::nullopt;
  }

  try {
    std::lock_guard<std::mutex> lock(mutex_);
    uint32_t index;
    if (free_head_ != kNil) {
      index = free_head_;
      free_head_ = slots_[index].next;
    } else {
      if (slots_.size() >= kMaxSlots) {
        ++stats_.failed;
        return std::nullopt;  // `texture` nunca foi entregue: é destruída aqui mesmo
      }
      slots_.emplace_back();  // único ponto que pode lançar (bad_alloc); nada foi alterado antes
      index = static_cast<uint32_t>(slots_.size() - 1);
    }

    Slot& slot = slots_[index];
    slot.state = State::kLive;
    slot.bytes = bytes;
    slot.texture = std::move(texture);
    slot.last_use_frame = frame_;
    slot.next = slot.prev = kNil;
    const TextureHandle handle{index + 1, slot.generation};
    LruPushFrontLocked(index);
    ++live_count_;
    live_bytes_ += bytes;
    ++stats_.created;
    // A recém-criada é a mais recente e cabe sozinha no orçamento (checado acima): nunca é a despejada.
    EnforceBudgetLocked();
    return handle;
  } catch (...) {
    // Falta de memória ao crescer a tabela. `texture` (ainda dona do objeto) é destruída ao sair.
    CountFailure();
    return std::nullopt;
  }
}

std::optional<TextureHandle> TextureRegistry::Create(const DecodedImage& image) {
  // Dimensões primeiro: evita overflow ao calcular width * height * 4 com valores gigantes.
  if (image.width == 0 || image.height == 0 || image.width > kMaxImageDimension ||
      image.height > kMaxImageDimension ||
      image.rgba.size() != size_t{image.width} * image.height * 4) {
    CountFailure();
    return std::nullopt;
  }
  return Create(image.width, image.height, image.rgba.data());
}

rex::ui::ImmediateTexture* TextureRegistry::Get(TextureHandle handle) {
  std::lock_guard<std::mutex> lock(mutex_);
  const uint32_t index = LiveIndexLocked(handle);
  if (index == kNil) return nullptr;
  TouchLocked(index);
  return slots_[index].texture.get();
}

bool TextureRegistry::Release(TextureHandle handle) {
  std::lock_guard<std::mutex> lock(mutex_);
  const uint32_t index = LiveIndexLocked(handle);
  if (index == kNil) return false;
  RetireLocked(index, /*evicted=*/false);
  return true;
}

void TextureRegistry::ReleaseAll() {
  std::lock_guard<std::mutex> lock(mutex_);
  while (lru_head_ != kNil) RetireLocked(lru_head_, /*evicted=*/false);
}

void TextureRegistry::BeginFrame() {
  std::lock_guard<std::mutex> lock(mutex_);
  ++frame_;
  in_frame_ = true;
}

void TextureRegistry::EndFrame() {
  std::lock_guard<std::mutex> lock(mutex_);
  in_frame_ = false;
}

bool TextureRegistry::in_frame() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return in_frame_;
}

uint64_t TextureRegistry::frame_index() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return frame_;
}

size_t TextureRegistry::CollectGarbage() {
  size_t total = 0;
  for (;;) {
    std::array<std::unique_ptr<rex::ui::ImmediateTexture>, kGcBatch> batch;
    size_t n = 0;
    {
      std::lock_guard<std::mutex> lock(mutex_);
      // Nunca destrói durante o desenho: o ImGui ainda pode guardar o ponteiro até o fim do quadro. A
      // checagem se repete a cada lote, caso outra thread tenha aberto um quadro no meio da coleta.
      if (in_frame_) break;
      while (n < batch.size() && garbage_head_ != kNil) {
        const uint32_t index = garbage_head_;
        Slot& slot = slots_[index];
        garbage_head_ = slot.next;
        batch[n++] = std::move(slot.texture);
        slot.texture.reset();
        slot.state = State::kFree;
        slot.bytes = 0;
        slot.prev = kNil;
        slot.next = free_head_;
        free_head_ = index;
        --garbage_count_;
      }
      inflight_ += n;
    }
    if (n == 0) break;
    // Destruição fora da trava: o destrutor da textura chama o drawer (ver topo do cabeçalho).
    for (auto& texture : batch) texture.reset();
    {
      std::lock_guard<std::mutex> lock(mutex_);
      inflight_ -= n;
      stats_.destroyed += n;
    }
    total += n;
  }
  return total;
}

TextureRegistry::Stats TextureRegistry::stats() const {
  std::lock_guard<std::mutex> lock(mutex_);
  Stats out = stats_;
  out.live = live_count_;
  out.live_bytes = live_bytes_;
  out.pending_destroy = garbage_count_ + inflight_;
  return out;
}

// ---------------------------------------------------------------------------------------------------
// Internos (mutex_ travado)

uint32_t TextureRegistry::LiveIndexLocked(TextureHandle handle) const {
  if (!handle.valid()) return kNil;
  const size_t index = size_t{handle.id} - 1;
  if (index >= slots_.size()) return kNil;
  const Slot& slot = slots_[index];
  if (slot.state != State::kLive || slot.generation != handle.generation) return kNil;
  return static_cast<uint32_t>(index);
}

void TextureRegistry::LruUnlinkLocked(uint32_t index) {
  Slot& slot = slots_[index];
  if (slot.prev != kNil) {
    slots_[slot.prev].next = slot.next;
  } else {
    lru_head_ = slot.next;
  }
  if (slot.next != kNil) {
    slots_[slot.next].prev = slot.prev;
  } else {
    lru_tail_ = slot.prev;
  }
  slot.prev = slot.next = kNil;
}

void TextureRegistry::LruPushFrontLocked(uint32_t index) {
  Slot& slot = slots_[index];
  slot.prev = kNil;
  slot.next = lru_head_;
  if (lru_head_ != kNil) {
    slots_[lru_head_].prev = index;
  } else {
    lru_tail_ = index;
  }
  lru_head_ = index;
}

void TextureRegistry::TouchLocked(uint32_t index) {
  slots_[index].last_use_frame = frame_;
  if (lru_head_ != index) {
    LruUnlinkLocked(index);
    LruPushFrontLocked(index);
  }
}

bool TextureRegistry::ProtectedLocked(const Slot& slot) const {
  return in_frame_ && slot.last_use_frame == frame_;
}

// Tira a textura da tabela e a manda para o lixo. Não aloca nem lança; o handle fica inválido na hora
// (geração nova) e o objeto continua vivo até CollectGarbage().
void TextureRegistry::RetireLocked(uint32_t index, bool evicted) {
  Slot& slot = slots_[index];
  LruUnlinkLocked(index);
  --live_count_;
  live_bytes_ -= slot.bytes;
  if (evicted) {
    ++stats_.evicted;
  } else {
    ++stats_.released;
  }
  slot.state = State::kGarbage;
  slot.generation = NextGeneration(slot.generation);
  slot.next = garbage_head_;
  garbage_head_ = index;
  ++garbage_count_;
}

// Despeja da menos usada para a mais usada até caber no orçamento. Para quando a menos usada está
// protegida: as protegidas (usadas neste quadro) formam sempre o começo da lista LRU, porque Get()/Create()
// as movem para a frente; se a última está protegida, todas estão.
void TextureRegistry::EnforceBudgetLocked() {
  if (budget_bytes_ == 0) return;
  while (live_bytes_ > budget_bytes_ && lru_tail_ != kNil) {
    if (ProtectedLocked(slots_[lru_tail_])) break;
    RetireLocked(lru_tail_, /*evicted=*/true);
  }
}

}  // namespace banjotooie::rexliveless
