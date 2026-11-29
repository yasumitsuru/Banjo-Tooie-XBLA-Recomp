// Testes da porta de interceptação de imports (core/import_gate.h).
#include <map>
#include <set>
#include <string>

#include "core/import_gate.h"
#include "mini_test.h"

using namespace banjotooie::rexliveless;

namespace {

struct FakeCtx {
  int calls = 0;
  uint32_t r3 = 0;
};

void FakeOriginal(FakeCtx& ctx, uint8_t* base) {
  ++ctx.calls;
  ctx.r3 = base ? 0xABCDu : 0x1u;
}

ImportGate::Resolver AllResolved() {
  return [](std::string_view) -> void* { return reinterpret_cast<void*>(&FakeOriginal); };
}

}  // namespace

TEST("imports: lista tem 46 nomes unicos e inclui as 11 que o Banjo usa") {
  std::set<std::string_view> all(kRexLivelessImports.begin(), kRexLivelessImports.end());
  CHECK_EQ(all.size(), 46u);
  for (const auto n : kBanjoUsedImports) CHECK(all.count(n) == 1);
  for (const auto n : kRexLivelessImports) CHECK(n.substr(0, 6) == "__imp_");
}

TEST("imports: desligada nunca autoriza, mesmo com tudo resolvido") {
  ImportGate gate(false, AllResolved());
  const auto r = gate.Verify(kRexLivelessImports);
  CHECK_EQ(r.resolved, 46u);
  CHECK(r.missing.empty());
  CHECK(!r.can_install);
  CHECK(!gate.CanInstall());
  CHECK(gate.Original("__imp__XamUserGetXUID") == nullptr);
  FakeCtx ctx;
  CHECK(!gate.Forward("__imp__XamUserGetXUID", ctx, nullptr));
  CHECK_EQ(ctx.calls, 0);
}

TEST("imports: ligada e com todos resolvidos autoriza e encaminha ao original") {
  ImportGate gate(true, AllResolved());
  CHECK(gate.Verify(kRexLivelessImports).can_install);
  FakeCtx ctx;
  uint8_t mem[4] = {};
  CHECK(gate.Forward("__imp__XamContentGetCreator", ctx, mem));
  CHECK_EQ(ctx.calls, 1);
  CHECK_EQ(ctx.r3, 0xABCDu);
  CHECK(!gate.Forward("__imp__NaoExiste", ctx, mem));  // fora da lista verificada
  CHECK_EQ(ctx.calls, 1);
}

TEST("imports: um original faltando reprova tudo e lista o que falta") {
  ImportGate gate(true, [](std::string_view n) -> void* {
    return n == "__imp__XamContentGetCreator" ? nullptr : reinterpret_cast<void*>(&FakeOriginal);
  });
  const auto r = gate.Verify(kRexLivelessImports);
  CHECK(!r.can_install);
  CHECK_EQ(r.resolved, 45u);
  CHECK_EQ(r.missing.size(), 1u);
  CHECK_EQ(r.missing[0], std::string("__imp__XamContentGetCreator"));
  // Nem os resolvidos podem ser usados: instalar pela metade é o risco que apaga saves.
  CHECK(gate.Original("__imp__XamUserGetXUID") == nullptr);
}

TEST("imports: resolvedor vazio ou que lanca excecao reprova sem derrubar") {
  ImportGate a(true, nullptr);
  CHECK(!a.Verify(kBanjoUsedImports).can_install);
  ImportGate b(true, [](std::string_view) -> void* { throw 1; });
  const auto r = b.Verify(kBanjoUsedImports);
  CHECK(!r.can_install);
  CHECK_EQ(r.missing.size(), 11u);
  ImportGate c(true, AllResolved());
  CHECK(!c.Verify(std::span<const std::string_view>{}).can_install);  // lista vazia
}

TEST("imports: resolvedor real nao olha o proprio executavel nem carrega DLLs") {
  // O executável de testes não carrega o rexruntime.dll: nada pode ser achado, e o próprio exe não é
  // consultado (o nome do exe na lista é ignorado).
  auto res = ImportGate::LoadedModuleResolver({L"rexruntime.dll", L"banjotooie_rexliveless_tests.exe"});
  ImportGate gate(true, res);
  const auto r = gate.Verify(kBanjoUsedImports);
  CHECK_EQ(r.resolved, 0u);
  CHECK(!r.can_install);
  // kernel32 está carregado: o resolvedor acha funções reais dele (prova que procura de verdade).
  auto k32 = ImportGate::LoadedModuleResolver({L"kernel32.dll"});
  CHECK(k32("GetTickCount64") != nullptr);
  CHECK(k32("__imp__XamUserGetXUID") == nullptr);
}
