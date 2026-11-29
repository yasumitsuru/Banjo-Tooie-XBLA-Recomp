// Implementação do armazenamento seguro de credenciais (ver credential_store.h para o contrato).
//
// Dependência de link: crypt32.lib (CryptProtectData/CryptUnprotectData). Quem liga a biblioteca é o
// CMake do projeto; este arquivo NÃO usa #pragma comment(lib, ...) de propósito.
//
// Regras seguidas aqui:
//  - nada do texto puro é registrado (log) nem copiado além do necessário; os buffers temporários que
//    guardam texto puro (saída da DPAPI) são zerados com SecureZeroMemory antes de liberados;
//  - nenhuma exceção sai das funções públicas (falha vira nullopt/false);
//  - a gravação do arquivo é atômica: arquivo temporário na mesma pasta + MoveFileExW.
#include "core/credential_store.h"

#include <algorithm>
#include <atomic>
#include <cstring>
#include <new>
#include <string>

#ifndef _WIN32
#error "credential_store.cpp depende da DPAPI do Windows"
#endif

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <wincrypt.h>

#include <dpapi.h>

namespace banjotooie::rexliveless {

namespace {

namespace fs = std::filesystem;

// Prefixo fixo da entropia: separa os blobs deste módulo dos de outros programas do mesmo usuário.
constexpr std::string_view kEntropyPrefix = "banjotooie.rexliveless.credential.v1|";

// Monta a entropia da DPAPI: "<prefixo>|<purpose>". nullopt se `purpose` é grande demais.
std::optional<std::string> BuildEntropy(std::string_view purpose) {
  if (purpose.size() > kMaxCredentialPurposeBytes) return std::nullopt;
  std::string entropy(kEntropyPrefix);
  entropy.append(purpose);
  return entropy;
}

// Dono de um buffer devolvido pela DPAPI (alocado com LocalAlloc): libera com LocalFree e, se
// `wipe`, zera antes (o buffer da saída de CryptUnprotectData contém texto puro).
class LocalBlobGuard {
 public:
  LocalBlobGuard(DATA_BLOB& blob, bool wipe) noexcept : blob_(blob), wipe_(wipe) {}
  LocalBlobGuard(const LocalBlobGuard&) = delete;
  LocalBlobGuard& operator=(const LocalBlobGuard&) = delete;
  ~LocalBlobGuard() {
    if (blob_.pbData != nullptr) {
      if (wipe_) SecureZeroMemory(blob_.pbData, blob_.cbData);
      LocalFree(blob_.pbData);
      blob_.pbData = nullptr;
      blob_.cbData = 0;
    }
  }

 private:
  DATA_BLOB& blob_;
  bool wipe_;
};

// Handle de arquivo com fechamento garantido. Close() explícito permite checar o resultado.
class FileHandle {
 public:
  FileHandle() = default;
  explicit FileHandle(HANDLE h) noexcept : h_(h) {}
  FileHandle(const FileHandle&) = delete;
  FileHandle& operator=(const FileHandle&) = delete;
  ~FileHandle() { Close(); }

  bool valid() const noexcept { return h_ != INVALID_HANDLE_VALUE; }
  HANDLE get() const noexcept { return h_; }

  bool Close() noexcept {
    if (h_ == INVALID_HANDLE_VALUE) return true;
    const BOOL ok = CloseHandle(h_);
    h_ = INVALID_HANDLE_VALUE;
    return ok != FALSE;
  }

  // Fecha o handle atual (se houver) e passa a ser dono de `h`.
  void Reset(HANDLE h) noexcept {
    Close();
    h_ = h;
  }

 private:
  HANDLE h_ = INVALID_HANDLE_VALUE;
};

// Apaga o arquivo temporário na saída de escopo, a menos que Commit() tenha sido chamado (o rename
// para o destino já o "consumiu"). Garante que nenhum .tmp sobre em caso de falha ou exceção.
class TempFileGuard {
 public:
  explicit TempFileGuard(fs::path path) : path_(std::move(path)) {}
  TempFileGuard(const TempFileGuard&) = delete;
  TempFileGuard& operator=(const TempFileGuard&) = delete;
  ~TempFileGuard() {
    if (armed_) DeleteFileW(path_.c_str());
  }
  const fs::path& path() const noexcept { return path_; }
  void Commit() noexcept { armed_ = false; }

 private:
  fs::path path_;
  bool armed_ = true;
};

// Contador para nomes temporários únicos dentro do processo (junto com o PID, únicos no sistema).
std::atomic<uint32_t> g_tmp_counter{0};

// ---- Serialização little-endian do cabeçalho ----

void PutU32(std::vector<uint8_t>& out, uint32_t v) {
  for (int i = 0; i < 4; ++i) out.push_back(static_cast<uint8_t>((v >> (8 * i)) & 0xFFu));
}

uint32_t GetU32(const uint8_t* p) noexcept {
  return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) |
         (static_cast<uint32_t>(p[2]) << 16) | (static_cast<uint32_t>(p[3]) << 24);
}

// ---- E/S de arquivo ----

// Escreve todos os bytes tratando escritas parciais.
std::atomic<bool> g_fail_next_write{false};  // InjectWriteFailureForTests

bool WriteAll(HANDLE h, const uint8_t* data, size_t size) noexcept {
  if (g_fail_next_write.exchange(false)) return false;
  while (size > 0) {
    const DWORD chunk = static_cast<DWORD>(std::min<size_t>(size, size_t{1} << 20));
    DWORD written = 0;
    if (!WriteFile(h, data, chunk, &written, nullptr) || written == 0) return false;
    data += written;
    size -= written;
  }
  return true;
}

// Lê exatamente `size` bytes; false se o arquivo encolheu no meio.
bool ReadExact(HANDLE h, uint8_t* data, size_t size) noexcept {
  while (size > 0) {
    const DWORD chunk = static_cast<DWORD>(std::min<size_t>(size, size_t{1} << 20));
    DWORD got = 0;
    if (!ReadFile(h, data, chunk, &got, nullptr) || got == 0) return false;
    data += got;
    size -= got;
  }
  return true;
}

// Lê o arquivo inteiro (conteúdo CIFRADO, não precisa ser zerado). nullopt se não abre, não é arquivo
// comum (pasta, dispositivo), passa de kMaxCredentialFileBytes ou encolhe durante a leitura.
// Compartilha leitura/escrita/exclusão para não bloquear nem ser bloqueado por uma troca atômica.
std::optional<std::vector<uint8_t>> ReadWholeFile(const fs::path& path) {
  FileHandle file(CreateFileW(path.c_str(), GENERIC_READ,
                              FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                              OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
  if (!file.valid()) return std::nullopt;
  if (GetFileType(file.get()) != FILE_TYPE_DISK) return std::nullopt;  // recusa CON, NUL, pipes...

  LARGE_INTEGER size{};
  if (!GetFileSizeEx(file.get(), &size)) return std::nullopt;
  if (size.QuadPart < 0 || static_cast<unsigned long long>(size.QuadPart) > kMaxCredentialFileBytes) {
    return std::nullopt;
  }

  std::vector<uint8_t> bytes(static_cast<size_t>(size.QuadPart));
  if (!bytes.empty() && !ReadExact(file.get(), bytes.data(), bytes.size())) return std::nullopt;
  return bytes;
}

}  // namespace

void SecureWipe(void* data, size_t size) noexcept {
  if (data != nullptr && size != 0) SecureZeroMemory(data, size);
}

std::optional<std::vector<uint8_t>> ProtectBytes(std::span<const uint8_t> plain,
                                                 std::string_view purpose) {
  try {
    // Política de vazio: recusado. Também recusa o que a leitura depois não aceitaria.
    if (plain.empty() || plain.size() > kMaxCredentialPlainBytes) return std::nullopt;
    auto entropy = BuildEntropy(purpose);
    if (!entropy) return std::nullopt;

    // A DPAPI só LÊ pDataIn/pOptionalEntropy (o tipo DATA_BLOB não é const por razões históricas),
    // então o const_cast não escreve na memória do chamador e evita uma cópia extra do texto puro.
    DATA_BLOB in{static_cast<DWORD>(plain.size()), const_cast<BYTE*>(plain.data())};
    DATA_BLOB ent{static_cast<DWORD>(entropy->size()), reinterpret_cast<BYTE*>(entropy->data())};
    DATA_BLOB out{};

    // Escopo do usuário atual (sem CRYPTPROTECT_LOCAL_MACHINE) e sem nenhuma interface.
    if (!CryptProtectData(&in, nullptr, &ent, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out)) {
      return std::nullopt;
    }
    LocalBlobGuard guard(out, /*wipe=*/false);  // a saída é cifrada: basta liberar
    if (out.pbData == nullptr || out.cbData == 0) return std::nullopt;

    std::vector<uint8_t> blob(out.pbData, out.pbData + out.cbData);
    return std::optional<std::vector<uint8_t>>(std::move(blob));
  } catch (...) {
    return std::nullopt;
  }
}

std::optional<std::vector<uint8_t>> UnprotectBytes(std::span<const uint8_t> blob,
                                                   std::string_view purpose) {
  try {
    if (blob.empty() || blob.size() > kMaxCredentialFileBytes) return std::nullopt;
    auto entropy = BuildEntropy(purpose);
    if (!entropy) return std::nullopt;

    DATA_BLOB in{static_cast<DWORD>(blob.size()), const_cast<BYTE*>(blob.data())};
    DATA_BLOB ent{static_cast<DWORD>(entropy->size()), reinterpret_cast<BYTE*>(entropy->data())};
    DATA_BLOB out{};

    // Blob adulterado/truncado, finalidade (entropia) diferente ou de outro usuário => falha aqui.
    if (!CryptUnprotectData(&in, nullptr, &ent, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out)) {
      return std::nullopt;
    }
    // `out` contém TEXTO PURO: o guarda zera e libera o buffer da DPAPI em qualquer saída
    // (inclusive se a cópia para o vetor lançar std::bad_alloc).
    LocalBlobGuard guard(out, /*wipe=*/true);
    if (out.pbData == nullptr || out.cbData == 0 || out.cbData > kMaxCredentialPlainBytes) {
      return std::nullopt;  // política de vazio / limite
    }

    std::vector<uint8_t> plain(out.pbData, out.pbData + out.cbData);
    return std::optional<std::vector<uint8_t>>(std::move(plain));
  } catch (...) {
    return std::nullopt;
  }
}

std::optional<SecretBytes> UnprotectToSecret(std::span<const uint8_t> blob, std::string_view purpose) {
  try {
    auto plain = UnprotectBytes(blob, purpose);
    if (!plain) return std::nullopt;
    return std::optional<SecretBytes>(SecretBytes(std::move(*plain)));
  } catch (...) {
    return std::nullopt;
  }
}

bool SaveProtectedFile(const fs::path& path, std::span<const uint8_t> plain, std::string_view purpose) {
  try {
    if (path.empty() || !path.has_filename()) return false;

    const auto blob = ProtectBytes(plain, purpose);  // recusa vazio/grande demais/purpose inválida
    if (!blob) return false;
    if (blob->size() + kCredentialFileHeaderSize > kMaxCredentialFileBytes) return false;

    // Arquivo final em memória: cabeçalho + blob (tudo cifrado; nada de texto puro aqui).
    std::vector<uint8_t> file;
    file.reserve(kCredentialFileHeaderSize + blob->size());
    file.insert(file.end(), std::begin(kCredentialFileMagic), std::end(kCredentialFileMagic));
    PutU32(file, kCredentialFileVersion);
    PutU32(file, static_cast<uint32_t>(blob->size()));
    file.insert(file.end(), blob->begin(), blob->end());

    // Cria o temporário na MESMA pasta (o rename só é atômico dentro de um volume), de forma
    // exclusiva (CREATE_NEW) e com nome único: "<nome>.<pid>.<n>.tmp".
    // Ordem importa (revisão 05): o guarda é declarado ANTES do handle, então o handle é fechado
    // primeiro e só depois o guarda apaga o .tmp. Na ordem inversa o DeleteFileW rodava com o
    // arquivo ainda aberto sem compartilhamento (falha de escrita/flush, p.ex. disco cheio) e o
    // .tmp sobrava.
    std::optional<TempFileGuard> tmp;
    FileHandle tmp_handle;
    for (int attempt = 0; attempt < 8 && !tmp_handle.valid(); ++attempt) {
      const std::wstring suffix = L"." + std::to_wstring(GetCurrentProcessId()) + L"." +
                                  std::to_wstring(g_tmp_counter.fetch_add(1) + 1) + L".tmp";
      fs::path candidate(path.native() + suffix);
      const HANDLE h = CreateFileW(candidate.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                                   FILE_ATTRIBUTE_NORMAL, nullptr);
      const DWORD err = (h == INVALID_HANDLE_VALUE) ? GetLastError() : ERROR_SUCCESS;
      tmp_handle.Reset(h);
      if (tmp_handle.valid()) {
        tmp.emplace(std::move(candidate));  // a partir daqui o arquivo existe e será limpo se falhar
      } else if (err != ERROR_FILE_EXISTS && err != ERROR_ALREADY_EXISTS) {
        return false;  // pasta inexistente, sem permissão etc.: tentar outro nome não adianta
      }
    }
    if (!tmp_handle.valid() || !tmp) return false;

    // Grava e força o conteúdo para o disco ANTES de trocar, para a troca nunca expor arquivo parcial.
    if (!WriteAll(tmp_handle.get(), file.data(), file.size())) return false;
    if (!FlushFileBuffers(tmp_handle.get())) return false;
    if (!tmp_handle.Close()) return false;  // precisa estar fechado para o rename

    // Troca atômica. Se o destino for uma pasta ou estiver aberto sem FILE_SHARE_DELETE, falha e o
    // destino anterior continua intacto (o guarda apaga o .tmp).
    // Antivírus/indexador podem segurar o destino por instantes (violação de compartilhamento):
    // até 3 tentativas curtas. Esta função nunca roda na thread do jogo (credenciais são do serviço
    // online, em segundo plano).
    bool moved = false;
    for (int attempt = 0; attempt < 3 && !moved; ++attempt) {
      if (attempt) Sleep(50);
      moved = MoveFileExW(tmp->path().c_str(), path.c_str(),
                          MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
      if (!moved) {
        const DWORD err = GetLastError();
        if (err != ERROR_SHARING_VIOLATION && err != ERROR_LOCK_VIOLATION) break;
      }
    }
    if (!moved) return false;
    tmp->Commit();  // o .tmp virou o destino: nada a apagar
    return true;
  } catch (...) {
    return false;
  }
}

std::optional<std::vector<uint8_t>> LoadProtectedFile(const fs::path& path, std::string_view purpose) {
  try {
    if (path.empty()) return std::nullopt;
    const auto raw = ReadWholeFile(path);
    if (!raw) return std::nullopt;

    // Cabeçalho: magia + versão + tamanho do blob, e o tamanho precisa fechar com o arquivo.
    if (raw->size() <= kCredentialFileHeaderSize) return std::nullopt;  // truncado ou sem blob
    const uint8_t* p = raw->data();
    if (std::memcmp(p, kCredentialFileMagic, sizeof(kCredentialFileMagic)) != 0) return std::nullopt;
    if (GetU32(p + 8) != kCredentialFileVersion) return std::nullopt;  // versão desconhecida
    const uint32_t blob_size = GetU32(p + 12);
    if (blob_size == 0 || blob_size != raw->size() - kCredentialFileHeaderSize) {
      return std::nullopt;  // truncado (faltam bytes) ou com lixo no final
    }

    return UnprotectBytes(std::span<const uint8_t>(p + kCredentialFileHeaderSize, blob_size), purpose);
  } catch (...) {
    return std::nullopt;
  }
}

std::optional<SecretBytes> LoadProtectedSecret(const fs::path& path, std::string_view purpose) {
  try {
    auto plain = LoadProtectedFile(path, purpose);
    if (!plain) return std::nullopt;
    return std::optional<SecretBytes>(SecretBytes(std::move(*plain)));
  } catch (...) {
    return std::nullopt;
  }
}

void InjectWriteFailureForTests() noexcept { g_fail_next_write.store(true); }

bool DeleteProtectedFile(const fs::path& path) {
  if (path.empty()) return false;
  if (DeleteFileW(path.c_str())) return true;
  const DWORD err = GetLastError();
  // Já não existia: o objetivo ("não há mais arquivo") foi atingido.
  return err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND;
}

}  // namespace banjotooie::rexliveless
