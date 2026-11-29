// Implementação da porta de interceptação (contrato em import_gate.h).
#include "core/import_gate.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <utility>

namespace banjotooie::rexliveless {

ImportGate::ImportGate(bool enabled, Resolver resolver)
    : enabled_(enabled), resolver_(std::move(resolver)) {
  auto initial = std::make_shared<State>();
  initial->report.enabled = enabled_;
  state_.store(std::move(initial));
}

ImportGate::Report ImportGate::Verify(std::span<const std::string_view> names) {
  std::lock_guard lock(verify_mutex_);
  auto next = std::make_shared<State>();
  Report& r = next->report;
  r.enabled = enabled_;
  r.total = names.size();
  for (const auto name : names) {
    void* fn = nullptr;
    if (resolver_) {
      try {
        fn = resolver_(name);
      } catch (...) {
        fn = nullptr;  // resolvedor com defeito = original não achado
      }
    }
    if (fn) {
      next->resolved.emplace(std::string(name), fn);
    } else {
      r.missing.emplace_back(name);
    }
  }
  r.resolved = next->resolved.size();
  r.can_install = r.enabled && r.total > 0 && r.missing.empty();
  const Report out = r;
  state_.store(std::shared_ptr<const State>(std::move(next)));
  return out;
}

ImportGate::Report ImportGate::last_report() const { return state_.load()->report; }

bool ImportGate::CanInstall() const { return state_.load()->report.can_install; }

void* ImportGate::Original(std::string_view name) const {
  const auto s = state_.load();
  if (!s->report.can_install) return nullptr;
  const auto it = s->resolved.find(name);
  return it == s->resolved.end() ? nullptr : it->second;
}

ImportGate::Resolver ImportGate::LoadedModuleResolver(std::vector<std::wstring> module_names) {
  return [modules = std::move(module_names)](std::string_view name) -> void* {
    const std::string n(name);  // GetProcAddress exige texto terminado em zero
    HMODULE self = GetModuleHandleW(nullptr);
    for (const auto& m : modules) {
      HMODULE h = GetModuleHandleW(m.c_str());  // só módulos já carregados; nunca LoadLibrary
      if (!h || h == self) continue;
      if (FARPROC p = GetProcAddress(h, n.c_str())) return reinterpret_cast<void*>(p);
    }
    return nullptr;
  };
}

}  // namespace banjotooie::rexliveless
