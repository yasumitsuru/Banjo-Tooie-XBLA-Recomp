// Sonda da camada de compatibilidade RexLiveless (contrato em compat_probe.h).
#include "probe/compat_probe.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <rex/input/input_system.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xam/user_profile.h>
#include <rex/ui/immediate_drawer.h>
#include <rex/metadata.h>
#include <rex/runtime.h>
#include <rex/system/achievement_manager.h>
#include <rex/ui/imgui_drawer.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "../../pc_menu.h"
#include "core/achievement_bus.h"
#include "core/identity_policy.h"
#include "core/import_gate.h"
#include "core/input_gate.h"
#include "graphics/image_decode.h"
#include "graphics/texture_registry.h"
#include "glue/port_achievement_manager.h"
#include "probe/dialog_probe.h"

namespace banjotooie::rexliveless {

namespace {

std::mutex g_drawer_mu;
std::function<rex::ui::ImmediateDrawer*()> g_drawer;
std::function<rex::ui::ImGuiDrawer*()> g_imgui_drawer;

std::string Esc(const std::string& s) {
  std::string o;
  for (const char c : s) {
    if (c == '"' || c == '\\') {
      o += '\\';
      o += c;
    } else if (static_cast<unsigned char>(c) < 0x20) {
      o += ' ';
    } else {
      o += c;
    }
  }
  return o;
}

struct Check {
  std::string name;
  bool ok = false;
  std::string detail;  // já em JSON (objeto)
};

uint64_t NowFiletime() {
  FILETIME ft;
  GetSystemTimeAsFileTime(&ft);
  return (uint64_t{ft.dwHighDateTime} << 32) | ft.dwLowDateTime;
}

}  // namespace

void SetCompatProbeDrawer(std::function<rex::ui::ImmediateDrawer*()> drawer) {
  std::lock_guard lock(g_drawer_mu);
  g_drawer = std::move(drawer);
}

void SetCompatProbeImGuiDrawer(std::function<rex::ui::ImGuiDrawer*()> drawer) {
  std::lock_guard lock(g_drawer_mu);
  g_imgui_drawer = std::move(drawer);
}

std::function<rex::ui::ImmediateDrawer*()> CompatProbeDrawer() {
  std::lock_guard lock(g_drawer_mu);
  return g_drawer;
}

int RunCompatProbe(const CompatProbeEnv& env, const std::filesystem::path& json_out) {
  using namespace std::chrono;
  std::vector<Check> checks;
  const auto t0 = steady_clock::now();

  // O catálogo depende do XDBF do jogo (carregado com o título): espera até 30 s.
  auto& bus = AchievementBus::Instance();
  while (bus.ListAchievements().empty() && steady_clock::now() - t0 < seconds(30))
    std::this_thread::sleep_for(milliseconds(200));

  // 1) Imports: os 46 originais existem no rexruntime.dll carregado; o executável não exporta nem
  //    resolve nenhum deles (o build padrão não intercepta nada).
  {
    const bool runtime_loaded = GetModuleHandleW(L"rexruntime.dll") != nullptr;
    const auto resolver = ImportGate::LoadedModuleResolver({L"rexruntime.dll"});
    ImportGate off(false, resolver);
    const auto r_off = off.Verify(kRexLivelessImports);
    ImportGate on(true, resolver);
    const auto r_on = on.Verify(kRexLivelessImports);
    HMODULE self = GetModuleHandleW(nullptr);
    int exe_exports = 0;
    for (const auto n : kRexLivelessImports) {
      if (GetProcAddress(self, std::string(n).c_str())) ++exe_exports;
    }
    std::string missing = "[";
    for (size_t i = 0; i < r_on.missing.size(); ++i)
      missing += (i ? ",\"" : "\"") + Esc(r_on.missing[i]) + "\"";
    missing += "]";
    const bool ok = runtime_loaded && r_on.resolved == kRexLivelessImports.size() &&
                    !r_off.can_install && r_on.can_install && exe_exports == 0;
    checks.push_back({"imports", ok,
                      "{\"rexruntime_carregado\":" + std::string(runtime_loaded ? "true" : "false") +
                          ",\"total\":" + std::to_string(r_on.total) +
                          ",\"resolvidos\":" + std::to_string(r_on.resolved) +
                          ",\"faltando\":" + missing +
                          ",\"porta_desligada_autoriza\":" + (r_off.can_install ? "true" : "false") +
                          ",\"porta_ligada_autorizaria\":" + (r_on.can_install ? "true" : "false") +
                          ",\"exe_exporta\":" + std::to_string(exe_exports) + "}"});
  }

  // 2) Identidade: o XUID do perfil do runtime é o offline dono dos saves.
  {
    uint64_t xuid = 0;
    auto* ks = rex::system::kernel_state();
    if (ks && ks->user_profile()) xuid = ks->user_profile()->xuid();
    IdentitySnapshot s;
    s.local_xuid = xuid;
    const uint64_t content = IdentityPolicy::ContentXuid(s);
    const auto root = IdentityPolicy::SaveRoot(env.user_data_root, content);
    std::error_code ec;
    const bool exists = root && std::filesystem::exists(*root, ec);
    const bool ok = xuid == kOfflineProfileXuid && content == kOfflineProfileXuid && root.has_value();
    checks.push_back({"identidade", ok,
                      "{\"xuid_runtime\":\"" + IdentityPolicy::XuidFolderName(xuid) +
                          "\",\"xuid_conteudo\":\"" + IdentityPolicy::XuidFolderName(content) +
                          "\",\"pasta_saves_existe\":" + (exists ? "true" : "false") + "}"});
  }

  // 3) Catálogo e 4) ícones do XDBF.
  const auto records = bus.ListAchievements();
  std::optional<DecodedImage> first_icon;
  {
    std::string names = "[";
    int named = 0;
    for (size_t i = 0; i < records.size(); ++i) {
      if (!records[i].name.empty()) ++named;
      names += (i ? ",{" : "{") + std::string("\"id\":") + std::to_string(records[i].id) +
               ",\"nome\":\"" + Esc(records[i].name) + "\",\"imagem\":" +
               std::to_string(records[i].image_id) + ",\"obtida\":" +
               (records[i].unlocked ? "true" : "false") + "}";
    }
    names += "]";
    const bool ok = !records.empty() && named == static_cast<int>(records.size());
    checks.push_back({"catalogo", ok,
                      "{\"conquistas\":" + std::to_string(records.size()) + ",\"lista\":" + names + "}"});

    int with_image = 0, decoded = 0;
    uint32_t w = 0, h = 0;
    for (const auto& r : records) {
      if (!r.image_id) continue;
      ++with_image;
      const auto bytes = bus.AchievementImage(r.image_id);
      if (!bytes) continue;
      auto img = DecodeImageToRgba8(bytes->data(), bytes->size());
      if (!img) continue;
      ++decoded;
      if (!first_icon) {
        w = img->width;
        h = img->height;
        first_icon = std::move(img);
      }
    }
    checks.push_back({"icones", with_image > 0 && decoded == with_image,
                      "{\"com_imagem\":" + std::to_string(with_image) + ",\"decodificados\":" +
                          std::to_string(decoded) + ",\"largura\":" + std::to_string(w) +
                          ",\"altura\":" + std::to_string(h) + "}"});
  }

  // 5) Texturas pelo ImmediateDrawer do app, na thread da interface.
  {
    bool have_drawer = false, icon_ok = false;
    TextureRegistry::Stats st{};
    if (env.run_in_ui && env.drawer) {
      env.run_in_ui([&] {
        rex::ui::ImmediateDrawer* drawer = env.drawer();
        have_drawer = drawer != nullptr;
        if (!drawer) return;
        TextureRegistry reg([drawer](uint32_t w, uint32_t h, const uint8_t* rgba) {
          return drawer->CreateTexture(w, h, rex::ui::ImmediateTextureFilter::kLinear, false, rgba);
        });
        if (first_icon) {
          if (const auto hnd = reg.Create(*first_icon)) {
            auto* tex = reg.Get(*hnd);
            icon_ok = tex && tex->width == first_icon->width && tex->height == first_icon->height;
          }
        }
        std::vector<uint8_t> px(64 * 64 * 4, 0x80);
        for (int i = 0; i < 32; ++i) reg.Create(64, 64, px.data());
        reg.ReleaseAll();
        reg.CollectGarbage();
        st = reg.stats();
      });
    }
    const uint64_t expected = (first_icon ? 1 : 0) + 32;
    const bool ok = have_drawer && (icon_ok || !first_icon) && st.created == expected &&
                    st.destroyed == expected && st.live == 0 && st.failed == 0;
    checks.push_back({"texturas", ok,
                      "{\"drawer\":" + std::string(have_drawer ? "true" : "false") +
                          ",\"icone_como_textura\":" + (icon_ok ? "true" : "false") +
                          ",\"criadas\":" + std::to_string(st.created) +
                          ",\"destruidas\":" + std::to_string(st.destroyed) +
                          ",\"falhas\":" + std::to_string(st.failed) + "}"});
  }

  // 6) Barramento: evento sintético (id fora da tabela do jogo) entregue em outra thread.
  {
    std::atomic<int> got{0};
    std::atomic<bool> other_thread{false};
    const auto me = std::this_thread::get_id();
    const size_t before = bus.SubscriberCount();
    const auto h = bus.Subscribe([&](const AchievementUnlock& u) {
      if (u.id == 0xFFFE) {
        ++got;
        other_thread = std::this_thread::get_id() != me;
      }
    });
    const auto pub_t0 = steady_clock::now();
    const bool published = bus.Publish({0xFFFE, NowFiletime(), true});
    const double publish_us = duration<double, std::micro>(steady_clock::now() - pub_t0).count();
    const bool flushed = bus.Flush(milliseconds(2000));
    bus.Unsubscribe(h);
    const auto stats = bus.stats();
    const bool ok = h != 0 && published && flushed && got == 1 && other_thread &&
                    bus.SubscriberCount() == before;
    char us[32];
    std::snprintf(us, sizeof us, "%.1f", publish_us);
    checks.push_back({"barramento", ok,
                      "{\"entregue\":" + std::to_string(got.load()) + ",\"outra_thread\":" +
                          (other_thread ? "true" : "false") + ",\"publish_us\":" + us +
                          ",\"publicados\":" + std::to_string(stats.published) +
                          ",\"falhas_consumidor\":" + std::to_string(stats.consumer_failures) + "}"});
  }

  // 7) Porta de entrada: fonte do menu instalada; o IsBlocked() do SDK (o que GetState e
  //    GetKeystroke consultam) passa pela porta e responde igual ao menu de PC.
  {
    auto& gate = InputGate::Instance();
    const auto st0 = gate.stats();
    std::this_thread::sleep_for(milliseconds(500));
    const auto st1 = gate.stats();
    // O SDK só consulta o bloqueio quando algum dispositivo responde (rexglue-sdk/src/input/
    // input_system.cpp:117-123); sem controle conectado as consultas espontâneas podem ser 0.
    const uint64_t spontaneous = st1.queries - st0.queries;
    bool sdk_blocked = false;
    bool sdk_called = false;
    if (env.input_system) {
      const auto before = gate.stats().queries;
      sdk_blocked = env.input_system->IsBlocked();
      sdk_called = gate.stats().queries > before;
    }
    const bool menu = pc::menu::BlocksGameInput();
    const bool same = gate.BlocksGameInput() == menu && sdk_blocked == menu;
    const bool ok = gate.SourceCount() >= 1 && env.input_system && sdk_called && same &&
                    st1.source_failures == 0;
    checks.push_back({"entrada", ok,
                      "{\"fontes\":" + std::to_string(gate.SourceCount()) +
                          ",\"sdk_consulta_a_porta\":" + (sdk_called ? "true" : "false") +
                          ",\"consultas_espontaneas_em_500ms\":" + std::to_string(spontaneous) +
                          ",\"mesma_resposta_do_menu\":" + (same ? "true" : "false") +
                          ",\"falhas\":" + std::to_string(st1.source_failures) + "}"});
  }

  // ---- Missao 03 ----
  // G1) Ciclo de vida dos dialogos no ImGuiDrawer real (destrutor virtual).
  {
    std::function<rex::ui::ImGuiDrawer*()> get;
    {
      std::lock_guard lock(g_drawer_mu);
      get = g_imgui_drawer;
    }
    rex::ui::ImGuiDrawer* imgui = nullptr;
    if (get && env.run_in_ui) env.run_in_ui([&] { imgui = get(); });
    std::string detail = "{\"ok\":false,\"motivo\":\"sem ImGuiDrawer\"}";
    if (imgui) detail = RunDialogLifecycleProbe(imgui, env.run_in_ui);
    const bool ok = detail.find("\"ok\":true") != std::string::npos;
    checks.push_back({"g1_dialogos", ok, detail});
  }

  // G2) As conquistas do port chegam pelo contrato do SDK (KernelState::achievements()).
  {
    auto* ks = rex::system::kernel_state();
    bool installed = false, same_list = false, callback_ok = false, unregister_ok = false;
    size_t n = 0;
    if (ks) {
      rex::system::AchievementManager& m = ks->achievements();
      installed = &m == &PortAchievementManager();
      const auto list = m.ListAchievements();
      n = list.size();
      same_list = n == records.size() && n > 0;
      // Callback pelo SDK: evento sintetico (id fora da tabela do jogo) pelo barramento do port.
      std::atomic<int> got{0}, other{0};
      const auto keep = bus.Subscribe([&](const AchievementUnlock& u) {
        if (u.id == 0xFFFD) ++other;
      });
      const auto h = m.RegisterUnlockCallback([&](const rex::system::AchievementEvent& e) {
        if (e.achievement.id == 0xFFFD) ++got;
      });
      bus.Publish({0xFFFD, NowFiletime(), true});
      bus.Flush(milliseconds(2000));
      callback_ok = h != 0 && got == 1;
      m.UnregisterCallback(h);
      bus.ResetDuplicates();
      bus.Publish({0xFFFD, NowFiletime(), true});
      bus.Flush(milliseconds(2000));
      unregister_ok = got == 1 && other == 2;  // o outro inscrito recebeu as duas vezes
      bus.Unsubscribe(keep);
      bus.ResetDuplicates();
    }
    const bool ok = installed && same_list && callback_ok && unregister_ok;
    checks.push_back({"g2_conquistas_sdk", ok,
                      "{\"gerenciador_do_port\":" + std::string(installed ? "true" : "false") +
                          ",\"conquistas\":" + std::to_string(n) + ",\"callback\":" +
                          (callback_ok ? "true" : "false") + ",\"remocao\":" +
                          (unregister_ok ? "true" : "false") + "}"});
  }

  // G3) Runtime::FindMetadataPath: nomes invalidos recusados; arquivo numa raiz de teste achado.
  rex::Runtime* runtime = nullptr;
  if (auto* ks = rex::system::kernel_state()) runtime = ks->emulator();
  {
    bool invalid_ok = false, missing_ok = false, found_ok = false, escape_ok = false;
    if (runtime) {
      // Raiz de teste SO dentro da pasta de usuario isolada desta execucao (a guarda em
      // pc_automation.cpp recusa rodar sem --user_data_root). A isca fica FORA da raiz.
      std::error_code ec;
      const auto root = env.user_data_root / "rl_probe_metadata";
      std::filesystem::create_directories(root / "icons", ec);
      { std::ofstream(root / "icons" / "52.png", std::ios::binary) << "teste"; }
      { std::ofstream(env.user_data_root / "rl_probe_isca.txt", std::ios::binary) << "isca"; }
      if (!ec && runtime->metadata().AddRoot(root)) {
        const auto p = runtime->FindMetadataPath("icons/52.png");
        found_ok = p && std::filesystem::equivalent(*p, root / "icons" / "52.png", ec);
        escape_ok = !runtime->FindMetadataPath("../rl_probe_isca.txt") &&
                    !runtime->FindMetadataPath("icons/../../rl_probe_isca.txt");
        invalid_ok = !runtime->FindMetadataPath("C:/Windows/win.ini") &&
                     !runtime->FindMetadataPath("") &&
                     !runtime->FindMetadataPath("icons/CON.png") &&
                     !runtime->FindMetadataPath("icons/52.png:fluxo");
        missing_ok = !runtime->FindMetadataPath("icons/999999.png");
      }
    }
    const bool ok = runtime && invalid_ok && missing_ok && found_ok && escape_ok;
    checks.push_back({"g3_metadados", ok,
                      "{\"invalidos_recusados\":" + std::string(invalid_ok ? "true" : "false") +
                          ",\"inexistente\":" + (missing_ok ? "true" : "false") +
                          ",\"achado_na_raiz_de_teste\":" + (found_ok ? "true" : "false") +
                          ",\"fuga_recusada\":" + (escape_ok ? "true" : "false") + "}"});
  }

  // G4) Runtime::FindEmbeddedMetadata: o port nao embute nada (nullopt honesto); um registro de teste
  // e achado com os mesmos bytes e some depois de removido.
  {
    bool none_ok = false, found_ok = false, removed_ok = false;
    if (runtime) {
      none_ok = !runtime->FindEmbeddedMetadata("icons/52.png");
      const std::vector<uint8_t> blob = {0x89, 'P', 'N', 'G', 1, 2, 3};
      if (runtime->metadata().RegisterEmbedded("rl_probe/teste.bin", blob)) {
        const auto e = runtime->FindEmbeddedMetadata("RL_PROBE/teste.bin");
        found_ok = e && e->bytes.size() == blob.size() &&
                   std::equal(e->bytes.begin(), e->bytes.end(), blob.begin());
        runtime->metadata().UnregisterEmbedded("rl_probe/teste.bin");
        removed_ok = !runtime->FindEmbeddedMetadata("rl_probe/teste.bin") && e &&
                     e->bytes.size() == blob.size();  // a copia segurada continua valida
      }
    }
    const bool ok = runtime && none_ok && found_ok && removed_ok;
    checks.push_back({"g4_embutidos", ok,
                      "{\"port_nao_embute\":" + std::string(none_ok ? "true" : "false") +
                          ",\"registro_achado\":" + (found_ok ? "true" : "false") +
                          ",\"removido\":" + (removed_ok ? "true" : "false") + "}"});
  }

  bool all = true;
  std::string out = "{\"versao\":2,\"verificacoes\":[";
  for (size_t i = 0; i < checks.size(); ++i) {
    all = all && checks[i].ok;
    out += (i ? ",{" : "{") + std::string("\"nome\":\"") + checks[i].name + "\",\"ok\":" +
           (checks[i].ok ? "true" : "false") + ",\"detalhe\":" + checks[i].detail + "}";
  }
  char secs[32];
  std::snprintf(secs, sizeof secs, "%.1f", duration<double>(steady_clock::now() - t0).count());
  out += std::string("],\"todas_ok\":") + (all ? "true" : "false") + ",\"segundos\":" + secs + "}\n";
  std::ofstream(json_out, std::ios::binary | std::ios::trunc) << out;
  return all ? 0 : 1;
}

}  // namespace banjotooie::rexliveless
