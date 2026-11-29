// Testes da camada gráfica do RexLiveless (Missão 02): registro de texturas (graphics/texture_registry.h),
// decodificação de imagens (graphics/image_decode.h) e o cache de ícones de conquistas
// (glue/achievement_icon_cache_adapter.cpp). Compilado com compat_include.
//
// As texturas são falsas (subclasse de rex::ui::ImmediateTexture que conta construções e destruições). Não
// há subclasse de ImmediateDrawer: o vtable dele referencia funções não-inline do SDK e o executável de
// testes não linka o runtime. Por isso o caminho POSITIVO do cache de ícones (drawer real criando a
// textura) fica para a verificação integrada no jogo; aqui só se testam os caminhos sem drawer.
//
// Nenhum caso grava arquivo: tudo é montado em memória.
#include <rex/ui/overlay/achievement_icon_cache.h>

#include <array>
#include <atomic>
#include <cstring>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <thread>
#include <vector>

#include "core/achievement_bus.h"
#include "graphics/image_decode.h"
#include "graphics/texture_registry.h"
#include "mini_test.h"

namespace brl = banjotooie::rexliveless;

namespace {

// ---------------------------------------------------------------------------------------------------
// Textura falsa

struct Counters {
  std::atomic<uint64_t> constructed{0};
  std::atomic<uint64_t> destroyed{0};
};

class FakeTexture final : public rex::ui::ImmediateTexture {
 public:
  FakeTexture(uint32_t w, uint32_t h, Counters* counters, const uint8_t* rgba)
      : rex::ui::ImmediateTexture(w, h), counters_(counters) {
    std::memcpy(first_pixel.data(), rgba, first_pixel.size());  // w, h >= 1: há ao menos 4 bytes
    ++counters_->constructed;
  }
  ~FakeTexture() override { ++counters_->destroyed; }

  std::array<uint8_t, 4> first_pixel{};

 private:
  Counters* counters_;
};

brl::TextureRegistry::Factory CountingFactory(Counters& counters) {
  return [&counters](uint32_t w, uint32_t h, const uint8_t* rgba)
             -> std::unique_ptr<rex::ui::ImmediateTexture> {
    return std::make_unique<FakeTexture>(w, h, &counters, rgba);
  };
}

constexpr size_t kTexBytes = 2 * 2 * 4;  // textura 2x2 RGBA

std::vector<uint8_t> Rgba(uint32_t w, uint32_t h, uint8_t seed) {
  std::vector<uint8_t> px(size_t{w} * h * 4);
  for (size_t i = 0; i < px.size(); ++i) px[i] = static_cast<uint8_t>(seed + i);
  return px;
}

// ---------------------------------------------------------------------------------------------------
// BMP montado à mão (BITMAPFILEHEADER + BITMAPINFOHEADER)

void PutLe16(std::vector<uint8_t>& out, uint16_t v) {
  out.push_back(static_cast<uint8_t>(v & 0xFF));
  out.push_back(static_cast<uint8_t>(v >> 8));
}

void PutLe32(std::vector<uint8_t>& out, uint32_t v) {
  for (int i = 0; i < 4; ++i) out.push_back(static_cast<uint8_t>((v >> (8 * i)) & 0xFF));
}

// `pixels` já na ordem do arquivo: linhas de BAIXO para CIMA, cada linha preenchida até múltiplo de 4
// bytes. O cabeçalho declara o tamanho completo (width x height) mesmo que `pixels` seja menor, o que
// permite montar um arquivo truncado que anuncia dimensões enormes.
std::vector<uint8_t> MakeBmp(uint32_t width, uint32_t height, uint16_t bpp,
                             const std::vector<uint8_t>& pixels) {
  const uint64_t stride = ((uint64_t{width} * bpp + 31) / 32) * 4;
  const uint64_t claimed = stride * height;
  std::vector<uint8_t> f;
  f.push_back('B');
  f.push_back('M');
  PutLe32(f, static_cast<uint32_t>(54 + claimed));  // tamanho do arquivo
  PutLe32(f, 0);                                    // reservados
  PutLe32(f, 54);                                   // deslocamento dos pixels
  PutLe32(f, 40);                                   // BITMAPINFOHEADER
  PutLe32(f, width);
  PutLe32(f, height);  // positivo = de baixo para cima
  PutLe16(f, 1);       // planos
  PutLe16(f, bpp);
  PutLe32(f, 0);  // BI_RGB
  PutLe32(f, static_cast<uint32_t>(claimed));
  PutLe32(f, 2835);
  PutLe32(f, 2835);
  PutLe32(f, 0);  // cores usadas
  PutLe32(f, 0);  // cores importantes
  f.insert(f.end(), pixels.begin(), pixels.end());
  return f;
}

// BMP 24 bits 2x2. De cima para baixo, RGB: (255,0,0) (0,255,0) / (0,0,255) (10,20,30).
std::vector<uint8_t> MakeBmp24() {
  return MakeBmp(2, 2, 24,
                 {
                     // linha de baixo (primeira do arquivo), em BGR + 2 bytes de preenchimento
                     0xFF, 0x00, 0x00, 0x1E, 0x14, 0x0A, 0x00, 0x00,
                     // linha de cima, em BGR + preenchimento
                     0x00, 0x00, 0xFF, 0x00, 0xFF, 0x00, 0x00, 0x00,
                 });
}

// BMP 32 bits (BI_RGB) 2x2. De cima para baixo, RGBA: (1,2,3,255) (200,100,50,255) /
// (0,0,0,255) (255,255,255,0x80). Bytes de cada pixel no arquivo: B, G, R, A.
std::vector<uint8_t> MakeBmp32() {
  return MakeBmp(2, 2, 32,
                 {
                     // linha de baixo
                     0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0x80,
                     // linha de cima
                     0x03, 0x02, 0x01, 0xFF, 0x32, 0x64, 0xC8, 0xFF,
                 });
}

// BMP 24 bits completo (dados válidos) de w x h com um degradê.
std::vector<uint8_t> MakeFullBmp24(uint32_t w, uint32_t h) {
  const size_t stride = ((size_t{w} * 24 + 31) / 32) * 4;
  std::vector<uint8_t> px(stride * h);
  for (size_t i = 0; i < px.size(); ++i) px[i] = static_cast<uint8_t>(i * 7);
  return MakeBmp(w, h, 24, px);
}

}  // namespace

// ===================================================================================================
// Registro de texturas

TEST("graficos: criar, obter e liberar uma textura") {
  Counters c;
  brl::TextureRegistry r(CountingFactory(c));
  const auto px = Rgba(2, 2, 10);

  const auto h = r.Create(2, 2, px.data());
  CHECK(h.has_value());
  CHECK(h->valid());

  rex::ui::ImmediateTexture* tex = r.Get(*h);
  CHECK(tex != nullptr);
  CHECK_EQ(tex->width, 2u);
  CHECK_EQ(tex->height, 2u);
  // A fábrica recebeu os pixels do chamador.
  const auto* fake = static_cast<FakeTexture*>(tex);
  CHECK_EQ(fake->first_pixel[0], px[0]);
  CHECK_EQ(fake->first_pixel[3], px[3]);

  auto s = r.stats();
  CHECK_EQ(s.created, 1u);
  CHECK_EQ(s.live, 1u);
  CHECK_EQ(s.live_bytes, uint64_t{kTexBytes});

  CHECK(r.Release(*h));
  CHECK(r.Get(*h) == nullptr);
  CHECK(!r.Release(*h));  // segunda liberação do mesmo handle: recusada
  s = r.stats();
  CHECK_EQ(s.released, 1u);
  CHECK_EQ(s.live, 0u);
  CHECK_EQ(s.live_bytes, 0u);
  CHECK_EQ(s.pending_destroy, 1u);
  CHECK_EQ(c.destroyed.load(), 0u);  // só sai da tabela; a destruição fica para CollectGarbage

  // Handle nulo nunca resolve.
  CHECK(!brl::TextureHandle{}.valid());
  CHECK(r.Get(brl::TextureHandle{}) == nullptr);
  CHECK(!r.Release(brl::TextureHandle{}));
}

TEST("graficos: handle obsoleto apos Release e apos ReleaseAll (geracao muda)") {
  Counters c;
  brl::TextureRegistry r(CountingFactory(c));
  const auto px = Rgba(2, 2, 0);

  const auto h1 = r.Create(2, 2, px.data());
  CHECK(h1.has_value());
  CHECK(r.Release(*h1));
  CHECK_EQ(r.CollectGarbage(), 1u);  // a posição só é reaproveitada depois da coleta

  const auto h2 = r.Create(2, 2, px.data());
  CHECK(h2.has_value());
  CHECK(!(*h1 == *h2));
  CHECK_EQ(h2->id, h1->id);                  // mesma posição da tabela...
  CHECK(h2->generation != h1->generation);   // ...com geração nova
  CHECK(r.Get(*h1) == nullptr);              // handle antigo não enxerga a textura nova
  CHECK(!r.Release(*h1));
  CHECK(r.Get(*h2) != nullptr);

  // ReleaseAll invalida todos os handles existentes.
  const auto h3 = r.Create(2, 2, px.data());
  CHECK(h3.has_value());
  r.ReleaseAll();
  CHECK(r.Get(*h2) == nullptr);
  CHECK(r.Get(*h3) == nullptr);
  CHECK_EQ(r.stats().live, 0u);
  CHECK_EQ(r.stats().released, 3u);  // h1 + h2 + h3
  CHECK_EQ(r.CollectGarbage(), 2u);

  const auto h4 = r.Create(2, 2, px.data());
  CHECK(h4.has_value());
  CHECK(!(*h4 == *h2) && !(*h4 == *h3));
  CHECK(r.Get(*h2) == nullptr);
  CHECK(r.Get(*h3) == nullptr);
  CHECK(r.Get(*h4) != nullptr);
}

TEST("graficos: dimensoes invalidas e rgba nulo sao recusados sem chamar a fabrica") {
  Counters c;
  brl::TextureRegistry r(CountingFactory(c));
  const auto px = Rgba(2, 2, 0);
  const auto big = Rgba(brl::kMaxImageDimension, 1, 0);

  CHECK(!r.Create(0, 2, px.data()).has_value());
  CHECK(!r.Create(2, 0, px.data()).has_value());
  CHECK(!r.Create(brl::kMaxImageDimension + 1, 1, big.data()).has_value());
  CHECK(!r.Create(1, brl::kMaxImageDimension + 1, big.data()).has_value());
  CHECK(!r.Create(0xFFFFFFFFu, 0xFFFFFFFFu, px.data()).has_value());
  CHECK(!r.Create(2, 2, nullptr).has_value());
  CHECK_EQ(c.constructed.load(), 0u);
  CHECK_EQ(r.stats().failed, 6u);
  CHECK_EQ(r.stats().created, 0u);

  // O limite é inclusivo.
  CHECK(r.Create(brl::kMaxImageDimension, 1, big.data()).has_value());

  // Create(DecodedImage): tamanho do buffer incoerente ou dimensões inválidas.
  brl::DecodedImage img;
  img.width = 2;
  img.height = 2;
  img.rgba.assign(15, 0);  // falta 1 byte
  CHECK(!r.Create(img).has_value());
  img.rgba.assign(17, 0);  // sobra 1 byte
  CHECK(!r.Create(img).has_value());
  img.width = 0;
  img.rgba.clear();
  CHECK(!r.Create(img).has_value());
  img.width = 0xFFFFFFFFu;  // não pode estourar o cálculo de width * height * 4
  img.height = 0xFFFFFFFFu;
  CHECK(!r.Create(img).has_value());
  CHECK_EQ(r.stats().failed, 10u);
  img.width = 2;
  img.height = 2;
  img.rgba = Rgba(2, 2, 3);
  CHECK(r.Create(img).has_value());
}

TEST("graficos: fabrica vazia, que devolve nullptr ou que lanca = falha contada sem vazar") {
  const auto px = Rgba(2, 2, 0);
  {
    // Fábrica vazia.
    brl::TextureRegistry r(brl::TextureRegistry::Factory{});
    CHECK(!r.Create(2, 2, px.data()).has_value());
    CHECK_EQ(r.stats().failed, 1u);
    CHECK_EQ(r.stats().live, 0u);
  }
  {
    // Devolve nullptr.
    std::atomic<int> calls{0};
    brl::TextureRegistry r([&](uint32_t, uint32_t, const uint8_t*)
                               -> std::unique_ptr<rex::ui::ImmediateTexture> {
      ++calls;
      return nullptr;
    });
    CHECK(!r.Create(2, 2, px.data()).has_value());
    CHECK_EQ(calls.load(), 1);
    CHECK_EQ(r.stats().failed, 1u);
    CHECK_EQ(r.stats().created, 0u);
    CHECK_EQ(r.stats().live, 0u);
    CHECK_EQ(r.stats().pending_destroy, 0u);
  }
  {
    // Cria o objeto e DEPOIS lança: o objeto não pode vazar.
    Counters c;
    brl::TextureRegistry r([&](uint32_t w, uint32_t h, const uint8_t* rgba)
                               -> std::unique_ptr<rex::ui::ImmediateTexture> {
      auto tex = std::make_unique<FakeTexture>(w, h, &c, rgba);
      throw std::runtime_error("falha simulada na GPU");
      return tex;
    });
    CHECK(!r.Create(2, 2, px.data()).has_value());
    CHECK_EQ(r.stats().failed, 1u);
    CHECK_EQ(r.stats().live, 0u);
    CHECK_EQ(c.constructed.load(), 1u);
    CHECK_EQ(c.destroyed.load(), 1u);
    // O registro continua utilizável depois da falha.
    CHECK(!r.Create(2, 2, px.data()).has_value());
    CHECK_EQ(r.stats().failed, 2u);
  }
  {
    // Textura maior que o orçamento inteiro: recusada antes de chamar a fábrica.
    Counters c;
    brl::TextureRegistry r(CountingFactory(c), kTexBytes - 1);
    CHECK(!r.Create(2, 2, px.data()).has_value());
    CHECK_EQ(r.stats().failed, 1u);
    CHECK_EQ(c.constructed.load(), 0u);
  }
}

TEST("graficos: LRU despeja a menos usada quando passa do orcamento") {
  Counters c;
  brl::TextureRegistry r(CountingFactory(c), 3 * kTexBytes);
  const auto px = Rgba(2, 2, 1);

  const auto a = r.Create(2, 2, px.data());
  const auto b = r.Create(2, 2, px.data());
  const auto cc = r.Create(2, 2, px.data());
  CHECK(a && b && cc);
  CHECK_EQ(r.stats().evicted, 0u);

  CHECK(r.Get(*a) != nullptr);  // A vira a mais recente; B passa a ser a menos usada

  const auto d = r.Create(2, 2, px.data());
  CHECK(d.has_value());
  CHECK(r.Get(*b) == nullptr);  // B foi despejada
  CHECK(r.Get(*a) != nullptr);
  CHECK(r.Get(*cc) != nullptr);
  CHECK(r.Get(*d) != nullptr);

  const auto s = r.stats();
  CHECK_EQ(s.created, 4u);
  CHECK_EQ(s.evicted, 1u);
  CHECK_EQ(s.released, 0u);
  CHECK_EQ(s.live, 3u);
  CHECK_EQ(s.live_bytes, uint64_t{3 * kTexBytes});
  CHECK_EQ(s.pending_destroy, 1u);
  CHECK_EQ(s.created, s.released + s.evicted + s.live);
  CHECK_EQ(c.destroyed.load(), 0u);

  CHECK_EQ(r.CollectGarbage(), 1u);
  CHECK_EQ(c.destroyed.load(), 1u);
  CHECK_EQ(c.constructed.load() - c.destroyed.load(), 3u);
}

TEST("graficos: LRU nao despeja textura usada no quadro atual") {
  Counters c;
  brl::TextureRegistry r(CountingFactory(c), 3 * kTexBytes);
  const auto px = Rgba(2, 2, 2);

  // Quadro 1: quatro texturas usadas passam do orçamento (3), mas nenhuma pode ser despejada.
  r.BeginFrame();
  const auto a = r.Create(2, 2, px.data());
  const auto b = r.Create(2, 2, px.data());
  const auto cc = r.Create(2, 2, px.data());
  const auto d = r.Create(2, 2, px.data());
  CHECK(a && b && cc && d);
  CHECK_EQ(r.stats().evicted, 0u);
  CHECK_EQ(r.stats().live, 4u);
  CHECK(r.stats().live_bytes > 3 * kTexBytes);  // o orçamento é flexível dentro de um quadro
  rex::ui::ImmediateTexture* a_ptr = r.Get(*a);
  CHECK(a_ptr != nullptr);
  CHECK(r.Get(*b) != nullptr);
  CHECK(r.Get(*cc) != nullptr);
  CHECK(r.Get(*d) != nullptr);
  r.EndFrame();

  // Quadro 2: só D é usada; ao criar E, as menos usadas e NÃO vistas neste quadro (A, depois B) são
  // despejadas até caber.
  r.BeginFrame();
  CHECK(r.Get(*d) != nullptr);
  const auto e = r.Create(2, 2, px.data());
  CHECK(e.has_value());
  CHECK_EQ(r.stats().evicted, 2u);
  CHECK_EQ(r.stats().live, 3u);
  CHECK(r.Get(*a) == nullptr);
  CHECK(r.Get(*b) == nullptr);
  CHECK(r.Get(*cc) != nullptr);
  CHECK(r.Get(*d) != nullptr);
  CHECK(r.Get(*e) != nullptr);

  // O ponteiro que o ImGui pode ter guardado de A continua válido até o fim do quadro.
  CHECK_EQ(c.destroyed.load(), 0u);
  CHECK_EQ(a_ptr->width, 2u);
  CHECK_EQ(r.CollectGarbage(), 0u);  // dentro do quadro: não destrói
  CHECK_EQ(c.destroyed.load(), 0u);
  CHECK_EQ(r.stats().pending_destroy, 2u);

  // Tudo o que está em uso no quadro 2 fica protegido, mesmo estourando o orçamento.
  const auto f = r.Create(2, 2, px.data());
  CHECK(f.has_value());
  CHECK_EQ(r.stats().evicted, 2u);  // C, D, E e F são todas do quadro 2
  CHECK_EQ(r.stats().live, 4u);
  r.EndFrame();

  CHECK_EQ(r.CollectGarbage(), 2u);
  CHECK_EQ(c.destroyed.load(), 2u);
  CHECK_EQ(r.stats().pending_destroy, 0u);
  CHECK_EQ(r.stats().destroyed, 2u);
}

TEST("graficos: CollectGarbage so destroi fora do quadro; escopo de quadro abre e fecha") {
  Counters c;
  brl::TextureRegistry r(CountingFactory(c));
  const auto px = Rgba(2, 2, 0);

  CHECK(!r.in_frame());
  CHECK_EQ(r.CollectGarbage(), 0u);  // nada a coletar

  const auto a = r.Create(2, 2, px.data());
  const auto b = r.Create(2, 2, px.data());
  CHECK(a && b);
  {
    brl::TextureFrameScope frame(r);
    CHECK(r.in_frame());
    CHECK_EQ(r.frame_index(), 1u);
    CHECK(r.Release(*a));
    CHECK_EQ(r.CollectGarbage(), 0u);
    CHECK_EQ(c.destroyed.load(), 0u);
    CHECK_EQ(r.stats().pending_destroy, 1u);
  }
  CHECK(!r.in_frame());
  CHECK_EQ(r.CollectGarbage(), 1u);
  CHECK_EQ(c.destroyed.load(), 1u);
  CHECK_EQ(r.CollectGarbage(), 0u);  // idempotente

  // Mais texturas que um lote de coleta (32): todas são destruídas.
  std::vector<brl::TextureHandle> handles;
  for (int i = 0; i < 100; ++i) {
    const auto h = r.Create(2, 2, px.data());
    CHECK(h.has_value());
    handles.push_back(*h);
  }
  r.ReleaseAll();
  CHECK_EQ(r.stats().live, 0u);
  for (const auto& h : handles) CHECK(r.Get(h) == nullptr);
  CHECK(r.Get(*b) == nullptr);
  CHECK_EQ(r.CollectGarbage(), 101u);  // as 100 + B
  CHECK_EQ(c.constructed.load(), 102u);
  CHECK_EQ(c.destroyed.load(), 102u);
  CHECK_EQ(r.stats().pending_destroy, 0u);
  CHECK_EQ(r.stats().destroyed, 102u);
}

TEST("graficos: destrutor libera tudo (vivas e aguardando coleta), mesmo dentro de um quadro") {
  const auto px = Rgba(2, 2, 0);
  Counters c;
  {
    brl::TextureRegistry r(CountingFactory(c));
    std::vector<brl::TextureHandle> hs;
    for (int i = 0; i < 5; ++i) {
      const auto h = r.Create(2, 2, px.data());
      CHECK(h.has_value());
      hs.push_back(*h);
    }
    CHECK(r.Release(hs[0]));
    CHECK(r.Release(hs[1]));
    CHECK_EQ(c.constructed.load(), 5u);
    CHECK_EQ(c.destroyed.load(), 0u);
  }
  CHECK_EQ(c.destroyed.load(), 5u);

  Counters c2;
  {
    brl::TextureRegistry r(CountingFactory(c2));
    r.BeginFrame();
    CHECK(r.Create(2, 2, px.data()).has_value());
    CHECK(r.Create(2, 2, px.data()).has_value());
    // destruído com o quadro ainda aberto
  }
  CHECK_EQ(c2.constructed.load(), 2u);
  CHECK_EQ(c2.destroyed.load(), 2u);
}

TEST("graficos: concorrencia com 4 threads criando, obtendo e liberando") {
  constexpr int kThreads = 4;
  constexpr int kIters = 400;
  constexpr size_t kBudgetTextures = 50;
  Counters c;
  brl::TextureRegistry r(CountingFactory(c), kBudgetTextures * kTexBytes);
  const auto px = Rgba(2, 2, 3);

  std::atomic<uint64_t> ok_creates{0};
  std::atomic<uint64_t> explicit_releases{0};
  std::atomic<uint64_t> bad_reads{0};
  std::vector<std::thread> threads;
  for (int t = 0; t < kThreads; ++t) {
    threads.emplace_back([&] {
      for (int i = 0; i < kIters; ++i) {
        const auto h = r.Create(2, 2, px.data());
        if (!h) continue;
        ++ok_creates;
        // Sem CollectGarbage concorrente, o objeto continua vivo mesmo se outra thread o despejar.
        if (const auto* tex = r.Get(*h)) {
          if (tex->width != 2 || tex->height != 2) ++bad_reads;
        }
        if (i % 2 == 0 && r.Release(*h)) ++explicit_releases;
      }
    });
  }
  for (auto& th : threads) th.join();

  const auto s = r.stats();
  CHECK_EQ(bad_reads.load(), 0u);
  CHECK_EQ(s.failed, 0u);
  CHECK_EQ(s.created, ok_creates.load());
  CHECK_EQ(s.created, uint64_t{kThreads * kIters});
  CHECK_EQ(s.released, explicit_releases.load());
  CHECK_EQ(s.created, s.released + s.evicted + s.live);  // contadores consistentes
  CHECK_EQ(s.live_bytes, s.live * kTexBytes);
  CHECK(s.live <= kBudgetTextures);
  CHECK(s.evicted > 0);
  CHECK_EQ(c.constructed.load(), s.created);
  CHECK_EQ(s.pending_destroy, s.released + s.evicted);
  CHECK_EQ(c.destroyed.load(), 0u);

  CHECK_EQ(r.CollectGarbage(), s.released + s.evicted);
  CHECK_EQ(c.destroyed.load(), s.released + s.evicted);

  r.ReleaseAll();
  r.CollectGarbage();
  CHECK_EQ(c.destroyed.load(), c.constructed.load());
  CHECK_EQ(r.stats().live, 0u);
  CHECK_EQ(r.stats().live_bytes, 0u);
  CHECK_EQ(r.stats().pending_destroy, 0u);
}

// ===================================================================================================
// Decodificação de imagens (WIC)

TEST("graficos: decodifica BMP 24 bits 2x2 (ordem dos canais e das linhas)") {
  const auto bmp = MakeBmp24();
  const auto img = brl::DecodeImageToRgba8(bmp.data(), bmp.size());
  CHECK(img.has_value());
  CHECK_EQ(img->width, 2u);
  CHECK_EQ(img->height, 2u);
  const std::vector<uint8_t> expected = {255, 0,   0,  255,   // (0,0) vermelho
                                         0,   255, 0,  255,   // (1,0) verde
                                         0,   0,   255, 255,  // (0,1) azul
                                         10,  20,  30, 255};  // (1,1)
  CHECK(img->rgba == expected);

  // A sobrecarga com span dá o mesmo resultado.
  const auto again = brl::DecodeImageToRgba8(std::span<const uint8_t>(bmp));
  CHECK(again.has_value());
  CHECK(again->rgba == expected);
}

TEST("graficos: decodifica BMP 32 bits 2x2 (canais exatos; alfa preservado ou opaco)") {
  const auto bmp = MakeBmp32();
  const auto img = brl::DecodeImageToRgba8(bmp.data(), bmp.size());
  CHECK(img.has_value());
  CHECK_EQ(img->width, 2u);
  CHECK_EQ(img->height, 2u);
  CHECK_EQ(img->rgba.size(), size_t{16});
  const std::vector<uint8_t> expected_rgb_and_opaque = {1,   2,   3,   255,  //
                                                        200, 100, 50,  255,  //
                                                        0,   0,   0,   255,  //
                                                        255, 255, 255};
  for (size_t i = 0; i < expected_rgb_and_opaque.size(); ++i) {
    CHECK_EQ(int{img->rgba[i]}, int{expected_rgb_and_opaque[i]});
  }
  // O alfa 0x80 do último pixel: o WIC trata BMP de 32 bits BI_RGB como BGRA (preserva 0x80) ou como BGR
  // sem alfa (opaco, 0xFF), conforme a versão do Windows. Os dois são aceitáveis; qualquer outro valor
  // indica troca de canais.
  const int a = img->rgba[15];
  CHECK(a == 0x80 || a == 0xFF);
}

TEST("graficos: decodificacao recusa buffer vazio, lixo, assinaturas soltas e formato nao suportado") {
  // Nulo e vazio.
  CHECK(!brl::DecodeImageToRgba8(nullptr, 0).has_value());
  CHECK(!brl::DecodeImageToRgba8(nullptr, 16).has_value());
  const uint8_t one = 0;
  CHECK(!brl::DecodeImageToRgba8(&one, 0).has_value());
  CHECK(!brl::DecodeImageToRgba8(std::span<const uint8_t>()).has_value());

  // Lixo determinístico.
  std::vector<uint8_t> junk(256);
  uint32_t state = 0x12345678u;
  for (auto& b : junk) {
    state = state * 1664525u + 1013904223u;
    b = static_cast<uint8_t>(state >> 24);
  }
  CHECK(!brl::DecodeImageToRgba8(junk.data(), junk.size()).has_value());

  // Assinaturas sem conteúdo: "BM", assinatura PNG e cabeçalho JPEG (SOI) sozinhos.
  const std::vector<uint8_t> bm = {'B', 'M'};
  const std::vector<uint8_t> png = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
  const std::vector<uint8_t> jpg = {0xFF, 0xD8, 0xFF, 0xE0};
  CHECK(!brl::DecodeImageToRgba8(bm.data(), bm.size()).has_value());
  CHECK(!brl::DecodeImageToRgba8(png.data(), png.size()).has_value());
  CHECK(!brl::DecodeImageToRgba8(jpg.data(), jpg.size()).has_value());

  // Formato fora de PNG/JPEG/BMP (GIF 1x1 mínimo) é recusado mesmo sendo um arquivo bem formado.
  const std::vector<uint8_t> gif = {0x47, 0x49, 0x46, 0x38, 0x39, 0x61, 0x01, 0x00, 0x01, 0x00, 0x80,
                                    0x00, 0x00, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x21, 0xF9, 0x04,
                                    0x01, 0x00, 0x00, 0x00, 0x00, 0x2C, 0x00, 0x00, 0x00, 0x00, 0x01,
                                    0x00, 0x01, 0x00, 0x00, 0x02, 0x02, 0x44, 0x01, 0x00, 0x3B};
  CHECK(!brl::DecodeImageToRgba8(gif.data(), gif.size()).has_value());
}

TEST("graficos: BMP com 5000x5000 no cabecalho e recusado antes de alocar pixels") {
  // Cabeçalho anuncia 5000x5000 (75 MB de pixels) mas o arquivo tem só 16 bytes de dados: o tamanho
  // é lido e recusado antes de qualquer alocação (image_decode.cpp checa kMaxImageDimension antes de
  // converter e de redimensionar o vetor de pixels).
  const auto bmp = MakeBmp(5000, 5000, 24, std::vector<uint8_t>(16, 0x55));
  CHECK_EQ(bmp.size(), size_t{54 + 16});
  CHECK(!brl::DecodeImageToRgba8(bmp.data(), bmp.size()).has_value());
  const auto wide = MakeBmp(100000, 1, 24, std::vector<uint8_t>(16, 0x55));
  CHECK(!brl::DecodeImageToRgba8(wide.data(), wide.size()).has_value());
}

TEST("graficos: limite de dimensao do decodificador e exato (4096 passa, 4097 nao)") {
  // Arquivos COMPLETOS e válidos: só o limite de dimensões decide.
  const auto ok = MakeFullBmp24(brl::kMaxImageDimension, 1);
  const auto img = brl::DecodeImageToRgba8(ok.data(), ok.size());
  CHECK(img.has_value());
  CHECK_EQ(img->width, brl::kMaxImageDimension);
  CHECK_EQ(img->height, 1u);
  CHECK_EQ(img->rgba.size(), size_t{brl::kMaxImageDimension} * 4);

  const auto too_wide = MakeFullBmp24(brl::kMaxImageDimension + 1, 1);
  CHECK(!brl::DecodeImageToRgba8(too_wide.data(), too_wide.size()).has_value());
  const auto too_tall = MakeFullBmp24(1, brl::kMaxImageDimension + 1);
  CHECK(!brl::DecodeImageToRgba8(too_tall.data(), too_tall.size()).has_value());
}

TEST("graficos: limite menor pedido (icones 1024) e assinatura conferida antes do WIC") {
  const auto ok = MakeFullBmp24(1024, 1);
  CHECK(brl::DecodeImageToRgba8(ok.data(), ok.size(), 1024).has_value());
  const auto big = MakeFullBmp24(1025, 1);
  CHECK(!brl::DecodeImageToRgba8(big.data(), big.size(), 1024).has_value());
  CHECK(brl::DecodeImageToRgba8(big.data(), big.size()).has_value());  // sem limite menor: aceita
  // Mesmo BMP com a assinatura trocada ("XM"): recusado sem passar pelo WIC.
  auto bad = ok;
  bad[0] = 'X';
  CHECK(!brl::DecodeImageToRgba8(bad.data(), bad.size(), 1024).has_value());
}

TEST("graficos: imagem decodificada vira textura com os pixels certos") {
  Counters c;
  brl::TextureRegistry r(CountingFactory(c));
  const auto bmp = MakeBmp24();
  const auto img = brl::DecodeImageToRgba8(bmp.data(), bmp.size());
  CHECK(img.has_value());
  const auto h = r.Create(*img);
  CHECK(h.has_value());
  const auto* tex = static_cast<const FakeTexture*>(r.Get(*h));
  CHECK(tex != nullptr);
  CHECK_EQ(tex->width, 2u);
  CHECK_EQ(tex->height, 2u);
  CHECK_EQ(int{tex->first_pixel[0]}, 255);  // vermelho no canto superior esquerdo
  CHECK_EQ(int{tex->first_pixel[1]}, 0);
  CHECK_EQ(int{tex->first_pixel[2]}, 0);
  CHECK_EQ(int{tex->first_pixel[3]}, 255);
  CHECK_EQ(r.stats().live_bytes, uint64_t{kTexBytes});
}

// ===================================================================================================
// AchievementIconCache (caminhos sem drawer)

namespace {
// Instala um catálogo cuja função de imagem conta chamadas e o remove ao sair, mesmo se um CHECK lançar.
class ImageCatalogGuard {
 public:
  explicit ImageCatalogGuard(std::atomic<int>& calls) {
    brl::AchievementBus::Instance().SetCatalog(
        nullptr, [&calls](uint32_t) -> std::optional<std::vector<uint8_t>> {
          ++calls;
          return MakeBmp24();
        });
  }
  ~ImageCatalogGuard() { brl::AchievementBus::Instance().ClearCatalog(); }
  ImageCatalogGuard(const ImageCatalogGuard&) = delete;
  ImageCatalogGuard& operator=(const ImageCatalogGuard&) = delete;
};
}  // namespace

TEST("graficos: AchievementIconCache sem drawer devolve nullptr e nem consulta o barramento") {
  std::atomic<int> calls{0};
  const ImageCatalogGuard guard(calls);

  rex::ui::AchievementIconCache cache(nullptr, nullptr);
  rex::system::AchievementInfo info;
  info.id = 1;
  info.image_id = 5;
  CHECK(cache.GetIcon(info) == nullptr);
  CHECK(cache.GetIcon(info) == nullptr);  // repetido: continua nullptr, sem exceção
  CHECK_EQ(calls.load(), 0);
}

TEST("graficos: AchievementIconCache com image_id 0 devolve nullptr") {
  std::atomic<int> calls{0};
  const ImageCatalogGuard guard(calls);

  rex::ui::AchievementIconCache cache(nullptr, nullptr);
  rex::system::AchievementInfo info;
  info.id = 2;
  info.image_id = 0;
  CHECK(cache.GetIcon(info) == nullptr);
  CHECK_EQ(calls.load(), 0);
}
