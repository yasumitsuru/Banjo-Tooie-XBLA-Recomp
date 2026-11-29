// Porta de interceptação de imports do jogo (Missão 02 do plano RexLiveless; código próprio).
//
// Como o RexLiveless intercepta: define no executável funções `extern "C" __imp__Xam...` com o mesmo
// nome das que o rexruntime.dll exporta; a definição do executável vence a da biblioteca de importação
// (provado na 00B, _audit/out/m00b/linktest). Para chamar o comportamento do runtime ele procura o
// original por nome (CallOriginal → GetProcAddress). Se o original não for achado, a resposta ao jogo
// fica incompleta — para XamContentGetCreator isso pode levar o jogo a oferecer APAGAR o save.
//
// Esta porta é o portão de segurança do port para qualquer interceptação futura:
//   - desligada por padrão (o build padrão não intercepta nada);
//   - só autoriza instalar se TODOS os originais da lista forem resolvidos, e só no rexruntime.dll
//     (nunca no próprio executável, onde estariam as substituições → recursão infinita);
//   - guarda os ponteiros resolvidos e encaminha chamadas ao original (Forward) só quando autorizada.
#pragma once

#include <array>
#include <atomic>
#include <memory>
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace banjotooie::rexliveless {

// As 46 substituições do RexLiveless ded903c (lista: _audit/out/m00b/agente-01/rl_imp_defs.txt).
inline constexpr std::array<std::string_view, 46> kRexLivelessImports = {
    "__imp__NetDll_WSAGetLastError", "__imp__NetDll_WSAGetOverlappedResult",
    "__imp__NetDll_WSARecv", "__imp__NetDll_WSARecvFrom", "__imp__NetDll_WSASend",
    "__imp__NetDll_WSASendTo", "__imp__NetDll_XNetConnect", "__imp__NetDll_XNetGetConnectStatus",
    "__imp__NetDll_XNetGetEthernetLinkStatus", "__imp__NetDll_XNetGetTitleXnAddr",
    "__imp__NetDll_XNetInAddrToXnAddr", "__imp__NetDll_XNetQosListen",
    "__imp__NetDll_XNetQosLookup", "__imp__NetDll_XNetQosRelease", "__imp__NetDll_XNetRandom",
    "__imp__NetDll_XNetServerToInAddr", "__imp__NetDll_XNetUnregisterInAddr",
    "__imp__NetDll_XNetXnAddrToInAddr", "__imp__NetDll_bind", "__imp__NetDll_closesocket",
    "__imp__NetDll_connect", "__imp__NetDll_getsockopt", "__imp__NetDll_ioctlsocket",
    "__imp__NetDll_recv", "__imp__NetDll_recvfrom", "__imp__NetDll_select", "__imp__NetDll_send",
    "__imp__NetDll_sendto", "__imp__NetDll_setsockopt", "__imp__NetDll_shutdown",
    "__imp__NetDll_socket", "__imp__XMsgInProcessCall", "__imp__XMsgStartIORequest",
    "__imp__XamContentGetCreator", "__imp__XamCreateEnumeratorHandle", "__imp__XamInputGetState",
    "__imp__XamShowGamerCardUIForXUID", "__imp__XamShowKeyboardUI", "__imp__XamShowSigninUI",
    "__imp__XamUserAreUsersFriends", "__imp__XamUserCheckPrivilege",
    "__imp__XamUserCreateStatsEnumerator", "__imp__XamUserGetName", "__imp__XamUserGetSigninInfo",
    "__imp__XamUserGetSigninState", "__imp__XamUserGetXUID"};

// As 11 delas que o Banjo-Tooie de fato chama (PROFILE_XUID_SAVES.md §2).
inline constexpr std::array<std::string_view, 11> kBanjoUsedImports = {
    "__imp__XamUserGetSigninState", "__imp__XamUserGetSigninInfo", "__imp__XamUserGetXUID",
    "__imp__XamUserGetName", "__imp__XamContentGetCreator", "__imp__XamInputGetState",
    "__imp__XamShowSigninUI", "__imp__XamShowGamerCardUIForXUID",
    "__imp__XamUserCreateStatsEnumerator", "__imp__XMsgInProcessCall",
    "__imp__XMsgStartIORequest"};

class ImportGate {
 public:
  // Devolve o endereço do original com esse nome, ou nullptr.
  using Resolver = std::function<void*(std::string_view name)>;

  struct Report {
    bool enabled = false;
    size_t total = 0;
    size_t resolved = 0;
    std::vector<std::string> missing;
    bool can_install = false;  // enabled && total > 0 && missing.empty()
  };

  ImportGate(bool enabled, Resolver resolver);

  // Resolve todos os nomes e decide se a interceptação pode ser instalada. Pode ser chamada de novo
  // (substitui o resultado anterior).
  Report Verify(std::span<const std::string_view> names);
  Report last_report() const;
  bool CanInstall() const;

  // Original resolvido por Verify, ou nullptr (sem Verify, nome fora da lista, porta desligada ou
  // verificação reprovada).
  void* Original(std::string_view name) const;

  // Encaminha ao original do runtime. false = não autorizado ou não resolvido (nada foi chamado).
  // `Ctx` é o PPCContext do SDK; a assinatura é a de todo __imp__: void(PPCContext&, uint8_t*).
  template <typename Ctx>
  bool Forward(std::string_view name, Ctx& ctx, uint8_t* base) const {
    void* fn = Original(name);
    if (!fn) return false;
    reinterpret_cast<void (*)(Ctx&, uint8_t*)>(fn)(ctx, base);
    return true;
  }

  // Resolver real: procura SÓ nos módulos já carregados com esses nomes (ex.: L"rexruntime.dll"),
  // com GetModuleHandleW + GetProcAddress; nunca carrega bibliotecas e nunca olha o executável.
  static Resolver LoadedModuleResolver(std::vector<std::wstring> module_names);

 private:
  // Resultado imutável de um Verify (trocado inteiro): Original/Forward leem sem trava, porque serão
  // caminho quente das threads do jogo quando houver interceptação (revisão 05).
  struct State {
    std::map<std::string, void*, std::less<>> resolved;
    Report report;
  };

  const bool enabled_;
  Resolver resolver_;
  std::mutex verify_mutex_;  // serializa Verify (o resolvedor roda fora de qualquer leitura)
  std::atomic<std::shared_ptr<const State>> state_;
};

}  // namespace banjotooie::rexliveless
