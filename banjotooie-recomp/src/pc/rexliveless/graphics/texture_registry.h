// Registro de texturas RGBA para o ImGui/D3D12 do RexLiveless (Missão 02 do plano RexLiveless; código
// próprio).
//
// Problema que resolve: o ImGui do SDK recebe a textura como um ponteiro cru (ImmediateTexture*) dentro da
// lista de desenho e só o dereferencia no fim do quadro, quando monta o ImmediateDraw. Quem cria texturas
// (ícones de conquistas, imagens do Guide) precisa de (a) um dono único, (b) um limite de memória, e (c)
// uma regra segura para destruir sem deixar o ImGui com ponteiro pendurado. Este registro cobre os três,
// sem depender do runtime do SDK: a textura é criada por uma Factory injetada (em produção chama
// ImmediateDrawer::CreateTexture; nos testes cria uma textura falsa).
//
// ----------------------------------------------------------------------------------------------------
// O que o SDK faz ao destruir texturas (verificado em rexglue-sdk, resumo):
//   - src/ui/d3d12/d3d12_immediate_drawer.cpp:593-608 (OnImmediateTextureDestroyed): destruir uma
//     D3D12ImmediateTexture NÃO exige GPU ociosa. O recurso D3D12 vai para textures_deleted_ junto com o
//     índice da última submissão que o usou e só é liberado no próximo Begin() (linhas 331-341), depois
//     que essa submissão completou. Textura criada e ainda não desenhada fica a salvo porque o upload
//     pendente guarda uma referência ao recurso (linhas 276-281).
//   - MAS o objeto C++ é dereferenciado durante o desenho: imgui_drawer.cpp:439 converte
//     cmd.GetTexID() em ImmediateTexture* e d3d12_immediate_drawer.cpp:472-483 chama texture->resource() e
//     SetLastUsageSubmissionIndex(). Destruir o objeto antes do RenderDrawLists do quadro = uso após
//     liberação na CPU, mesmo que a GPU esteja segura.
//   - O destrutor da textura mexe em textures_ e textures_deleted_ do drawer sem trava
//     (d3d12_immediate_drawer.cpp:593-607; membros em include/rex/ui/d3d12/d3d12_immediate_drawer.h:121,
//     140), assim como CreateTexture (linhas 309-313). Logo criar e destruir texturas só é seguro na
//     thread de UI, a mesma que chama Begin()/Draw()/End().
//   - ~D3D12ImmediateDrawer (linhas 53-68) espera textures_ vazio (assert na 63). Texturas que
//     sobrevivem ao drawer viram "zumbis" inofensivos (OnImmediateDrawerDestroyed, linhas 47-51), mas o
//     certo é destruir o registro ANTES do drawer.
//
// Regra adotada por este registro: Release/despejo só TIRAM a textura da tabela (o handle fica inválido na
// hora). O objeto só é destruído em CollectGarbage(), que o dono chama na thread de UI FORA do desenho
// (depois de EndFrame()). Se for chamada entre BeginFrame() e EndFrame() ela não faz nada.
//
// ----------------------------------------------------------------------------------------------------
// Quadros e LRU
//   - BeginFrame()/EndFrame() delimitam o desenho de um quadro (da montagem do ImGui até o fim do
//     RenderDrawLists). Dentro do quadro, toda textura criada ou obtida com Get() fica PROTEGIDA: o
//     orçamento nunca a despeja naquele quadro. Isso evita que um ícone mostrado no começo do quadro
//     desapareça no fim e evita "bate e volta" (despejar e recriar a cada quadro). O orçamento é, portanto,
//     um limite flexível: o conjunto de texturas de UM quadro pode ultrapassá-lo; o excesso é despejado
//     (da menos usada para a mais usada) assim que um Create() acontecer num quadro em que elas não foram
//     usadas.
//   - Fora de um quadro nada é protegido (nenhum desenho em andamento): é LRU puro.
//   - O despejo só ocorre dentro de Create(); Get() e Release() nunca despejam outras texturas.
//
// Garantias:
//   - Todos os métodos são thread-safe quanto ao estado do registro (mutex). A Factory é chamada FORA da
//     trava; para o D3D12 real, Create()/CollectGarbage()/destrutor devem rodar na thread de UI (ver acima).
//   - Create() nunca declara sucesso falso: argumentos inválidos, Factory vazia, Factory que lança ou que
//     devolve nullptr, textura maior que o orçamento inteiro ou tabela cheia = std::nullopt e Stats.failed
//     incrementado. Nada vaza: uma textura criada que não entra na tabela é destruída ali mesmo (ela nunca
//     foi entregue a ninguém).
//   - Handle de textura liberada, despejada ou de outra geração: Get() devolve nullptr, Release() false.
//   - O ponteiro devolvido por Get() vale até o próximo CollectGarbage() depois que a textura sair da
//     tabela (ou até o destrutor); dentro do quadro ele nunca é invalidado.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <vector>

#include <rex/ui/immediate_drawer.h>

#include "graphics/image_decode.h"

namespace banjotooie::rexliveless {

// Identificador opaco de uma textura do registro. id = posição na tabela + 1 (0 = nenhum); generation muda
// a cada vez que a posição é liberada, de modo que um handle antigo nunca enxerga a textura nova que
// reaproveitou a posição.
struct TextureHandle {
  uint32_t id = 0;
  uint32_t generation = 0;

  bool valid() const { return id != 0 && generation != 0; }
  friend bool operator==(const TextureHandle&, const TextureHandle&) = default;
};

class TextureRegistry {
 public:
  // Cria a textura a partir de pixels RGBA8 (w * h * 4 bytes, linhas de cima para baixo). Pode lançar ou
  // devolver nullptr; o registro trata os dois como falha.
  using Factory = std::function<std::unique_ptr<rex::ui::ImmediateTexture>(uint32_t w, uint32_t h,
                                                                           const uint8_t* rgba)>;

  // Orçamento padrão: 64 MiB de pixels RGBA (soma de largura * altura * 4 das texturas vivas).
  static constexpr size_t kDefaultBudgetBytes = size_t{64} * 1024 * 1024;
  // Máximo de posições na tabela (vivas + aguardando CollectGarbage). Acima disso Create() falha.
  static constexpr uint32_t kMaxSlots = 1u << 16;

  struct Stats {
    uint64_t created = 0;    // Create() que deu certo
    uint64_t released = 0;   // Release()/ReleaseAll() que tiraram uma textura viva
    uint64_t evicted = 0;    // tiradas pelo orçamento LRU
    uint64_t failed = 0;     // Create() recusados ou que falharam
    uint64_t live = 0;       // texturas vivas agora
    uint64_t live_bytes = 0; // bytes (w * h * 4) das vivas
    uint64_t pending_destroy = 0;  // fora da tabela, aguardando CollectGarbage()
    uint64_t destroyed = 0;        // objetos destruídos por CollectGarbage()
    // Invariante: created == released + evicted + live.
  };

  // budget_bytes == 0 = sem limite de bytes (só para testes/diagnóstico). Uma textura maior que o orçamento
  // inteiro nunca é criada (falha contada), em vez de despejar tudo e ainda assim estourar.
  explicit TextureRegistry(Factory factory, size_t budget_bytes = kDefaultBudgetBytes);
  // Destrói TODAS as texturas (vivas e aguardando coleta), mesmo dentro de um quadro: o dono só pode
  // destruir o registro quando nada mais desenha com elas. Destruir antes do ImmediateDrawer.
  ~TextureRegistry();
  TextureRegistry(const TextureRegistry&) = delete;
  TextureRegistry& operator=(const TextureRegistry&) = delete;

  // Valida (0 < w,h <= kMaxImageDimension, rgba não nulo), chama a Factory e registra. A textura nova conta
  // como usada no quadro atual. Pode despejar texturas antigas para caber no orçamento.
  std::optional<TextureHandle> Create(uint32_t w, uint32_t h, const uint8_t* rgba);
  // Igual, a partir de uma imagem decodificada (recusa se rgba.size() != width * height * 4).
  std::optional<TextureHandle> Create(const DecodedImage& image);

  // Textura do handle, ou nullptr se o handle for nulo, antigo, liberado, despejado ou de outra geração.
  // Marca a textura como usada agora (LRU) e, dentro de um quadro, como protegida neste quadro.
  rex::ui::ImmediateTexture* Get(TextureHandle handle);

  // Tira a textura da tabela (o objeto só é destruído em CollectGarbage()). false = handle inválido/antigo.
  bool Release(TextureHandle handle);
  // Tira todas as texturas vivas da tabela (também só destrói em CollectGarbage()). Todos os handles
  // existentes ficam inválidos.
  void ReleaseAll();

  // Delimitam o desenho de um quadro (ver topo). BeginFrame() dentro de um quadro aberto inicia outro;
  // EndFrame() sem BeginFrame() não faz nada. Um quadro por vez (thread de UI).
  void BeginFrame();
  void EndFrame();
  bool in_frame() const;
  uint64_t frame_index() const;  // número do quadro atual (ou do último, se fora de quadro)

  // Destrói de fato as texturas que saíram da tabela. Chamar na thread de UI, FORA do desenho. Dentro de um
  // quadro não faz nada e devolve 0. Devolve quantos objetos destruiu.
  size_t CollectGarbage();

  Stats stats() const;

 private:
  static constexpr uint32_t kNil = 0xFFFFFFFFu;

  enum class State : uint8_t { kFree, kLive, kGarbage };

  struct Slot {
    uint32_t generation = 1;
    State state = State::kFree;
    uint64_t bytes = 0;
    uint64_t last_use_frame = 0;
    // kLive: vizinhos na lista LRU (prev = mais recente). kFree/kGarbage: next encadeia a lista própria.
    uint32_t prev = kNil;
    uint32_t next = kNil;
    std::unique_ptr<rex::ui::ImmediateTexture> texture;
  };

  // Os métodos *Locked exigem mutex_ travado.
  uint32_t LiveIndexLocked(TextureHandle handle) const;
  void LruUnlinkLocked(uint32_t index);
  void LruPushFrontLocked(uint32_t index);
  void TouchLocked(uint32_t index);
  bool ProtectedLocked(const Slot& slot) const;
  void RetireLocked(uint32_t index, bool evicted);
  void EnforceBudgetLocked();
  void CountFailure();

  const Factory factory_;
  const uint64_t budget_bytes_;

  mutable std::mutex mutex_;
  std::vector<Slot> slots_;
  uint32_t lru_head_ = kNil;      // mais recente
  uint32_t lru_tail_ = kNil;      // menos recente
  uint32_t free_head_ = kNil;     // posições livres (LIFO)
  uint32_t garbage_head_ = kNil;  // fora da tabela, aguardando CollectGarbage()
  uint64_t live_count_ = 0;
  uint64_t live_bytes_ = 0;
  uint64_t garbage_count_ = 0;
  uint64_t inflight_ = 0;  // sendo destruídas por um CollectGarbage() em andamento (fora da trava)
  uint64_t frame_ = 0;
  bool in_frame_ = false;
  Stats stats_;
};

// BeginFrame() no construtor, EndFrame() no destrutor.
class TextureFrameScope {
 public:
  explicit TextureFrameScope(TextureRegistry& registry) : registry_(registry) {
    registry_.BeginFrame();
  }
  ~TextureFrameScope() { registry_.EndFrame(); }
  TextureFrameScope(const TextureFrameScope&) = delete;
  TextureFrameScope& operator=(const TextureFrameScope&) = delete;

 private:
  TextureRegistry& registry_;
};

}  // namespace banjotooie::rexliveless
