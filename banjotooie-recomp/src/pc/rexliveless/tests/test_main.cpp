// Executável de testes da camada de compatibilidade RexLiveless (Missão 02 do plano RexLiveless).
// Uso: banjotooie_rexliveless_tests [<saida.json> [<pasta de trabalho> [<corpus de saves>]]] — código 0
// só se todos os casos passarem.
#include <chrono>
#include <cstdio>
#include <fstream>
#include <string>

#include "mini_test.h"

namespace {
std::string Escape(const std::string& s) {
  std::string o;
  for (char c : s) {
    if (c == '"' || c == '\\') o += '\\';
    if (c == '\n') { o += "\\n"; continue; }
    o += c;
  }
  return o;
}
}  // namespace

int main(int argc, char** argv) {
  std::setvbuf(stdout, nullptr, _IONBF, 0);  // se um caso derrubar o processo, a saída já foi escrita
  // argv[2] = pasta de trabalho isolada; sem ela, uma subpasta da pasta atual.
  minitest::WorkDirStorage() = argc > 2 ? std::filesystem::path(argv[2])
                                        : std::filesystem::current_path() / "rexliveless_tests_work";
  std::error_code ec;
  std::filesystem::create_directories(minitest::WorkDir(), ec);
  if (argc > 3) minitest::CorpusDirStorage() = std::filesystem::path(argv[3]);
  int failed = 0;
  std::string json = "{\"version\":1,\"cases\":[";
  bool first = true;
  for (const auto& c : minitest::Registry()) {
    std::printf("[....] %s\r", c.name);
    const auto t0 = std::chrono::steady_clock::now();
    std::string error;
    try {
      c.fn();
    } catch (const minitest::Failure& f) {
      error = f.message;
    } catch (const std::exception& e) {
      error = std::string("excecao: ") + e.what();
    } catch (...) {
      error = "excecao desconhecida";
    }
    const double ms =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    if (!error.empty()) ++failed;
    std::printf("[%s] %s (%.1f ms)%s%s\n", error.empty() ? "PASS" : "FAIL", c.name, ms,
                error.empty() ? "" : " - ", error.c_str());
    json += std::string(first ? "" : ",") + "{\"name\":\"" + Escape(c.name) + "\",\"passed\":" +
            (error.empty() ? "true" : "false") + ",\"ms\":" + std::to_string(ms) + ",\"error\":\"" +
            Escape(error) + "\"}";
    first = false;
  }
  json += "],\"total\":" + std::to_string(minitest::Registry().size()) +
          ",\"failed\":" + std::to_string(failed) + "}\n";
  if (argc > 1) std::ofstream(argv[1], std::ios::binary) << json;
  std::printf("%zu casos, %d falhas\n", minitest::Registry().size(), failed);
  return failed == 0 ? 0 : 1;
}
