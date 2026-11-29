// Decodificação PNG/JPEG/BMP -> RGBA8 via WIC (Missão 02 do plano RexLiveless; código próprio).
// Contrato e limites em image_decode.h.
#include "graphics/image_decode.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <wincodec.h>
#include <wrl/client.h>

#include <cstring>
#include <limits>
#include <new>

namespace banjotooie::rexliveless {

namespace {

using Microsoft::WRL::ComPtr;

// Teto para o arquivo codificado. Um PNG/JPEG/BMP legítimo de até 4096x4096 cabe com folga; acima disso
// é quase certamente lixo ou ataque, e o InitializeFromMemory do WIC só aceita DWORD de qualquer forma.
constexpr size_t kMaxEncodedBytes = size_t{256} * 1024 * 1024;

// COM por chamada. S_OK e S_FALSE (já inicializado com o mesmo modelo) exigem CoUninitialize; em
// RPC_E_CHANGED_MODE (a thread já está em outro modelo, p.ex. STA) o COM existente serve ao WIC e NÃO é
// desinicializado aqui, porque não fomos nós que o inicializamos.
class ComScope {
 public:
  ComScope() noexcept {
    const HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (SUCCEEDED(hr)) {
      owns_ = true;
      usable_ = true;
    } else if (hr == RPC_E_CHANGED_MODE) {
      usable_ = true;
    }
  }
  ~ComScope() {
    if (owns_) CoUninitialize();
  }
  ComScope(const ComScope&) = delete;
  ComScope& operator=(const ComScope&) = delete;

  bool usable() const noexcept { return usable_; }

 private:
  bool owns_ = false;
  bool usable_ = false;
};

// Só PNG, JPEG e BMP: reduz a superfície de ataque (GIF/TIFF/ICO/WMP/DDS e codecs de terceiros
// instalados no sistema ficam de fora).
bool IsSupportedContainer(const GUID& container) {
  return container == GUID_ContainerFormatPng || container == GUID_ContainerFormatJpeg ||
         container == GUID_ContainerFormatBmp;
}

// Todos os objetos COM vivem só dentro desta função, ou seja, são liberados antes do CoUninitialize do
// chamador.
// Assinatura nos bytes: PNG (89 50 4E 47 0D 0A 1A 0A), JPEG (FF D8 FF) ou BMP ("BM"). Feita antes do
// WIC para nenhum codec de terceiros instalado no sistema chegar a ser instanciado (revisão 05).
bool HasSupportedSignature(const uint8_t* d, size_t n) {
  static constexpr uint8_t kPng[] = {0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A};
  if (n >= sizeof(kPng) && std::memcmp(d, kPng, sizeof(kPng)) == 0) return true;
  if (n >= 3 && d[0] == 0xFF && d[1] == 0xD8 && d[2] == 0xFF) return true;
  if (n >= 2 && d[0] == 'B' && d[1] == 'M') return true;
  return false;
}

std::optional<DecodedImage> DecodeWithWic(const uint8_t* data, DWORD size, uint32_t max_dimension) {
  ComPtr<IWICImagingFactory> factory;
  if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                              IID_PPV_ARGS(&factory)))) {
    return std::nullopt;
  }

  ComPtr<IWICStream> stream;
  if (FAILED(factory->CreateStream(&stream))) return std::nullopt;
  // O parâmetro é BYTE* sem const por limitação da assinatura; o fluxo só é lido aqui.
  if (FAILED(stream->InitializeFromMemory(const_cast<BYTE*>(data), size))) return std::nullopt;

  ComPtr<IWICBitmapDecoder> decoder;
  if (FAILED(factory->CreateDecoderFromStream(stream.Get(), nullptr,
                                              WICDecodeMetadataCacheOnDemand, &decoder))) {
    return std::nullopt;
  }

  GUID container{};
  if (FAILED(decoder->GetContainerFormat(&container)) || !IsSupportedContainer(container)) {
    return std::nullopt;
  }

  ComPtr<IWICBitmapFrameDecode> frame;
  if (FAILED(decoder->GetFrame(0, &frame))) return std::nullopt;

  // Limite de dimensões checado antes de converter e de alocar os pixels.
  UINT width = 0;
  UINT height = 0;
  if (FAILED(frame->GetSize(&width, &height))) return std::nullopt;
  if (width == 0 || height == 0 || width > max_dimension || height > max_dimension) {
    return std::nullopt;
  }

  // GUID_WICPixelFormat32bppRGBA = RGBA com alfa direto (não pré-multiplicado). Formatos sem alfa
  // (JPEG, BMP 24 bits) saem com alfa 255.
  ComPtr<IWICFormatConverter> converter;
  if (FAILED(factory->CreateFormatConverter(&converter))) return std::nullopt;
  if (FAILED(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA,
                                   WICBitmapDitherTypeNone, nullptr, 0.0,
                                   WICBitmapPaletteTypeCustom))) {
    return std::nullopt;
  }

  DecodedImage image;
  image.width = width;
  image.height = height;
  const size_t stride = size_t{width} * 4;
  const size_t total = stride * height;  // <= 64 MiB graças ao limite acima
  image.rgba.resize(total);
  // CopyPixels com retângulo nulo = imagem inteira; saída de cima para baixo.
  if (FAILED(converter->CopyPixels(nullptr, static_cast<UINT>(stride), static_cast<UINT>(total),
                                   image.rgba.data()))) {
    return std::nullopt;
  }
  return image;
}

}  // namespace

std::optional<DecodedImage> DecodeImageToRgba8(const uint8_t* data, size_t size,
                                               uint32_t max_dimension) noexcept {
  if (data == nullptr || size == 0 || size > kMaxEncodedBytes ||
      size > std::numeric_limits<DWORD>::max()) {
    return std::nullopt;
  }
  if (max_dimension == 0 || max_dimension > kMaxImageDimension) max_dimension = kMaxImageDimension;
  if (!HasSupportedSignature(data, size)) return std::nullopt;
  try {
    const ComScope com;
    if (!com.usable()) return std::nullopt;
    return DecodeWithWic(data, static_cast<DWORD>(size), max_dimension);
  } catch (...) {
    // std::bad_alloc ou qualquer outra exceção: nunca vaza para quem chamou.
    return std::nullopt;
  }
}

}  // namespace banjotooie::rexliveless
