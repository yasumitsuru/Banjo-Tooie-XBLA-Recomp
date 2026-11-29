// Mini framework de testes da camada de compatibilidade RexLiveless (Missão 02 do plano RexLiveless).
// Sem dependências: cada arquivo de teste registra casos com TEST(nome) e usa CHECK/CHECK_EQ; o
// executável banjotooie_rexliveless_tests roda todos e grava um JSON com o resultado de cada caso.
#pragma once

#include <cstdio>
#include <filesystem>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

namespace minitest {

struct Case {
  const char* name;
  std::function<void()> fn;
};

inline std::vector<Case>& Registry() {
  static std::vector<Case> cases;
  return cases;
}

// Pasta de trabalho isolada dos testes (2º argumento do executável; o script
// tools\test_rexliveless_compat.cmd usa app\_audit\out\m02\testes\work). Testes que gravam arquivos
// criam subpastas SÓ aqui; nunca tocam saves reais nem a pasta de dados do usuário.
inline std::filesystem::path& WorkDirStorage() {
  static std::filesystem::path dir;
  return dir;
}
inline const std::filesystem::path& WorkDir() { return WorkDirStorage(); }
// Pasta (só leitura) com saves de exemplo gerados pelo projeto (3º argumento; o script usa
// app\_audit\out\m04\B\corpus-reais). Vazia = os testes sintetizam arquivos no lugar.
inline std::filesystem::path& CorpusDirStorage() {
  static std::filesystem::path dir;
  return dir;
}
inline const std::filesystem::path& CorpusDir() { return CorpusDirStorage(); }
// Subpasta nova e vazia para um caso (apaga o que um run anterior do MESMO caso deixou nela).
inline std::filesystem::path FreshDir(const std::string& name) {
  const std::filesystem::path p = WorkDir() / name;
  std::error_code ec;
  std::filesystem::remove_all(p, ec);
  std::filesystem::create_directories(p, ec);
  return p;
}

struct Failure {
  std::string message;
};

struct Registrar {
  Registrar(const char* name, std::function<void()> fn) { Registry().push_back({name, std::move(fn)}); }
};

[[noreturn]] inline void Fail(const char* file, int line, const std::string& what) {
  std::ostringstream o;
  o << file << ":" << line << ": " << what;
  throw Failure{o.str()};
}

}  // namespace minitest

#define MT_CAT2(a, b) a##b
#define MT_CAT(a, b) MT_CAT2(a, b)
#define TEST(name)                                                                     \
  static void MT_CAT(mt_test_, __LINE__)();                                            \
  static ::minitest::Registrar MT_CAT(mt_reg_, __LINE__)(name, &MT_CAT(mt_test_, __LINE__)); \
  static void MT_CAT(mt_test_, __LINE__)()

#define CHECK(cond)                                                        \
  do {                                                                     \
    if (!(cond)) ::minitest::Fail(__FILE__, __LINE__, "CHECK(" #cond ")"); \
  } while (0)

#define CHECK_EQ(a, b)                                                                       \
  do {                                                                                       \
    const auto mt_a = (a); /* copia: `opt()->campo` de um temporario nao fica pendurado */   \
    const auto mt_b = (b);                                                                   \
    if (!(mt_a == mt_b)) {                                                                   \
      std::ostringstream mt_o;                                                               \
      mt_o << "CHECK_EQ(" #a ", " #b "): " << mt_a << " != " << mt_b;                        \
      ::minitest::Fail(__FILE__, __LINE__, mt_o.str());                                      \
    }                                                                                        \
  } while (0)
