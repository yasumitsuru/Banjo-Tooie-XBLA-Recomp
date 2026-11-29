// Prelúdio de compatibilidade do port Banjo-Tooie (código próprio; Missão 02 do plano RexLiveless).
// Incluído à força (-include) SÓ nos fontes do RexLiveless (opção BANJOTOOIE_ENABLE_REXLIVELESS, ainda não
// disponível) e na compilação exploratória. Cobre diferenças de nome entre o SDK do port e o que o
// RexLiveless ded903c espera, sem mudar o SDK.
#pragma once

#include <cstddef>
#include <string_view>

#include <rex/string.h>
#include <rex/string/util.h>

namespace rex::string {

// O SDK do port chama esta função de util_copy_and_swap_truncating (rex/string/util.h); o RexLiveless usa
// o nome do SDK upstream. Mesmo comportamento: copia trocando a ordem dos bytes e trunca no tamanho.
inline size_t copy_and_swap_truncating(char16_t* dest, const std::u16string_view source,
                                       size_t dest_buffer_count) {
  return util_copy_and_swap_truncating(dest, source, dest_buffer_count);
}

}  // namespace rex::string
