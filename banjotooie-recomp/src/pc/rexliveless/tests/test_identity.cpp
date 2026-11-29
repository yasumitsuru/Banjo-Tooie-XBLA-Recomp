// Testes dos contratos de identidade/XUID (core/identity_policy.h) em CÓPIAS ISOLADAS de saves.
// Nunca toca a pasta pessoal (Documentos\My Games\...): cada cenário monta uma árvore de dados nova em
// minitest::FreshDir com uma cópia de um save do corpus do projeto (ou bytes sintéticos sem corpus).
#include <filesystem>
#include <fstream>
#include <random>
#include <vector>

#include "core/identity_policy.h"
#include "mini_test.h"

using namespace banjotooie::rexliveless;
namespace fs = std::filesystem;

namespace {

constexpr uint64_t kOnlineXuid = 0x0009000012345678ull;  // XUID online de faz de conta

// Monta <raiz>/B13EBABEBABEBABE/58410955/00000001/BanjoSave.bin/savegame.dat com uma cópia do corpus.
fs::path MakeIsolatedSave(const std::string& caso) {
  const fs::path root = minitest::FreshDir("identidade/" + caso) / "dados";
  const auto save_root = IdentityPolicy::SaveRoot(root, kOfflineProfileXuid);
  if (!save_root) minitest::Fail(__FILE__, __LINE__, "SaveRoot falhou");
  const fs::path dir = *save_root / "BanjoSave.bin";
  fs::create_directories(dir);
  const fs::path dst = dir / "savegame.dat";
  fs::path src;
  if (!minitest::CorpusDir().empty()) {
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(minitest::CorpusDir(), ec)) {
      if (e.is_regular_file() && e.path().extension() == ".dat") {
        src = e.path();
        break;
      }
    }
  }
  if (!src.empty()) {
    fs::copy_file(src, dst, fs::copy_options::overwrite_existing);  // origem só é lida
  } else {
    std::mt19937 rng(42);
    std::vector<char> bytes(64 * 1024);
    for (auto& b : bytes) b = static_cast<char>(rng());
    std::ofstream(dst, std::ios::binary).write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
  }
  return root;
}

IdentitySnapshot Offline() { return {}; }
IdentitySnapshot Online() { return {kOfflineProfileXuid, true, kOnlineXuid}; }

}  // namespace

TEST("identidade 1: sem conta, o save e achado no caminho de sempre") {
  const fs::path root = MakeIsolatedSave("c1");
  const auto before = HashTree(root);
  CHECK(before.has_value());
  const auto p = IdentityPolicy::SaveRoot(root, IdentityPolicy::ContentXuid(Offline()));
  CHECK(p.has_value());
  CHECK(fs::exists(*p / "BanjoSave.bin" / "savegame.dat"));
  CHECK_EQ(IdentityPolicy::XuidFolderName(IdentityPolicy::ContentXuid(Offline())),
           std::string("B13EBABEBABEBABE"));
  CHECK(HashTree(root) == before);
}

TEST("identidade 2: com conta online, a pasta do save NAO muda") {
  const fs::path root = MakeIsolatedSave("c2");
  const auto before = HashTree(root);
  CHECK_EQ(IdentityPolicy::ContentXuid(Online()), kOfflineProfileXuid);
  const auto p = IdentityPolicy::SaveRoot(root, IdentityPolicy::ContentXuid(Online()));
  CHECK(fs::exists(*p / "BanjoSave.bin" / "savegame.dat"));
  // A pasta do XUID online nunca é criada nem consultada para dados.
  CHECK(!fs::exists(root / IdentityPolicy::XuidFolderName(kOnlineXuid)));
  CHECK(HashTree(root) == before);
}

TEST("identidade 3: XamUserGetXUID so devolve o online quando o jogo pede o tipo online") {
  CHECK_EQ(IdentityPolicy::GuestXuidFor(kXuidTypeOffline, Online()), kOfflineProfileXuid);
  CHECK_EQ(IdentityPolicy::GuestXuidFor(kXuidTypeOnline, Online()), kOnlineXuid);
  CHECK_EQ(IdentityPolicy::GuestXuidFor(kXuidTypeOffline | kXuidTypeOnline, Online()), kOnlineXuid);
  CHECK_EQ(IdentityPolicy::GuestXuidFor(kXuidTypeOnline, Offline()), kOfflineProfileXuid);
  CHECK_EQ(IdentityPolicy::GuestXuidFor(0, Online()), kOfflineProfileXuid);
}

TEST("identidade 4: XamContentGetCreator mantem o original; sem original nao instala") {
  CHECK(IdentityPolicy::CreatorOverride(true) == CreatorDecision::kKeepOriginal);
  CHECK(IdentityPolicy::CreatorOverride(false) == CreatorDecision::kRefuse);
}

TEST("identidade 5: troca de login com o jogo em andamento nao e anunciada") {
  CHECK(!IdentityPolicy::ShouldNotifySigninChange(GameScreen::kGameplay));
  CHECK(!IdentityPolicy::ShouldNotifySigninChange(GameScreen::kUnknown));
  CHECK(IdentityPolicy::ShouldNotifySigninChange(GameScreen::kTitle));
  CHECK(IdentityPolicy::ShouldNotifySigninChange(GameScreen::kMenu));
}

TEST("identidade 6: logout volta ao perfil local sem mexer no save") {
  const fs::path root = MakeIsolatedSave("c6");
  const auto before = HashTree(root);
  IdentitySnapshot s = Online();
  CHECK_EQ(IdentityPolicy::GuestXuidFor(kXuidTypeOnline, s), kOnlineXuid);
  s.online_signed_in = false;  // logout
  CHECK_EQ(IdentityPolicy::GuestXuidFor(kXuidTypeOnline, s), kOfflineProfileXuid);
  CHECK_EQ(IdentityPolicy::ContentXuid(s), kOfflineProfileXuid);
  CHECK(fs::exists(*IdentityPolicy::SaveRoot(root, IdentityPolicy::ContentXuid(s)) / "BanjoSave.bin"));
  CHECK(HashTree(root) == before);
}

TEST("identidade 7: XUID invalido e nomes de conteudo perigosos sao recusados") {
  IdentitySnapshot s;
  s.local_xuid = 0;
  CHECK_EQ(IdentityPolicy::ContentXuid(s), kOfflineProfileXuid);
  s.online_signed_in = true;
  s.online_xuid = 0;
  CHECK_EQ(IdentityPolicy::GuestXuidFor(kXuidTypeOnline, s), kOfflineProfileXuid);
  CHECK(!IdentityPolicy::SaveRoot("x", 0).has_value());
  CHECK(!IdentityPolicy::SaveRoot("x", ~0ull).has_value());
  CHECK(IdentityPolicy::IsSafeContentName("BanjoSave.bin"));
  CHECK(!IdentityPolicy::IsSafeContentName(""));
  CHECK(!IdentityPolicy::IsSafeContentName(".."));
  CHECK(!IdentityPolicy::IsSafeContentName("."));
  CHECK(!IdentityPolicy::IsSafeContentName("..\\..\\Windows"));
  CHECK(!IdentityPolicy::IsSafeContentName("a/b"));
  CHECK(!IdentityPolicy::IsSafeContentName("C:x"));
  CHECK(!IdentityPolicy::IsSafeContentName(std::string(43, 'a')));
  CHECK(!IdentityPolicy::IsSafeContentName(std::string("a\0b", 3)));
  CHECK(!IdentityPolicy::IsSafeContentName("conquista\xC3\xA7"));  // não-ASCII
}

TEST("identidade 8: corpus e copias isoladas intactos depois de toda a bateria") {
  const fs::path root = MakeIsolatedSave("c8");
  const auto before = HashTree(root);
  CHECK(before.has_value());
  CHECK_EQ(before->size(), 1u);
  // Sequência completa: entra e sai da conta várias vezes, consulta XUIDs e caminhos.
  IdentitySnapshot s = Offline();
  for (int i = 0; i < 10; ++i) {
    s = (i % 2) ? Online() : Offline();
    (void)IdentityPolicy::GuestXuidFor(kXuidTypeOnline, s);
    const auto p = IdentityPolicy::SaveRoot(root, IdentityPolicy::ContentXuid(s));
    CHECK(fs::exists(*p / "BanjoSave.bin" / "savegame.dat"));
  }
  CHECK(HashTree(root) == before);
  if (!minitest::CorpusDir().empty()) {
    // O corpus (origem das cópias) também não mudou: o mesmo SHA-256 da cópia.
    const auto corpus = HashTree(minitest::CorpusDir());
    CHECK(corpus.has_value());
    bool achou = false;
    for (const auto& [nome, h] : *corpus) achou = achou || (h == before->begin()->second);
    CHECK(achou);
  }
}
