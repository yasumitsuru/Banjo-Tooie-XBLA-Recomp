// Decodificação de imagens PNG/JPEG/BMP para RGBA8 (Missão 02 do plano RexLiveless; código próprio).
//
// Usa o WIC (Windows Imaging Component) sobre um buffer em memória. O cabeçalho não inclui nada do
// Windows: só tipos da biblioteca padrão, para poder ser usado nos testes e nos fontes do RexLiveless
// sem arrastar <windows.h>.
//
// Garantias:
//   - nunca lança exceção para fora (falha = std::nullopt);
//   - recusa buffer vazio/nulo, formato diferente de PNG/JPEG/BMP e imagens maiores que
//     kMaxImageDimension x kMaxImageDimension (a checagem acontece ANTES de qualquer alocação de pixels);
//   - COM é inicializado por chamada (MTA); se a thread já estiver em outro modo (RPC_E_CHANGED_MODE) o
//     COM existente é reaproveitado e não é desinicializado;
//   - pode ser chamada de qualquer thread.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace banjotooie::rexliveless {

// Lado máximo aceito (largura e altura), em pixels. 4096 x 4096 x 4 bytes = 64 MiB no pior caso.
inline constexpr uint32_t kMaxImageDimension = 4096;

// Imagem decodificada: pixels RGBA8 com alfa NÃO pré-multiplicado, linhas de cima para baixo, sem
// preenchimento entre linhas (stride = width * 4). rgba.size() == width * height * 4.
struct DecodedImage {
  uint32_t width = 0;
  uint32_t height = 0;
  std::vector<uint8_t> rgba;
};

// Decodifica PNG, JPEG ou BMP. Devolve std::nullopt se o buffer for nulo/vazio, o formato não for um dos
// três, os dados estiverem corrompidos, a imagem passar de kMaxImageDimension em qualquer lado ou faltar
// memória.
// `max_dimension` (1..kMaxImageDimension) restringe ainda mais o lado aceito, checado antes de
// decodificar (o cache de ícones usa 1024). A assinatura do arquivo (PNG, JPEG ou BMP) é conferida nos
// próprios bytes ANTES de qualquer codec do WIC ser instanciado.
std::optional<DecodedImage> DecodeImageToRgba8(const uint8_t* data, size_t size,
                                               uint32_t max_dimension = kMaxImageDimension) noexcept;

inline std::optional<DecodedImage> DecodeImageToRgba8(
    std::span<const uint8_t> bytes, uint32_t max_dimension = kMaxImageDimension) noexcept {
  return DecodeImageToRgba8(bytes.data(), bytes.size(), max_dimension);
}

}  // namespace banjotooie::rexliveless
