// Testes do CredentialStore (core/credential_store.h): DPAPI em memória e arquivo protegido atômico.
// Nenhum segredo real: todos os "segredos" abaixo são textos de teste fixos. Os arquivos ficam SÓ em
// subpastas de minitest::FreshDir (a pasta de trabalho isolada dos testes).
//
// Política de vazio testada aqui (ver o cabeçalho): texto puro vazio é RECUSADO em todas as funções.
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "core/credential_store.h"
#include "mini_test.h"

namespace {

namespace fs = std::filesystem;
using namespace banjotooie::rexliveless;

using Bytes = std::vector<uint8_t>;

constexpr std::string_view kPurpose = "teste-finalidade-A";
constexpr std::string_view kOtherPurpose = "teste-finalidade-B";

// Texto de teste (NÃO é segredo real) como vetor de bytes.
Bytes ToBytes(std::string_view s) {
  Bytes b;
  b.reserve(s.size());
  for (const char c : s) b.push_back(static_cast<uint8_t>(c));
  return b;
}

// Todos os 256 valores de byte (inclusive 0x00), para provar que o dado é tratado como binário.
Bytes AllByteValues() {
  Bytes b(256);
  for (size_t i = 0; i < b.size(); ++i) b[i] = static_cast<uint8_t>(i);
  return b;
}

Bytes ReadAllBytes(const fs::path& p) {
  std::ifstream f(p, std::ios::binary);
  return Bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

void WriteAllBytes(const fs::path& p, const Bytes& v) {
  std::ofstream f(p, std::ios::binary | std::ios::trunc);
  f.write(reinterpret_cast<const char*>(v.data()), static_cast<std::streamsize>(v.size()));
}

bool Contains(const Bytes& haystack, const Bytes& needle) {
  return std::search(haystack.begin(), haystack.end(), needle.begin(), needle.end()) != haystack.end();
}

// Nomes de tudo o que há na pasta (para provar que nenhum .tmp sobrou).
std::vector<std::string> ListNames(const fs::path& dir) {
  std::vector<std::string> names;
  std::error_code ec;
  for (const auto& e : fs::directory_iterator(dir, ec)) names.push_back(e.path().filename().string());
  std::sort(names.begin(), names.end());
  return names;
}

bool HasTmpLeftover(const fs::path& dir) {
  for (const auto& n : ListNames(dir)) {
    if (n.size() >= 4 && n.compare(n.size() - 4, 4, ".tmp") == 0) return true;
  }
  return false;
}

// Mantém um handle de LEITURA aberto SEM FILE_SHARE_DELETE: enquanto existir, ninguém consegue
// substituir/apagar o arquivo (é como outro processo segurando o destino).
class HoldOpenNoDelete {
 public:
  explicit HoldOpenNoDelete(const fs::path& p)
      : h_(CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                       OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr)) {}
  HoldOpenNoDelete(const HoldOpenNoDelete&) = delete;
  HoldOpenNoDelete& operator=(const HoldOpenNoDelete&) = delete;
  ~HoldOpenNoDelete() { Release(); }
  bool ok() const { return h_ != INVALID_HANDLE_VALUE; }
  void Release() {
    if (h_ != INVALID_HANDLE_VALUE) CloseHandle(h_);
    h_ = INVALID_HANDLE_VALUE;
  }

 private:
  HANDLE h_;
};

// Grava um arquivo VÁLIDO e devolve os bytes dele (para os testes que o corrompem).
Bytes SaveValidAndRead(const fs::path& file, const Bytes& plain, std::string_view purpose) {
  CHECK(SaveProtectedFile(file, plain, purpose));
  return ReadAllBytes(file);
}

}  // namespace

// ---------------------------------------------------------------------------
// Memória (DPAPI)
// ---------------------------------------------------------------------------

TEST("credenciais: ida e volta em memoria") {
  const Bytes plain = ToBytes("SEGREDO-DE-TESTE-NAO-REAL-0123456789");
  const auto blob = ProtectBytes(plain, kPurpose);
  CHECK(blob.has_value());
  CHECK(!blob->empty());
  CHECK(*blob != plain);  // não é o texto puro

  const auto back = UnprotectBytes(*blob, kPurpose);
  CHECK(back.has_value());
  CHECK(*back == plain);
}

TEST("credenciais: dados binarios (todos os 256 valores) fazem ida e volta") {
  const Bytes plain = AllByteValues();
  const auto blob = ProtectBytes(plain, kPurpose);
  CHECK(blob.has_value());
  const auto back = UnprotectBytes(*blob, kPurpose);
  CHECK(back.has_value());
  CHECK(*back == plain);
}

TEST("credenciais: o blob nao contem o texto puro e dois blobs do mesmo texto diferem") {
  // Texto longo e repetitivo: se a proteção fosse falsa (ou ECB), o padrão apareceria no blob.
  const Bytes plain = ToBytes(std::string(4096, 'A') + "SEGREDO-DE-TESTE-NAO-REAL");
  const auto blob1 = ProtectBytes(plain, kPurpose);
  const auto blob2 = ProtectBytes(plain, kPurpose);
  CHECK(blob1.has_value());
  CHECK(blob2.has_value());
  CHECK(!Contains(*blob1, ToBytes("SEGREDO-DE-TESTE-NAO-REAL")));
  CHECK(!Contains(*blob1, ToBytes(std::string(16, 'A'))));
  CHECK(*blob1 != *blob2);  // sal aleatório da DPAPI
  // Os dois abrem para o mesmo texto.
  const auto back2 = UnprotectBytes(*blob2, kPurpose);
  CHECK(back2.has_value());
  CHECK(*back2 == plain);
}

TEST("credenciais: purpose diferente nao decifra") {
  const Bytes plain = ToBytes("SEGREDO-DE-TESTE-NAO-REAL-A");
  const auto blob = ProtectBytes(plain, kPurpose);
  CHECK(blob.has_value());
  CHECK(!UnprotectBytes(*blob, kOtherPurpose).has_value());
  CHECK(!UnprotectBytes(*blob, "").has_value());
  CHECK(!UnprotectBytes(*blob, std::string(kPurpose) + "x").has_value());  // prefixo/sufixo não vale
  // E com a finalidade certa continua abrindo (a falha acima não estraga o blob).
  const auto back = UnprotectBytes(*blob, kPurpose);
  CHECK(back.has_value());
  CHECK(*back == plain);
}

TEST("credenciais: purpose vazio e permitido mas separado dos demais") {
  const Bytes plain = ToBytes("SEGREDO-DE-TESTE-NAO-REAL-B");
  const auto blob = ProtectBytes(plain, "");
  CHECK(blob.has_value());
  const auto back = UnprotectBytes(*blob, "");
  CHECK(back.has_value());
  CHECK(*back == plain);
  CHECK(!UnprotectBytes(*blob, kPurpose).has_value());

  const auto blob2 = ProtectBytes(plain, kPurpose);
  CHECK(blob2.has_value());
  CHECK(!UnprotectBytes(*blob2, "").has_value());
}

TEST("credenciais: purpose grande demais e recusado") {
  const Bytes plain = ToBytes("SEGREDO-DE-TESTE-NAO-REAL-C");
  const std::string ok_purpose(kMaxCredentialPurposeBytes, 'p');
  const std::string big_purpose(kMaxCredentialPurposeBytes + 1, 'p');

  const auto blob = ProtectBytes(plain, ok_purpose);  // exatamente no limite: aceito
  CHECK(blob.has_value());
  CHECK(UnprotectBytes(*blob, ok_purpose).has_value());

  CHECK(!ProtectBytes(plain, big_purpose).has_value());
  CHECK(!UnprotectBytes(*blob, big_purpose).has_value());
}

TEST("credenciais: blob adulterado (1 byte trocado) e recusado") {
  const Bytes plain = ToBytes("SEGREDO-DE-TESTE-NAO-REAL-D");
  const auto blob = ProtectBytes(plain, kPurpose);
  CHECK(blob.has_value());
  CHECK(blob->size() > 16);

  // Primeiro byte (versão da DPAPI), um byte do meio e o último (assinatura): qualquer um quebra.
  const size_t positions[] = {0, blob->size() / 2, blob->size() - 1};
  for (const size_t pos : positions) {
    Bytes tampered = *blob;
    tampered[pos] = static_cast<uint8_t>(tampered[pos] ^ 0xFF);
    CHECK(!UnprotectBytes(tampered, kPurpose).has_value());
  }
  // O original segue válido.
  CHECK(UnprotectBytes(*blob, kPurpose).has_value());
}

TEST("credenciais: blob truncado, vazio ou lixo e recusado") {
  const Bytes plain = ToBytes("SEGREDO-DE-TESTE-NAO-REAL-E");
  const auto blob = ProtectBytes(plain, kPurpose);
  CHECK(blob.has_value());

  const Bytes half(blob->begin(), blob->begin() + static_cast<std::ptrdiff_t>(blob->size() / 2));
  CHECK(!UnprotectBytes(half, kPurpose).has_value());
  const Bytes minus_one(blob->begin(), blob->end() - 1);
  CHECK(!UnprotectBytes(minus_one, kPurpose).has_value());
  CHECK(!UnprotectBytes(std::span<const uint8_t>{}, kPurpose).has_value());
  CHECK(!UnprotectBytes(ToBytes("isto nao e um blob da DPAPI"), kPurpose).has_value());
  Bytes zeros(256, 0);
  CHECK(!UnprotectBytes(zeros, kPurpose).has_value());
}

TEST("credenciais: texto puro vazio e recusado de forma coerente") {
  // Política documentada: vazio é recusado (nullopt/false), nada é gravado.
  CHECK(!ProtectBytes(std::span<const uint8_t>{}, kPurpose).has_value());
  CHECK(!ProtectBytes(Bytes{}, "").has_value());

  const fs::path dir = minitest::FreshDir("credenciais_vazio");
  const fs::path file = dir / "vazio.cred";
  CHECK(!SaveProtectedFile(file, std::span<const uint8_t>{}, kPurpose));
  CHECK(!fs::exists(file));
  CHECK(!HasTmpLeftover(dir));

  // Um arquivo bom já existente NÃO é tocado por uma tentativa de gravar vazio.
  const Bytes plain = ToBytes("SEGREDO-DE-TESTE-NAO-REAL-F");
  const Bytes before = SaveValidAndRead(file, plain, kPurpose);
  CHECK(!SaveProtectedFile(file, std::span<const uint8_t>{}, kPurpose));
  CHECK(ReadAllBytes(file) == before);
  const auto back = LoadProtectedFile(file, kPurpose);
  CHECK(back.has_value());
  CHECK(*back == plain);
}

TEST("credenciais: limite de tamanho do texto puro") {
  const Bytes at_limit(kMaxCredentialPlainBytes, 0x5A);
  const Bytes over_limit(kMaxCredentialPlainBytes + 1, 0x5A);

  CHECK(!ProtectBytes(over_limit, kPurpose).has_value());

  const auto blob = ProtectBytes(at_limit, kPurpose);
  CHECK(blob.has_value());
  const auto back = UnprotectBytes(*blob, kPurpose);
  CHECK(back.has_value());
  CHECK(*back == at_limit);

  // O arquivo do maior texto aceito ainda cabe no limite de leitura (1 MiB) e faz ida e volta.
  const fs::path dir = minitest::FreshDir("credenciais_limite");
  const fs::path file = dir / "limite.cred";
  CHECK(!SaveProtectedFile(dir / "grande.cred", over_limit, kPurpose));
  CHECK(!fs::exists(dir / "grande.cred"));
  CHECK(SaveProtectedFile(file, at_limit, kPurpose));
  CHECK(fs::file_size(file) <= kMaxCredentialFileBytes);
  const auto from_file = LoadProtectedFile(file, kPurpose);
  CHECK(from_file.has_value());
  CHECK(*from_file == at_limit);
  CHECK(!HasTmpLeftover(dir));
}

// ---------------------------------------------------------------------------
// SecretBytes
// ---------------------------------------------------------------------------

TEST("credenciais: SecretBytes e somente movivel e zera ao pedir") {
  static_assert(!std::is_copy_constructible_v<SecretBytes>);
  static_assert(!std::is_copy_assignable_v<SecretBytes>);
  static_assert(std::is_nothrow_move_constructible_v<SecretBytes>);
  static_assert(std::is_nothrow_move_assignable_v<SecretBytes>);

  SecretBytes a(ToBytes("SEGREDO-DE-TESTE-NAO-REAL-G"));
  CHECK_EQ(a.size(), size_t{27});
  const uint8_t* where = a.data();

  // Mover transfere o MESMO buffer (nenhuma cópia do segredo) e esvazia a origem.
  SecretBytes b(std::move(a));
  CHECK(b.data() == where);
  CHECK_EQ(b.size(), size_t{27});
  CHECK(a.empty());  // NOLINT: verificação deliberada do estado "movido"

  SecretBytes c;
  CHECK(c.empty());
  c = std::move(b);
  CHECK(c.data() == where);
  CHECK(b.empty());  // NOLINT

  // Wipe zera e libera; é idempotente.
  c.Wipe();
  CHECK(c.empty());
  c.Wipe();
  CHECK(c.empty());
}

TEST("credenciais: SecureWipe zera o buffer") {
  uint8_t buf[32];
  for (size_t i = 0; i < sizeof(buf); ++i) buf[i] = static_cast<uint8_t>(0xA0 + i);
  SecureWipe(buf, sizeof(buf));
  for (const uint8_t v : buf) CHECK_EQ(static_cast<int>(v), 0);
  SecureWipe(nullptr, 10);  // não faz nada e não quebra
  SecureWipe(buf, 0);
}

TEST("credenciais: UnprotectToSecret e LoadProtectedSecret devolvem SecretBytes") {
  const Bytes plain = ToBytes("SEGREDO-DE-TESTE-NAO-REAL-H");
  const auto blob = ProtectBytes(plain, kPurpose);
  CHECK(blob.has_value());

  const auto secret = UnprotectToSecret(*blob, kPurpose);
  CHECK(secret.has_value());
  CHECK_EQ(secret->size(), plain.size());
  CHECK(std::equal(secret->view().begin(), secret->view().end(), plain.begin()));
  CHECK(!UnprotectToSecret(*blob, kOtherPurpose).has_value());

  const fs::path dir = minitest::FreshDir("credenciais_secret");
  const fs::path file = dir / "s.cred";
  CHECK(SaveProtectedFile(file, plain, kPurpose));
  const auto from_file = LoadProtectedSecret(file, kPurpose);
  CHECK(from_file.has_value());
  CHECK(std::equal(from_file->view().begin(), from_file->view().end(), plain.begin()));
  CHECK(!LoadProtectedSecret(file, kOtherPurpose).has_value());
  CHECK(!LoadProtectedSecret(dir / "nao_existe.cred", kPurpose).has_value());
}

// ---------------------------------------------------------------------------
// Arquivo
// ---------------------------------------------------------------------------

TEST("credenciais: arquivo salvar e carregar") {
  const fs::path dir = minitest::FreshDir("credenciais_arquivo");
  const fs::path file = dir / "conta.cred";
  const Bytes plain = ToBytes("SEGREDO-DE-TESTE-NAO-REAL-I");

  CHECK(SaveProtectedFile(file, plain, kPurpose));
  CHECK(fs::is_regular_file(file));
  CHECK(!HasTmpLeftover(dir));
  CHECK_EQ(ListNames(dir).size(), size_t{1});  // só o destino

  const auto back = LoadProtectedFile(file, kPurpose);
  CHECK(back.has_value());
  CHECK(*back == plain);

  // Finalidade errada não abre.
  CHECK(!LoadProtectedFile(file, kOtherPurpose).has_value());
  // Arquivo inexistente e pasta no lugar do arquivo.
  CHECK(!LoadProtectedFile(dir / "nao_existe.cred", kPurpose).has_value());
  CHECK(!LoadProtectedFile(dir, kPurpose).has_value());
  CHECK(!LoadProtectedFile(fs::path{}, kPurpose).has_value());
}

TEST("credenciais: arquivo tem cabecalho BTRLCRD1 e nao contem o texto puro") {
  const fs::path dir = minitest::FreshDir("credenciais_formato");
  const fs::path file = dir / "formato.cred";
  const std::string secret_text = "SEGREDO-DE-TESTE-NAO-REAL-J";
  // Texto repetido para que qualquer vazamento em claro apareça de forma óbvia.
  const Bytes plain = ToBytes(secret_text + secret_text + std::string(512, 'Z'));

  const Bytes raw = SaveValidAndRead(file, plain, kPurpose);
  CHECK(raw.size() > kCredentialFileHeaderSize);
  CHECK(std::equal(std::begin(kCredentialFileMagic), std::end(kCredentialFileMagic), raw.begin()));
  CHECK_EQ(static_cast<int>(raw[8]), static_cast<int>(kCredentialFileVersion));  // versão, little-endian
  CHECK_EQ(static_cast<int>(raw[9]), 0);
  CHECK_EQ(static_cast<int>(raw[10]), 0);
  CHECK_EQ(static_cast<int>(raw[11]), 0);
  // Tamanho do blob declarado = resto do arquivo.
  const uint32_t declared = static_cast<uint32_t>(raw[12]) | (static_cast<uint32_t>(raw[13]) << 8) |
                            (static_cast<uint32_t>(raw[14]) << 16) | (static_cast<uint32_t>(raw[15]) << 24);
  CHECK_EQ(static_cast<size_t>(declared), raw.size() - kCredentialFileHeaderSize);

  // O texto puro (e pedaços dele) não aparece em lugar nenhum do arquivo.
  CHECK(!Contains(raw, ToBytes(secret_text)));
  CHECK(!Contains(raw, ToBytes("SEGREDO-DE-TESTE")));
  CHECK(!Contains(raw, ToBytes(std::string(16, 'Z'))));
}

TEST("credenciais: arquivo com cabecalho errado e recusado") {
  const fs::path dir = minitest::FreshDir("credenciais_cabecalho");
  const fs::path file = dir / "c.cred";
  const Bytes plain = ToBytes("SEGREDO-DE-TESTE-NAO-REAL-K");
  const Bytes good = SaveValidAndRead(file, plain, kPurpose);
  CHECK(LoadProtectedFile(file, kPurpose).has_value());

  // Magia errada (cada um dos 8 bytes).
  for (size_t i = 0; i < sizeof(kCredentialFileMagic); ++i) {
    Bytes bad = good;
    bad[i] = static_cast<uint8_t>(bad[i] ^ 0x01);
    WriteAllBytes(file, bad);
    CHECK(!LoadProtectedFile(file, kPurpose).has_value());
  }
  // Versão desconhecida.
  {
    Bytes bad = good;
    bad[8] = static_cast<uint8_t>(kCredentialFileVersion + 1);
    WriteAllBytes(file, bad);
    CHECK(!LoadProtectedFile(file, kPurpose).has_value());
  }
  // Tamanho declarado do blob não bate com o arquivo.
  {
    Bytes bad = good;
    bad[12] = static_cast<uint8_t>(bad[12] + 1);
    WriteAllBytes(file, bad);
    CHECK(!LoadProtectedFile(file, kPurpose).has_value());
  }
  // Conteúdo qualquer que não é um arquivo de credenciais.
  WriteAllBytes(file, ToBytes("isto nao e um arquivo de credenciais, mas tem mais de dezesseis bytes"));
  CHECK(!LoadProtectedFile(file, kPurpose).has_value());
  // Arquivo vazio.
  WriteAllBytes(file, Bytes{});
  CHECK(!LoadProtectedFile(file, kPurpose).has_value());
  // O original restaurado volta a abrir (nada ficou "preso" em estado ruim).
  WriteAllBytes(file, good);
  const auto back = LoadProtectedFile(file, kPurpose);
  CHECK(back.has_value());
  CHECK(*back == plain);
}

TEST("credenciais: arquivo truncado ou com lixo no final e recusado") {
  const fs::path dir = minitest::FreshDir("credenciais_truncado");
  const fs::path file = dir / "t.cred";
  const Bytes plain = ToBytes("SEGREDO-DE-TESTE-NAO-REAL-L");
  const Bytes good = SaveValidAndRead(file, plain, kPurpose);

  // Sem o último byte; só o cabeçalho; menos que o cabeçalho; metade do arquivo.
  const size_t cuts[] = {good.size() - 1, kCredentialFileHeaderSize, kCredentialFileHeaderSize - 1,
                         size_t{3}, good.size() / 2};
  for (const size_t keep : cuts) {
    WriteAllBytes(file, Bytes(good.begin(), good.begin() + static_cast<std::ptrdiff_t>(keep)));
    CHECK(!LoadProtectedFile(file, kPurpose).has_value());
  }
  // Um byte a mais no final (tamanho declarado deixa de bater).
  Bytes longer = good;
  longer.push_back(0);
  WriteAllBytes(file, longer);
  CHECK(!LoadProtectedFile(file, kPurpose).has_value());

  // Blob adulterado dentro de um arquivo com cabeçalho correto: a DPAPI recusa.
  Bytes tampered = good;
  tampered.back() = static_cast<uint8_t>(tampered.back() ^ 0xFF);
  WriteAllBytes(file, tampered);
  CHECK(!LoadProtectedFile(file, kPurpose).has_value());
}

TEST("credenciais: arquivo grande demais (> 1 MiB) e recusado") {
  const fs::path dir = minitest::FreshDir("credenciais_grande");
  const fs::path file = dir / "g.cred";

  // Cabeçalho válido cujo tamanho declarado bate com o arquivo, mas o total passa de 1 MiB.
  const auto make_big = [](size_t total) {
    Bytes b(total, 0x42);
    std::copy(std::begin(kCredentialFileMagic), std::end(kCredentialFileMagic), b.begin());
    b[8] = static_cast<uint8_t>(kCredentialFileVersion);
    b[9] = b[10] = b[11] = 0;
    const uint32_t blob_size = static_cast<uint32_t>(total - kCredentialFileHeaderSize);
    for (int i = 0; i < 4; ++i) b[12 + static_cast<size_t>(i)] = static_cast<uint8_t>((blob_size >> (8 * i)) & 0xFF);
    return b;
  };

  WriteAllBytes(file, make_big(kMaxCredentialFileBytes + 1));
  CHECK_EQ(static_cast<size_t>(fs::file_size(file)), kMaxCredentialFileBytes + 1);
  CHECK(!LoadProtectedFile(file, kPurpose).has_value());

  WriteAllBytes(file, make_big(kMaxCredentialFileBytes * 2));
  CHECK(!LoadProtectedFile(file, kPurpose).has_value());

  // No limite exato passa da checagem de tamanho, mas o blob é lixo e a DPAPI recusa: nullopt também.
  WriteAllBytes(file, make_big(kMaxCredentialFileBytes));
  CHECK(!LoadProtectedFile(file, kPurpose).has_value());
}

TEST("credenciais: falha ao gravar o .tmp (disco cheio simulado) nao deixa .tmp e preserva o antigo") {
  const fs::path dir = minitest::FreshDir("credenciais_falha_escrita");
  const fs::path file = dir / "falha.cred";
  const Bytes v1 = ToBytes("SEGREDO-DE-TESTE-NAO-REAL-V1");
  const Bytes v2 = ToBytes("SEGREDO-DE-TESTE-NAO-REAL-V2");
  CHECK(SaveProtectedFile(file, v1, kPurpose));
  InjectWriteFailureForTests();
  CHECK(!SaveProtectedFile(file, v2, kPurpose));
  CHECK(!HasTmpLeftover(dir));
  CHECK_EQ(ListNames(dir).size(), size_t{1});
  const auto back = LoadProtectedFile(file, kPurpose);
  CHECK(back.has_value());
  CHECK(*back == v1);
  // A falha injetada vale só uma vez.
  CHECK(SaveProtectedFile(file, v2, kPurpose));
  CHECK(*LoadProtectedFile(file, kPurpose) == v2);
}

TEST("credenciais: substituicao atomica troca o conteudo e nao deixa .tmp") {
  const fs::path dir = minitest::FreshDir("credenciais_troca");
  const fs::path file = dir / "troca.cred";
  const Bytes v1 = ToBytes("SEGREDO-DE-TESTE-NAO-REAL-V1");
  const Bytes v2 = ToBytes("SEGREDO-DE-TESTE-NAO-REAL-V2-MAIOR-QUE-O-ANTERIOR");

  CHECK(SaveProtectedFile(file, v1, kPurpose));
  CHECK(SaveProtectedFile(file, v2, kPurpose));  // substitui
  CHECK(!HasTmpLeftover(dir));
  CHECK_EQ(ListNames(dir).size(), size_t{1});
  const auto back = LoadProtectedFile(file, kPurpose);
  CHECK(back.has_value());
  CHECK(*back == v2);

  // Troca também com outra finalidade: o arquivo novo só abre com a nova.
  CHECK(SaveProtectedFile(file, v1, kOtherPurpose));
  CHECK(!LoadProtectedFile(file, kPurpose).has_value());
  const auto back2 = LoadProtectedFile(file, kOtherPurpose);
  CHECK(back2.has_value());
  CHECK(*back2 == v1);
}

TEST("credenciais: gravacao que falha preserva o arquivo antigo e nao deixa .tmp") {
  const fs::path dir = minitest::FreshDir("credenciais_falha");
  const fs::path file = dir / "falha.cred";
  const Bytes v1 = ToBytes("SEGREDO-DE-TESTE-NAO-REAL-ANTIGO");
  const Bytes v2 = ToBytes("SEGREDO-DE-TESTE-NAO-REAL-NOVO");

  const Bytes before = SaveValidAndRead(file, v1, kPurpose);

  // Falha 1: o destino está aberto por "outro processo" sem FILE_SHARE_DELETE => a troca é negada.
  {
    HoldOpenNoDelete hold(file);
    CHECK(hold.ok());
    CHECK(!SaveProtectedFile(file, v2, kPurpose));
    CHECK(!HasTmpLeftover(dir));  // o temporário foi apagado
    hold.Release();
  }
  CHECK(ReadAllBytes(file) == before);  // bit a bit igual ao anterior
  const auto still_old = LoadProtectedFile(file, kPurpose);
  CHECK(still_old.has_value());
  CHECK(*still_old == v1);

  // Falha 2: o destino é uma PASTA (não dá para substituir uma pasta por arquivo).
  const fs::path dir_as_file = dir / "e_uma_pasta.cred";
  CHECK(fs::create_directory(dir_as_file));
  CHECK(!SaveProtectedFile(dir_as_file, v2, kPurpose));
  CHECK(fs::is_directory(dir_as_file));
  CHECK(!HasTmpLeftover(dir));

  // Falha 3: pasta de destino inexistente (não é criada).
  const fs::path missing = dir / "nao_existe" / "x.cred";
  CHECK(!SaveProtectedFile(missing, v2, kPurpose));
  CHECK(!fs::exists(dir / "nao_existe"));

  // Falha 4: caminho sem nome de arquivo.
  CHECK(!SaveProtectedFile(fs::path{}, v2, kPurpose));
  CHECK(!SaveProtectedFile(dir / "sub" / "", v2, kPurpose));

  // Só existem o arquivo antigo e a pasta criada pelo teste.
  CHECK_EQ(ListNames(dir).size(), size_t{2});

  // Liberado o obstáculo, a mesma gravação passa e o conteúdo muda de uma vez.
  CHECK(SaveProtectedFile(file, v2, kPurpose));
  const auto now_new = LoadProtectedFile(file, kPurpose);
  CHECK(now_new.has_value());
  CHECK(*now_new == v2);
  CHECK(!HasTmpLeftover(dir));
}

TEST("credenciais: gravacoes simultaneas do mesmo arquivo nao corrompem nem deixam .tmp") {
  const fs::path dir = minitest::FreshDir("credenciais_concorrente");
  const fs::path file = dir / "c.cred";
  const Bytes seed = ToBytes("SEGREDO-DE-TESTE-NAO-REAL-SEMENTE");
  CHECK(SaveProtectedFile(file, seed, kPurpose));

  constexpr int kThreads = 3;
  constexpr int kRounds = 3;
  std::vector<Bytes> values;
  values.push_back(seed);
  for (int t = 0; t < kThreads; ++t) values.push_back(ToBytes("SEGREDO-DE-TESTE-NAO-REAL-T" + std::to_string(t)));

  std::vector<std::thread> threads;
  for (int t = 0; t < kThreads; ++t) {
    threads.emplace_back([&file, &values, t] {
      for (int r = 0; r < kRounds; ++r) {
        // Uma gravação pode falhar por disputa na troca; o que importa é a integridade do resultado.
        (void)SaveProtectedFile(file, values[static_cast<size_t>(t) + 1], kPurpose);
      }
    });
  }
  for (auto& th : threads) th.join();

  CHECK(!HasTmpLeftover(dir));
  CHECK_EQ(ListNames(dir).size(), size_t{1});
  const auto back = LoadProtectedFile(file, kPurpose);
  CHECK(back.has_value());
  const bool is_known = std::find(values.begin(), values.end(), *back) != values.end();
  CHECK(is_known);  // vale um dos valores gravados, nunca uma mistura
}

TEST("credenciais: DeleteProtectedFile") {
  const fs::path dir = minitest::FreshDir("credenciais_apagar");
  const fs::path file = dir / "apagar.cred";
  CHECK(SaveProtectedFile(file, ToBytes("SEGREDO-DE-TESTE-NAO-REAL-M"), kPurpose));
  CHECK(fs::exists(file));

  CHECK(DeleteProtectedFile(file));
  CHECK(!fs::exists(file));
  CHECK(!LoadProtectedFile(file, kPurpose).has_value());

  // Idempotente: apagar o que já não existe (arquivo ou pasta-pai ausente) conta como sucesso.
  CHECK(DeleteProtectedFile(file));
  CHECK(DeleteProtectedFile(dir / "nao_existe" / "x.cred"));

  // Uma PASTA não é apagada por esta função.
  const fs::path sub = dir / "pasta.cred";
  CHECK(fs::create_directory(sub));
  CHECK(!DeleteProtectedFile(sub));
  CHECK(fs::is_directory(sub));

  CHECK(!DeleteProtectedFile(fs::path{}));

  // Arquivo aberto por outro sem FILE_SHARE_DELETE: não apaga, devolve false e o arquivo permanece.
  CHECK(SaveProtectedFile(file, ToBytes("SEGREDO-DE-TESTE-NAO-REAL-N"), kPurpose));
  {
    HoldOpenNoDelete hold(file);
    CHECK(hold.ok());
    CHECK(!DeleteProtectedFile(file));
    CHECK(fs::exists(file));
  }
  CHECK(DeleteProtectedFile(file));  // solto o obstáculo, apaga
  CHECK(!fs::exists(file));
}
