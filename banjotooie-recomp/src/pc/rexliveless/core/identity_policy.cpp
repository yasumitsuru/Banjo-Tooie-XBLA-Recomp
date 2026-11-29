// Implementação das regras de identidade (contrato em identity_policy.h).
#include "core/identity_policy.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <bcrypt.h>

#include <cstdio>
#include <fstream>
#include <vector>

namespace banjotooie::rexliveless {

uint64_t IdentityPolicy::ContentXuid(const IdentitySnapshot& s) {
  // A conta online nunca entra aqui, de propósito: mudar a pasta do save = save "sumido".
  return IsValidXuid(s.local_xuid) ? s.local_xuid : kOfflineProfileXuid;
}

uint64_t IdentityPolicy::GuestXuidFor(uint32_t type_mask, const IdentitySnapshot& s) {
  const bool wants_online = (type_mask & kXuidTypeOnline) != 0;
  if (wants_online && s.online_signed_in && IsValidXuid(s.online_xuid)) return s.online_xuid;
  return ContentXuid(s);
}

CreatorDecision IdentityPolicy::CreatorOverride(bool original_resolved) {
  // Sem o original, is_creator ficaria com lixo da pilha do jogo: se for 0, o jogo oferece apagar o
  // save (PROFILE_XUID_SAVES.md §3, risco 1). Com o original, o port não troca nada: o jogo só olha o
  // sinal is_creator, e o XUID do criador continua o do perfil local (mais conservador que o upstream,
  // que troca o XUID do criador pelo online quando is_creator = 1).
  return original_resolved ? CreatorDecision::kKeepOriginal : CreatorDecision::kRefuse;
}

bool IdentityPolicy::ShouldNotifySigninChange(GameScreen screen) {
  return screen == GameScreen::kTitle || screen == GameScreen::kMenu;
}

bool IdentityPolicy::IsSafeContentName(std::string_view name) {
  if (name.empty() || name.size() > 42) return false;
  if (name == "." || name.find("..") != std::string_view::npos) return false;
  for (const char c : name) {
    const auto u = static_cast<unsigned char>(c);
    if (u < 0x20 || u > 0x7E) return false;
    if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' ||
        c == '>' || c == '|') {
      return false;
    }
  }
  return true;
}

bool IdentityPolicy::IsValidXuid(uint64_t xuid) { return xuid != 0 && xuid != ~0ull; }

std::string IdentityPolicy::XuidFolderName(uint64_t xuid) {
  char buf[17];
  std::snprintf(buf, sizeof(buf), "%016llX", static_cast<unsigned long long>(xuid));
  return buf;
}

std::optional<std::filesystem::path> IdentityPolicy::SaveRoot(
    const std::filesystem::path& user_data_root, uint64_t xuid) {
  if (!IsValidXuid(xuid)) return std::nullopt;
  char title[9];
  char type[9];
  std::snprintf(title, sizeof(title), "%08X", kBanjoTitleId);
  std::snprintf(type, sizeof(type), "%08X", kSavedGameContentType);
  return user_data_root / XuidFolderName(xuid) / title / type;
}

std::optional<std::string> Sha256File(const std::filesystem::path& file) {
  std::ifstream in(file, std::ios::binary);
  if (!in) return std::nullopt;
  BCRYPT_ALG_HANDLE alg = nullptr;
  if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0) {
    return std::nullopt;
  }
  BCRYPT_HASH_HANDLE hash = nullptr;
  std::optional<std::string> result;
  if (BCryptCreateHash(alg, &hash, nullptr, 0, nullptr, 0, 0) == 0) {
    std::vector<char> buf(1 << 16);
    bool ok = true;
    while (ok && in) {
      in.read(buf.data(), static_cast<std::streamsize>(buf.size()));
      const auto n = in.gcount();
      if (n > 0 && BCryptHashData(hash, reinterpret_cast<PUCHAR>(buf.data()),
                                  static_cast<ULONG>(n), 0) != 0) {
        ok = false;
      }
    }
    if (ok && !in.bad()) {
      UCHAR digest[32];
      if (BCryptFinishHash(hash, digest, sizeof(digest), 0) == 0) {
        std::string hex;
        hex.reserve(64);
        static constexpr char kHex[] = "0123456789abcdef";
        for (const UCHAR b : digest) {
          hex += kHex[b >> 4];
          hex += kHex[b & 15];
        }
        result = std::move(hex);
      }
    }
    BCryptDestroyHash(hash);
  }
  BCryptCloseAlgorithmProvider(alg, 0);
  return result;
}

std::optional<std::map<std::string, std::string>> HashTree(const std::filesystem::path& dir) {
  std::error_code ec;
  if (!std::filesystem::is_directory(dir, ec)) return std::nullopt;
  std::map<std::string, std::string> out;
  for (std::filesystem::recursive_directory_iterator it(dir, ec), end; !ec && it != end;
       it.increment(ec)) {
    if (!it->is_regular_file(ec)) continue;
    auto h = Sha256File(it->path());
    if (!h) return std::nullopt;
    out[std::filesystem::relative(it->path(), dir, ec).generic_string()] = *h;
  }
  if (ec) return std::nullopt;
  return out;
}

}  // namespace banjotooie::rexliveless
