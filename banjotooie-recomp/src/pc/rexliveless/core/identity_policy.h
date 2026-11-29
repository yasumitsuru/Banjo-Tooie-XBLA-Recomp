// Contratos de identidade, perfil e XUID que preservam os saves (Missão 02 do plano RexLiveless;
// código próprio). Base: docs/rexliveless/PROFILE_XUID_SAVES.md (Missão 00B).
//
// Fatos (00B): o save fica em <dados>/B13EBABEBABEBABE/58410955/00000001/<nome>/; o jogo só abre um save
// se XamContentGetCreator escrever is_creator != 0 (sub_822E9470) e, se não, oferece APAGAR o save
// (sub_822E8C20 → XamContentDelete). O runtime do SDK sempre escreve is_creator = 1 para save existente
// (rexglue-sdk/src/kernel/xam/xam_content.cpp:293-320). O RexLiveless troca XUIDs pelo da conta online.
//
// Regras deste módulo (puras: nenhuma escrita em disco, nenhuma chamada ao SDK):
//   1. O XUID dos dados (pasta do save, conteúdo) é SEMPRE o do perfil local do runtime; nunca o online.
//   2. O XUID online só pode ser devolvido ao jogo quando ele pede explicitamente o tipo online.
//   3. is_creator nunca é decidido pela camada de compatibilidade: vem do original do runtime. Sem o
//      original resolvido, a substituição não pode ser instalada (decisão kRefuse).
//   4. Troca de login com o jogo em andamento não é anunciada ao jogo (fica para a tela de título).
//   5. Nomes de conteúdo e XUIDs que gerariam caminhos perigosos são recusados.
#pragma once

#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace banjotooie::rexliveless {

// XUID do perfil offline do runtime do port (rexglue-sdk, user_profile: 0xB13EBABEBABEBABE).
inline constexpr uint64_t kOfflineProfileXuid = 0xB13EBABEBABEBABEull;
inline constexpr uint32_t kBanjoTitleId = 0x58410955;
inline constexpr uint32_t kSavedGameContentType = 0x00000001;
// Bits de tipo de XamUserGetXUID(user, type_mask, ...). O SDK do port não define as constantes; os
// valores são os do RexLiveless (src/account_info.h:35: X_USER_XUID_ONLINE = 0x02).
inline constexpr uint32_t kXuidTypeOffline = 0x01;
inline constexpr uint32_t kXuidTypeOnline = 0x02;

struct IdentitySnapshot {
  uint64_t local_xuid = kOfflineProfileXuid;  // perfil do runtime (dono dos saves)
  bool online_signed_in = false;              // conta online ativa (RexLiveless)
  uint64_t online_xuid = 0;                   // só vale com online_signed_in
};

enum class GameScreen { kTitle, kMenu, kGameplay, kUnknown };

enum class CreatorDecision {
  kKeepOriginal,  // usar exatamente o que o original do runtime escreveu (is_creator e XUID)
  kRefuse,        // original indisponível: a substituição NÃO pode ser instalada
};

class IdentityPolicy {
 public:
  // Regra 1. XUID 0 (inválido) cai no perfil offline.
  static uint64_t ContentXuid(const IdentitySnapshot& s);

  // Regra 2: o XUID que XamUserGetXUID deve devolver ao jogador 0 para `type_mask`.
  static uint64_t GuestXuidFor(uint32_t type_mask, const IdentitySnapshot& s);

  // Regra 3: resposta de XamContentGetCreator. `original_resolved` = o __imp__ original foi achado.
  static CreatorDecision CreatorOverride(bool original_resolved);

  // Regra 4.
  static bool ShouldNotifySigninChange(GameScreen screen);

  // Regra 5. Nome de conteúdo seguro: 1..42 caracteres ASCII imprimíveis, sem separadores, sem ':',
  // sem ".." e sem ser "." (XCONTENT_DATA.file_name tem 42 bytes).
  static bool IsSafeContentName(std::string_view name);
  static bool IsValidXuid(uint64_t xuid);

  // Pasta dos saves de um XUID: <raiz>/<XUID 16 hex maiúsculo>/58410955/00000001.
  // nullopt se o XUID for inválido.
  static std::optional<std::filesystem::path> SaveRoot(const std::filesystem::path& user_data_root,
                                                       uint64_t xuid);
  static std::string XuidFolderName(uint64_t xuid);
};

// SHA-256 de cada arquivo sob `dir` (caminho relativo com '/' → hex minúsculo). Só leitura. Usado para
// provar que saves (cópias isoladas) não mudaram. nullopt se a pasta não existir ou a leitura falhar.
std::optional<std::map<std::string, std::string>> HashTree(const std::filesystem::path& dir);
std::optional<std::string> Sha256File(const std::filesystem::path& file);

}  // namespace banjotooie::rexliveless
