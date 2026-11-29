// CredentialStore: armazenamento seguro de credenciais para o futuro serviço online do RexLiveless
// (Missão 02 do plano RexLiveless; código próprio). NESTA missão não há rede nem credenciais reais:
// este módulo só entrega a camada de proteção em repouso, para que a integração online posterior
// nunca precise gravar token/senha em texto puro.
//
// Como protege: DPAPI do Windows (CryptProtectData/CryptUnprotectData) no escopo do USUÁRIO ATUAL
// (sem CRYPTPROTECT_LOCAL_MACHINE) e sem nenhuma interface (CRYPTPROTECT_UI_FORBIDDEN). O blob só
// pode ser aberto pelo mesmo usuário do Windows, na mesma máquina (ou perfil móvel). Copiar o arquivo
// para outro PC/usuário o torna ilegível por desenho: o serviço online deve tratar isso como
// "precisa autenticar de novo", nunca como erro fatal.
//
// `purpose` (finalidade) entra como ENTROPIA OPCIONAL da DPAPI: um blob protegido com a finalidade
// "token-xyz" só abre com a mesma finalidade. Serve para separar usos dentro do mesmo usuário (um
// código com a finalidade errada não consegue ler o segredo de outro). NÃO é um segredo: a entropia
// não é guardada no blob, mas é fixa no código e qualquer processo do mesmo usuário que conheça a
// finalidade consegue abrir. Internamente a entropia é "<prefixo do projeto>|<purpose>", logo até
// `purpose` vazio separa estes blobs dos de outros programas do mesmo usuário.
//
// Política de VAZIO (coerente em todas as funções): texto puro vazio é RECUSADO. Uma credencial vazia
// não tem sentido, e recusar evita confundir "arquivo gravado com nada" com "falha de leitura".
// ProtectBytes/SaveProtectedFile recusam `plain` vazio e nunca devolvem/gravam algo, e as funções de
// leitura nunca devolvem um vetor vazio (um blob que resulte em 0 bytes é tratado como inválido).
//
// Limites: texto puro de até kMaxCredentialPlainBytes (512 KiB) e purpose de até
// kMaxCredentialPurposeBytes; o arquivo gravado nunca passa de kMaxCredentialFileBytes (1 MiB) e a
// leitura recusa o que passar disso (protege contra arquivo lixo/malicioso gigante).
//
// Erros: toda falha vira std::nullopt/false; nenhuma função lança exceção (internamente trata
// std::bad_alloc & cia). Nenhuma função registra (log) conteúdo, nem o texto puro nem o blob.
//
// Thread-safety: sem estado global mutável compartilhado (só um contador atômico de nomes
// temporários); pode ser chamado de qualquer thread. Duas gravações simultâneas do MESMO arquivo são
// seguras para a integridade (vale a última que concluir a troca; uma pode falhar com false).
//
// Link: o .cpp usa crypt32 (CryptProtectData/CryptUnprotectData). O CMake do projeto liga
// crypt32.lib ao alvo; o código não usa #pragma comment de propósito.
//
// Este cabeçalho não inclui <windows.h>.
#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace banjotooie::rexliveless {

// ---- Constantes públicas (formato do arquivo e limites) ----

// Cabeçalho do arquivo (16 bytes, little-endian, nesta ordem):
//   [0..7]   magia "BTRLCRD1" (ASCII, sem terminador)
//   [8..11]  versão do formato (uint32) = kCredentialFileVersion
//   [12..15] tamanho do blob DPAPI que vem a seguir (uint32), precisa bater EXATAMENTE com o resto do
//            arquivo (arquivo truncado ou com lixo no final é recusado)
//   [16..]   blob DPAPI
inline constexpr char kCredentialFileMagic[8] = {'B', 'T', 'R', 'L', 'C', 'R', 'D', '1'};
inline constexpr uint32_t kCredentialFileVersion = 1;
inline constexpr size_t kCredentialFileHeaderSize = 16;

inline constexpr size_t kMaxCredentialFileBytes = size_t{1} << 20;  // 1 MiB (arquivo inteiro)
inline constexpr size_t kMaxCredentialPlainBytes = size_t{512} << 10;  // 512 KiB (texto puro)
inline constexpr size_t kMaxCredentialPurposeBytes = 256;

// Zera `size` bytes a partir de `data` de um jeito que o compilador NÃO pode eliminar (SecureZeroMemory).
// `data` nulo ou `size` 0 não fazem nada.
void SecureWipe(void* data, size_t size) noexcept;

// Bytes secretos (texto puro devolvido por Unprotect/Load): somente movível e zera a memória no
// destrutor. O conteúdo nunca é copiado implicitamente; quem precisar do dado deve usar view() e não
// guardar cópias além do necessário.
class SecretBytes {
 public:
  SecretBytes() = default;
  // Assume a propriedade dos bytes (o vetor é movido, não copiado). O vetor de origem fica vazio.
  // Observação: se o vetor tinha capacidade sobrando de usos anteriores, Wipe() zera a capacidade toda.
  explicit SecretBytes(std::vector<uint8_t>&& bytes) noexcept : data_(std::move(bytes)) {}

  SecretBytes(const SecretBytes&) = delete;
  SecretBytes& operator=(const SecretBytes&) = delete;

  SecretBytes(SecretBytes&& other) noexcept : data_(std::move(other.data_)) { other.data_.clear(); }
  SecretBytes& operator=(SecretBytes&& other) noexcept {
    if (this != &other) {
      Wipe();
      data_ = std::move(other.data_);
      other.data_.clear();
    }
    return *this;
  }

  ~SecretBytes() { Wipe(); }

  std::span<const uint8_t> view() const noexcept { return {data_.data(), data_.size()}; }
  const uint8_t* data() const noexcept { return data_.data(); }
  size_t size() const noexcept { return data_.size(); }
  bool empty() const noexcept { return data_.empty(); }

  // Zera o conteúdo (inclusive a folga de capacidade) e libera a memória. Idempotente.
  void Wipe() noexcept {
    if (data_.capacity() != 0) {
      data_.resize(data_.capacity());  // dentro da capacidade: não realoca; zera a cauda não usada
      SecureWipe(data_.data(), data_.size());
    }
    std::vector<uint8_t>().swap(data_);
  }

 private:
  std::vector<uint8_t> data_;
};

// ---- Proteção em memória (DPAPI) ----

// Protege `plain` e devolve o blob DPAPI (opaco). nullopt se `plain` está vazio ou passa de
// kMaxCredentialPlainBytes, se `purpose` passa de kMaxCredentialPurposeBytes ou se a DPAPI falhar.
// Dois blobs do mesmo texto são DIFERENTES (a DPAPI usa sal aleatório).
std::optional<std::vector<uint8_t>> ProtectBytes(std::span<const uint8_t> plain,
                                                 std::string_view purpose);

// Abre um blob criado por ProtectBytes com a MESMA `purpose`, pelo mesmo usuário do Windows.
// nullopt se o blob estiver vazio/grande demais/adulterado/truncado, se a finalidade for diferente,
// se pertencer a outro usuário ou se resultar em 0 bytes. O vetor devolvido contém TEXTO PURO: o
// chamador deve apagá-lo com SecureWipe (ou preferir UnprotectToSecret) assim que terminar.
std::optional<std::vector<uint8_t>> UnprotectBytes(std::span<const uint8_t> blob,
                                                   std::string_view purpose);

// Igual a UnprotectBytes, mas devolve SecretBytes (zera a memória sozinho).
std::optional<SecretBytes> UnprotectToSecret(std::span<const uint8_t> blob, std::string_view purpose);

// ---- Arquivo protegido ----

// Grava `plain` protegido em `path` (formato descrito acima) de forma ATÔMICA: escreve um arquivo
// temporário único na MESMA pasta ("<nome>.<pid>.<n>.tmp"), faz flush e troca pelo destino com
// MoveFileExW(MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH). Em qualquer falha o temporário é
// apagado e o destino anterior (se houver) permanece intacto. A PASTA precisa existir (não é criada).
// false: `plain` vazio/grande demais, `path` sem nome de arquivo, pasta inexistente, destino é uma
// pasta ou está aberto por outro processo sem compartilhar exclusão, disco cheio etc.
bool SaveProtectedFile(const std::filesystem::path& path, std::span<const uint8_t> plain,
                       std::string_view purpose);

// Lê e abre um arquivo gravado por SaveProtectedFile. nullopt se: não existe/não é arquivo comum,
// passa de kMaxCredentialFileBytes, cabeçalho (magia/versão) errado, arquivo truncado ou com lixo no
// final, `purpose` diferente, blob adulterado ou de outro usuário. Abre com compartilhamento total,
// então não atrapalha uma troca atômica concorrente. Mesmo aviso do UnprotectBytes sobre o texto puro.
std::optional<std::vector<uint8_t>> LoadProtectedFile(const std::filesystem::path& path,
                                                      std::string_view purpose);

// Igual a LoadProtectedFile, mas devolve SecretBytes.
std::optional<SecretBytes> LoadProtectedSecret(const std::filesystem::path& path,
                                               std::string_view purpose);

// Apaga o arquivo. true se ele foi apagado OU já não existia (idempotente); false se existe e não foi
// possível apagar (é uma pasta, está aberto por outro processo, somente leitura, sem permissão). Não
// confere o conteúdo: apaga o que estiver em `path`. O arquivo só contém texto cifrado, então não há
// "apagamento seguro" a fazer.
bool DeleteProtectedFile(const std::filesystem::path& path);

// Só para testes (revisão 05): faz a PRÓXIMA gravação do conteúdo do .tmp falhar, como num disco cheio,
// para provar que nenhum .tmp sobra. Não tem efeito sem ser chamada.
void InjectWriteFailureForTests() noexcept;

}  // namespace banjotooie::rexliveless
