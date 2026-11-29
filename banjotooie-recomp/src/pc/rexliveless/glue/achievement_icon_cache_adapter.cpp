// Adaptador de rex::ui::AchievementIconCache para o port Banjo-Tooie (Missão 02 do plano RexLiveless;
// código próprio). Forma da API: compat_include/rex/ui/overlay/achievement_icon_cache.h.
//
// Fluxo de GetIcon(): image_id -> bytes da imagem no barramento de conquistas (catálogo do port, imagens
// do XDBF do jogo) -> DecodeImageToRgba8 (WIC) -> TextureRegistry -> ImmediateDrawer::CreateTexture.
//
// Decisões:
//   - O cabeçalho promete "o ponteiro vale até o cache ser destruído". Por isso este adaptador NUNCA
//     despeja nem libera uma textura enquanto vive: o orçamento do registro é só uma trava (um ícone novo
//     que não caberia vira "sem ícone"), o despejo LRU do registro não chega a acontecer, e não há
//     BeginFrame/EndFrame/CollectGarbage aqui. Tudo é destruído no destrutor, na thread de UI e antes do
//     ImmediateDrawer (ver texture_registry.h sobre a destruição de texturas no D3D12 do SDK).
//   - Há cache NEGATIVO: imagem ausente, corrompida ou grande demais não é decodificada de novo a cada
//     quadro. A entrada negativa expira (kNegativeRetry) porque o catálogo do port pode ser carregado
//     DEPOIS de o Guide pedir o primeiro ícone; negativo eterno deixaria o ícone ausente na sessão toda.
//   - GetIcon decodifica e cria a textura na própria thread de UI, uma única vez por image_id. Ícones têm
//     dezenas de pixels de lado, então o custo é desprezível; o trabalho é limitado por kMaxIconDimension.
//   - Nunca lança exceção para o overlay: qualquer falha vira nullptr.
#include <rex/ui/overlay/achievement_icon_cache.h>

#include <rex/ui/immediate_drawer.h>

#include <chrono>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <utility>

#include "core/achievement_bus.h"
#include "graphics/image_decode.h"
#include "graphics/texture_registry.h"

namespace brl = banjotooie::rexliveless;

namespace rex::ui {

namespace {

// Lado máximo aceito para um ícone (o do Xbox 360 tem 64 px). O decodificador aceita até 4096, mas
// um "ícone" desse tamanho é quase certamente dado corrompido ou malicioso.
constexpr uint32_t kMaxIconDimension = 1024;
// Limite de memória de textura do cache (bytes RGBA). Quem passar disso fica sem ícone.
constexpr size_t kIconBudgetBytes = size_t{64} * 1024 * 1024;
// Máximo de image_id distintos lembrados (positivos + negativos).
constexpr size_t kMaxCachedIds = 4096;
// Quanto tempo uma falha (negativa) vale antes de tentar de novo.
constexpr std::chrono::seconds kNegativeRetry{5};

// Fábrica do registro: cria a textura no drawer do app. Sem drawer, fábrica vazia (toda criação falha).
brl::TextureRegistry::Factory MakeFactory(ImmediateDrawer* drawer) {
  if (drawer == nullptr) return {};
  return [drawer](uint32_t w, uint32_t h, const uint8_t* rgba) {
    return drawer->CreateTexture(w, h, ImmediateTextureFilter::kLinear, /*is_repeated=*/false, rgba);
  };
}

}  // namespace

struct AchievementIconCache::Impl {
  struct Entry {
    brl::TextureHandle handle;  // válido = textura pronta; inválido = entrada negativa
    std::chrono::steady_clock::time_point retry_at{};  // só para negativas
  };

  explicit Impl(ImmediateDrawer* immediate_drawer)
      : drawer(immediate_drawer), registry(MakeFactory(immediate_drawer), kIconBudgetBytes) {}

  // Carrega, decodifica e cria a textura. nullopt = sem imagem, corrompida, grande demais ou sem memória.
  std::optional<brl::TextureHandle> Load(uint32_t image_id) {
    const auto bytes = brl::AchievementBus::Instance().AchievementImage(image_id);
    if (!bytes || bytes->empty()) return std::nullopt;
    // O limite do ícone vale ANTES de decodificar (revisão 05: não decodificar até 4096² na UI).
    const auto decoded = brl::DecodeImageToRgba8(bytes->data(), bytes->size(), kMaxIconDimension);
    if (!decoded || decoded->width > kMaxIconDimension || decoded->height > kMaxIconDimension) {
      return std::nullopt;
    }
    // Trava do orçamento: o registro despejaria texturas antigas para caber, o que quebraria a promessa
    // do cabeçalho; aqui recusamos o ícone novo.
    const uint64_t need = uint64_t{decoded->width} * decoded->height * 4;
    if (registry.stats().live_bytes + need > kIconBudgetBytes) return std::nullopt;
    return registry.Create(*decoded);
  }

  ImmediateTexture* GetIcon(uint32_t image_id) {
    std::lock_guard<std::mutex> lock(mutex);
    const auto now = std::chrono::steady_clock::now();

    if (const auto it = entries.find(image_id); it != entries.end()) {
      if (it->second.handle.valid()) {
        if (ImmediateTexture* texture = registry.Get(it->second.handle)) return texture;
        entries.erase(it);  // não deveria acontecer (nada é despejado); recarrega abaixo
      } else if (now < it->second.retry_at) {
        return nullptr;  // falha recente: não repete a decodificação a cada quadro
      } else {
        entries.erase(it);  // negativa vencida: tenta de novo
      }
    }

    if (entries.size() >= kMaxCachedIds) {
      std::erase_if(entries, [now](const auto& kv) {
        return !kv.second.handle.valid() && now >= kv.second.retry_at;
      });
      if (entries.size() >= kMaxCachedIds) return nullptr;  // cheio de positivas: sem espaço
    }

    const std::optional<brl::TextureHandle> handle = Load(image_id);
    Entry entry;
    if (handle) {
      entry.handle = *handle;
    } else {
      entry.retry_at = now + kNegativeRetry;
    }
    entries[image_id] = entry;
    return handle ? registry.Get(*handle) : nullptr;
  }

  ImmediateDrawer* drawer;
  std::mutex mutex;
  // Destruído antes do mutex e do drawer (ordem inversa da declaração): ao destruir o cache, as texturas
  // são devolvidas ao ImmediateDrawer, que precisa ainda estar vivo (ou, no pior caso, vira "zumbi").
  brl::TextureRegistry registry;
  std::unordered_map<uint32_t, Entry> entries;  // só handles; destruído antes do registro
};

// O parâmetro Runtime é aceito e não usado: o RexLiveless original lê a imagem pelo gerenciador de
// conquistas do kernel; no port os bytes das imagens vêm do catálogo do barramento (AchievementBus), que o
// port preenche a partir do XDBF do jogo.
AchievementIconCache::AchievementIconCache(ImmediateDrawer* immediate_drawer,
                                           [[maybe_unused]] rex::Runtime* runtime)
    : impl_(std::make_unique<Impl>(immediate_drawer)) {}

AchievementIconCache::~AchievementIconCache() = default;

ImmediateTexture* AchievementIconCache::GetIcon(const rex::system::AchievementInfo& achievement) {
  // Sem drawer ou sem imagem: nem consulta o barramento.
  if (!impl_ || impl_->drawer == nullptr || achievement.image_id == 0) return nullptr;
  try {
    return impl_->GetIcon(achievement.image_id);
  } catch (...) {
    return nullptr;  // overlay nunca recebe exceção (p.ex. falta de memória)
  }
}

}  // namespace rex::ui
